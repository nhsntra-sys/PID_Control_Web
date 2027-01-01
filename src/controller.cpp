#include "controller.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
static inline float sgnf(float x) { return (float)((x > 0) - (x < 0)); }
static const float PI_F = 3.14159265f;

static const float SETTLE_BAND = 1.0f;  // ±1° coi như đã tới đích
static const float VERIFY_MOVE = 10.f;  // auto-tune chạy thử 10° (đã ráp lên khung, chưa có công tắc hành trình)
static const float TUNE_SPAN = 15.f;    // auto-tune chỉ được quay trong ±15° quanh vị trí lúc bấm (giới hạn mềm theo encoder)
static const float TUNE_HARD = 20.f;
static const float LIM_BACKOFF = 10.f;  // chạm công tắc hành trình -> lùi ngược lại 10°
static const uint8_t LIM_DEBOUNCE = 8;  // phải giữ nguyên mức 8 chu kỳ (8 ms) mới tính là đổi trạng thái
static const float LIM_PEND_MOVE = 3.f;
static const float LIM_STOP_GAP = 2.f;  // đã học vị trí công tắc -> lệnh góc chỉ được tới cách công tắc 2°
static const float LIM_GATE_GAP = 0.5f;
static const float HOME_V = 5.f;        // tốc độ dò công tắc (°/s trục ra)
static const float HOME_TRAVEL = 400.f; // đi quá 400° mà chưa thấy công tắc -> báo lỗi
static const float RANGE_MARGIN = 2.f;  // đã dò: lệnh góc bị kẹp trong [2°, span − 2°] // cách công tắc < 0.5° -> cắt PWM chiều đó // chạm sẵn lúc khởi động (chưa biết chiều): cho đi tối đa 3° để thử    // vượt ±20° -> dừng ngay, báo lỗi
static const float OVERSHOOT_OK = 1.5f; // vọt lố tối đa chấp nhận khi auto-tune

enum TuneStage : uint8_t {
  TS_SETTLE0, TS_DEAD_POS, TS_WAIT1, TS_DEAD_NEG, TS_WAIT2,
  TS_STEP_POS, TS_WAIT3, TS_STEP_NEG, TS_WAIT4, TS_VERIFY
};

static const char* const TUNE_MSG[] = {
  "Auto-tune: chờ motor đứng yên",
  "Auto-tune 1/4: dò chiều quay & vùng chết (chiều +)",
  "Auto-tune 1/4: chờ dừng",
  "Auto-tune 1/4: dò vùng chết (chiều -)",
  "Auto-tune 1/4: chờ dừng",
  "Auto-tune 2/4: đo đáp ứng motor (chiều +)",
  "Auto-tune 2/4: chờ dừng",
  "Auto-tune 2/4: đo đáp ứng motor (chiều -)",
  "Auto-tune 3/4: tính PID, chờ dừng",
  "Auto-tune 4/4: chạy thử 10° và đánh giá",
};
static const uint8_t TUNE_PROG[] = {2, 8, 15, 20, 28, 35, 45, 50, 60, 70};

// ---------------------------------------------------------------------------
void Controller::begin(const CtrlParams& p) {
  p_ = p;
  if (p_.cpr < 1.f) p_.cpr = 1332.f;
  degPerCount_ = 360.f / p_.cpr;
  vs_ = fminf(1.f, 16600.f / p_.cpr);   // lắp thêm hộp số (vd mâm 1:20) -> trục ra chậm hơn -> ngưỡng °/s co theo
  state_ = CtrlState::RUN;
  first_ = true;
  msg_ = "Đang giữ vị trí";
}

void Controller::setParams(const CtrlParams& p) {
  bool modeChanged = p.useProfile != p_.useProfile;
  bool cprChanged = p.cpr >= 1.f && fabsf(p.cpr - p_.cpr) > 0.01f;
  float newCpr = p.cpr;
  float oldCpr = p_.cpr;
  p_ = p;
  p_.cpr = oldCpr;
  if (cprChanged) setCpr(newCpr);
  if (modeChanged) { ref_ = th_; refV_ = 0; }
}

CtrlStatus Controller::status() const {
  CtrlStatus s;
  s.state = state_;
  s.pos = th_; s.vel = w_; s.target = target_; s.ref = ref_; s.refV = refV_; s.u = u_;
  s.holding = holding_;
  s.msg = msg_;
  s.tuneProgress = (state_ == CtrlState::TUNE) ? progress_ : (p_.tuned ? 100 : 0);
  s.calCounts = counts_ - calStart_;
  return s;
}

// ---------------------------------------------------------------------------
float Controller::update(int32_t counts, float dt, uint32_t nowMs) {
  now_ = nowMs;
  counts_ = counts;
  float th = counts * degPerCount_ - zeroOff_;
  if (first_) {
    for (int i = 0; i < 8; i++) hist_[i] = th;
    th_ = th; ref_ = th; refV_ = 0; integ_ = 0; w_ = 0;
    if (!hs_) target_ = th; else { hsStart_ = th; target_ = th - HOME_TRAVEL; }
    first_ = false;
  }
  // Vận tốc: sai phân qua 4 chu kỳ + lọc thông thấp ~50 Hz (encoder bị lượng tử hoá 0.27°)
  hi_ = (hi_ + 1) & 7;
  hist_[hi_] = th;
  float thOld = hist_[(hi_ + 4) & 7];
  float wRaw = (th - thOld) / (4.f * dt);
  float a = dt / (dt + 1.f / (2.f * PI_F * 50.f));
  w_ += a * (wRaw - w_);
  th_ = th;

  // ---- công tắc hành trình ----
  if (limEn_) {
    if (limRaw_ != limHit_) {
      if (++limCnt_ >= LIM_DEBOUNCE) {
        limCnt_ = 0;
        limHit_ = limRaw_;
        if (limHit_) {                         // vừa chạm
          int8_t d = 0;
          if (fabsf(w_) > 2.f * vs_) d = w_ > 0 ? 1 : -1;
          else if (fabsf(limLastU_) > 0.01f) d = limLastU_ > 0 ? 1 : -1;
          if (d) limitEngage(d);
          else { limPend_ = true; limHitPos_ = th_; msg_ = "Công tắc hành trình đang bị chạm (chưa biết chiều) -> chỉ cho chạy thử 3°"; }
        } else {                               // đã rời công tắc
          lockDir_ = 0; limPend_ = false;
          if (state_ == CtrlState::RUN) msg_ = "Đã rời công tắc hành trình, chạy lại bình thường";
        }
      }
    } else limCnt_ = 0;
    if (limHit_ && limPend_ && fabsf(th_ - limHitPos_) > LIM_PEND_MOVE) {
      limPend_ = false;
      limitEngage(th_ > limHitPos_ ? 1 : -1);  // đi tiếp mà vẫn chạm -> đúng là đi vào công tắc
    }
  }

  if (hs_) homeStep();

  float u = 0;
  switch (state_) {
    case CtrlState::IDLE:  u = 0; ref_ = th_; refV_ = 0; integ_ = 0; break;
    case CtrlState::RUN:   u = runStep(dt); break;
    case CtrlState::TUNE:  u = tuneStep(dt); break;
    case CtrlState::FAULT: u = 0; ref_ = th_; refV_ = 0; integ_ = 0; break;
    case CtrlState::CAL:
      ref_ = th_; refV_ = 0; integ_ = 0; target_ = th_;
      u = (now_ - calUTime_ < 300) ? calU_ : 0.f;   // mất lệnh từ web -> tự dừng
      break;
  }
  if (state_ == CtrlState::FAULT) u = 0;  // lỗi phát sinh trong chu kỳ này
  u = limitGate(u);
  u_ = u;
  return u;
}

// ---------------------------------------------------------------------------
//  Bộ tạo quỹ đạo: v_mong_muốn = min(vmax, sqrt(2·amax·quãng_còn_lại)), giới hạn gia tốc amax
// ---------------------------------------------------------------------------
void Controller::profileStep(float dt) {
  float dist = target_ - ref_;
  if (fabsf(dist) < 1e-4f && fabsf(refV_) < p_.amax * dt * 2.f) { ref_ = target_; refV_ = 0; return; }
  float vDes = sgnf(dist) * fminf(p_.vmax, sqrtf(2.f * p_.amax * fabsf(dist)));
  float dv = p_.amax * dt;
  float v = refV_;
  if (v < vDes) v = fminf(v + dv, vDes); else v = fmaxf(v - dv, vDes);
  float nref = ref_ + v * dt;
  bool crossed = (dist > 0 && nref >= target_) || (dist < 0 && nref <= target_);
  if (crossed && fabsf(v) <= 3.f * dv) { nref = target_; v = 0; }
  ref_ = nref; refV_ = v;
}

float Controller::runStep(float dt) {
  float aRef = 0;
  if (p_.useProfile) {
    float pv = refV_;
    profileStep(dt);
    aRef = (refV_ - pv) / dt;
  } else {
    ref_ = target_; refV_ = 0;
  }
  bool profDone = (ref_ == target_) && (refV_ == 0);
  float e = ref_ - th_;

  // Vùng giữ: đã tới đích thì ngắt motor, tránh rung quanh điểm đích do ma sát + lượng tử encoder
  if (profDone) {
    if (holding_) { if (fabsf(target_ - th_) > 2.5f * p_.holdBand) holding_ = false; }
    else if (fabsf(target_ - th_) < p_.holdBand && fabsf(w_) < 15.f * vs_) holding_ = true;
  } else holding_ = false;

  float u = 0;
  if (!holding_) {
    float ff = 0;
    if (p_.useProfile && p_.K > 1.f) ff = (p_.tau * aRef + refV_) / p_.K;
    float d = p_.useProfile ? (refV_ - w_) : (-w_);   // D trên đo lường -> không giật khi đổi đích
    float uBase = p_.kp * e + p_.kd * d + ff;

    // Chống bão hoà tích phân: chỉ tích phân khi chưa bão hoà hoặc khi tích phân kéo u về
    float iNew = integ_ + e * dt;
    float uTry = uBase + p_.ki * iNew;
    uTry += p_.uDead * clampf(uTry / 0.02f, -1.f, 1.f);
    if (fabsf(uTry) < p_.uMax || sgnf(e) != sgnf(uTry)) integ_ = iNew;
    if (p_.ki > 1e-9f) { float lim = 0.6f / p_.ki; integ_ = clampf(integ_, -lim, lim); }

    float uLin = uBase + p_.ki * integ_;
    u = uLin + p_.uDead * clampf(uLin / 0.02f, -1.f, 1.f);   // bù vùng chết (mượt quanh 0)
    u = clampf(u, -p_.uMax, p_.uMax);
  }
  metricsStep();
  faultStep(target_ - th_, u);
  return u;
}

// ---------------------------------------------------------------------------
void Controller::enterRun() {
  if (state_ != CtrlState::RUN) {
    ref_ = th_; refV_ = 0; integ_ = 0;
  }
  state_ = CtrlState::RUN;
  holding_ = false;
  wdOn_ = stOn_ = false;
  msg_ = "Đang chạy";
}

void Controller::setTarget(float deg) {
  if (state_ == CtrlState::TUNE) return;
  if (hs_) homeEnd("Đã huỷ dò công tắc (có lệnh mới)", false);
  enterRun();
  target_ = clampLimit(deg);
  if (!p_.useProfile) integ_ = 0;  // như project cũ: reset tích phân khi đổi đích
  startMetrics();
}

void Controller::jog(float d) { setTarget((state_ == CtrlState::RUN ? target_ : th_) + d); }

bool Controller::trackTo(float deg) {
  if (state_ != CtrlState::RUN || hs_) return false;
  target_ = clampLimit(deg);
  return true;
}

void Controller::stop() {
  if (state_ == CtrlState::TUNE) { abortTune(); }
  if (hs_) homeEnd("Đã huỷ dò công tắc", false);
  state_ = CtrlState::IDLE;
  msg_ = "Đã ngắt motor (bấm Chạy/nhập góc để tiếp tục)";
  mActive_ = false;
}

void Controller::onZero() {
  limHas_[0] = limHas_[1] = false;
  zeroOff_ = 0; homed_ = false;         // tự đặt 0 bằng tay -> mất mốc công tắc, cần về gốc lại
  if (hs_) homeEnd("Đã huỷ dò công tắc", false);      // gốc encoder đổi -> vị trí công tắc đã học không còn đúng
  for (int i = 0; i < 8; i++) hist_[i] = 0;
  th_ = 0; w_ = 0;
  target_ = ref_ = 0; refV_ = 0; integ_ = 0;
  mActive_ = false;
}

void Controller::setMode(bool useProfile) {
  p_.useProfile = useProfile;
  ref_ = th_; refV_ = 0; integ_ = 0;
}

// ---------------------------------------------------------------------------
//  DÒ SỐ XUNG / VÒNG
// ---------------------------------------------------------------------------
void Controller::startCal() {
  if (state_ == CtrlState::TUNE) abortTune();
  state_ = CtrlState::CAL;
  calStart_ = counts_;
  calU_ = 0;
  holding_ = false;
  mActive_ = false;
  msg_ = "Dò xung/vòng: đánh dấu trục ra, quay đúng N vòng rồi bấm \"Nhận thông số\"";
}

void Controller::calRun(float u) {
  if (state_ != CtrlState::CAL) return;
  calU_ = clampf(u, -p_.uMax, p_.uMax);
  calUTime_ = now_;
}

bool Controller::finishCal(float revs) {
  if (state_ != CtrlState::CAL || revs <= 0.f) return false;
  float cpr = fabsf((float)(counts_ - calStart_)) / revs;
  if (cpr < 20.f) {
    msg_ = "Dò xung/vòng: đếm được quá ít xung (<20/vòng) -> kiểm tra dây encoder rồi dò lại";
    return false;
  }
  setCpr(cpr);
  return true;
}

void Controller::cancelCal() {
  if (state_ != CtrlState::CAL) return;
  state_ = CtrlState::IDLE;
  msg_ = "Đã huỷ dò xung/vòng";
}

void Controller::setCpr(float cpr) {
  if (cpr < 20.f) return;
  p_.cpr = cpr;
  degPerCount_ = 360.f / cpr;
  vs_ = fminf(1.f, 16600.f / cpr);
  first_ = true;                  // đồng bộ lại góc theo tỉ lệ mới ở chu kỳ sau
  zeroOff_ = 0; homed_ = false; spanOk_ = false;   // đổi tỉ số truyền -> khoảng công tắc cũ sai, phải dò lại
  p_.tuned = false;               // mô hình motor (độ/s) đã sai -> tắt feedforward, cần Auto-tune lại
  p_.K = 0.f; p_.tau = 0.f;
  if (p_.holdBand < 1.2f * degPerCount_) p_.holdBand = 1.2f * degPerCount_;
  state_ = CtrlState::IDLE;
  saveReq_ = true;
  snprintf(report_, sizeof(report_), "Số xung/vòng mới = %.1f -> cần chạy Auto-tune lại", cpr);
  msg_ = "Đã lưu số xung/vòng. Bước tiếp theo: chạy Auto-tune";
}

// Hiệu chỉnh theo góc đo thực tế (vd điện thoại đo độ nghiêng): cùng motor, cùng hộp số, chỉ thước đo "độ" đổi.
// Đổi đơn vị các thông số tính theo độ để motor chạy y như cũ (cùng PWM cho cùng số xung sai lệch) -> không cần Auto-tune lại.
void Controller::rescaleCpr(float cpr) {
  if (cpr < 20.f || p_.cpr < 20.f) return;
  if (state_ == CtrlState::TUNE) abortTune();      // trả thông số về như trước khi tune rồi mới đổi đơn vị
  if (hs_) homeEnd("Đã huỷ dò công tắc", false);
  float k = p_.cpr / cpr;          // 1 độ cũ = k độ mới
  p_.cpr = cpr;
  degPerCount_ = 360.f / cpr;
  vs_ = fminf(1.f, 16600.f / cpr);
  first_ = true;                   // đồng bộ lại góc theo tỉ lệ mới ở chu kỳ sau
  zeroOff_ = 0; homed_ = false; spanOk_ = false;   // khoảng công tắc đã dò tính theo độ cũ -> dò lại
  limHas_[0] = limHas_[1] = false;
  p_.K *= k; p_.vmax *= k; p_.amax *= k;
  p_.kp /= k; p_.ki /= k; p_.kd /= k;
  p_.holdBand = fmaxf(p_.holdBand * k, 1.2f * degPerCount_);
  state_ = CtrlState::IDLE;
  mActive_ = false;
  saveReq_ = true;
  snprintf(report_, sizeof(report_), "Đã hiệu chỉnh số xung/vòng = %.1f theo góc đo thực tế", cpr);
  msg_ = "Đã hiệu chỉnh góc. Motor đang ngắt, đặt góc để chạy tiếp";
}

// ---------------------------------------------------------------------------
void Controller::startMetrics() {
  m_.from = th_; m_.to = target_;
  m_.overshoot = 0; m_.settleMs = -1; m_.finalErr = 0; m_.done = false;
  mStart_ = mLastOut_ = now_;
  mActive_ = fabsf(target_ - th_) > SETTLE_BAND;
}

void Controller::metricsStep() {
  if (!mActive_) return;
  float dir = sgnf(m_.to - m_.from);
  float os = (th_ - m_.to) * dir;
  if (os > m_.overshoot) m_.overshoot = os;
  if (fabsf(m_.to - th_) > SETTLE_BAND) mLastOut_ = now_;
  bool profDone = (ref_ == target_) && (refV_ == 0);
  if (profDone && (now_ - mLastOut_) >= 300) {
    m_.settleMs = (float)(mLastOut_ - mStart_);
    m_.finalErr = m_.to - th_;
    m_.done = true; m_.id++;
    mActive_ = false;
  } else if (now_ - mStart_ > 10000) {
    m_.settleMs = -1; m_.finalErr = m_.to - th_;
    m_.done = true; m_.id++;
    mActive_ = false;
  }
}

// ---------------------------------------------------------------------------
void Controller::fault(const char* why) {
  state_ = CtrlState::FAULT;
  msg_ = why;
  mActive_ = false;
}

void Controller::faultStep(float e, float u) {
  // Sai chiều: đẩy mạnh về phía đích nhưng motor lại chạy ra xa trong > 0.25 s
  bool wrongDir = fabsf(u) > 0.5f * p_.uMax && fabsf(e) > 10.f &&
                  sgnf(u) == sgnf(e) && sgnf(w_) == -sgnf(e) && fabsf(w_) > 30.f * vs_;
  if (wrongDir) {
    if (!wdOn_) { wdOn_ = true; wdStart_ = now_; }
    else if (now_ - wdStart_ > 250)
      fault("LỖI: motor chạy ngược chiều encoder -> hãy chạy Auto-tune (nó tự sửa chiều)");
  } else wdOn_ = false;

  // Kẹt: PWM gần tối đa mà motor không nhúc nhích > 2 s
  bool stall = fabsf(u) >= 0.95f * p_.uMax && fabsf(w_) < 10.f * vs_;
  if (stall) {
    if (!stOn_) { stOn_ = true; stStart_ = now_; }
    else if (now_ - stStart_ > 2000)
      fault("LỖI: motor bị kẹt / mất nguồn 12V / encoder không có tín hiệu");
  } else stOn_ = false;
}

// ===========================================================================
//  AUTO-TUNE
// ===========================================================================
void Controller::startTune(uint8_t aggress) {
  if (state_ == CtrlState::TUNE) return;
  if (limHit_) { msg_ = "Đang chạm công tắc hành trình -> lùi ra khỏi công tắc rồi mới chạy Auto-tune"; return; }
  if (hs_) homeEnd("Đã huỷ dò công tắc", false);
  if (state_ == CtrlState::CAL) state_ = CtrlState::IDLE;
  backup_ = p_;
  p_.aggress = aggress > 2 ? 2 : aggress;
  state_ = CtrlState::TUNE;
  lamScale_ = 1.f; iter_ = 0; vDir_ = 1.f;
  tuneOrigin_ = th_;              // mốc giới hạn mềm: chỉ quay quanh vị trí hiện tại
  mActive_ = false;
  snprintf(report_, sizeof(report_), "Đang chạy auto-tune...");
  tuneGoto(TS_SETTLE0);
}

void Controller::abortTune() {
  if (state_ != CtrlState::TUNE) return;
  p_ = backup_;
  state_ = CtrlState::IDLE;
  msg_ = "Đã huỷ auto-tune";
  snprintf(report_, sizeof(report_), "Auto-tune bị huỷ, giữ thông số cũ");
}

void Controller::tuneGoto(uint8_t st) {
  ts_ = st;
  tsStart_ = now_;
  stillOn_ = false;
  tuneU_ = 0;
  tStartTh_ = th_;
  bufN_ = 0;
  sampAcc_ = 0;
  msg_ = TUNE_MSG[st];
  progress_ = TUNE_PROG[st];
  if (st == TS_VERIFY) {
    progress_ = (uint8_t)(70 + iter_ * 7);
    ref_ = th_; refV_ = 0; integ_ = 0; holding_ = false;
    // Chỉ đi qua lại giữa mốc và mốc+10° (không cộng dồn -> không quay mãi 1 hướng)
    float a = tuneOrigin_, b = tuneOrigin_ + VERIFY_MOVE;
    target_ = (fabsf(th_ - a) > fabsf(th_ - b)) ? a : b;
    wdOn_ = stOn_ = false;
    startMetrics();
  }
}

bool Controller::stillFor(uint32_t ms) {
  if (fabsf(w_) < 5.f * vs_) {
    if (!stillOn_) { stillOn_ = true; stillStart_ = now_; }
    return (now_ - stillStart_) >= ms;
  }
  stillOn_ = false;
  return (now_ - tsStart_) > 4000;  // chờ tối đa 4 s
}

// Phân tích bước thử: vị trí x(t) của hệ bậc 1 tiệm cận đường thẳng x = vss·(t - tau)
//  -> hồi quy tuyến tính đoạn cuối lấy độ dốc vss và giao điểm -> tau. Bền với nhiễu lượng tử.
bool Controller::analyzeStep(float& K, float& tau) {
  int n = bufN_;
  if (n < 60) return false;
  int m = n / 4; if (m < 40) m = 40;
  int i0 = n - m;
  double st = 0, sx = 0, stt = 0, stx = 0;
  for (int i = i0; i < n; i++) {
    double t = (i + 1) * 0.002, x = buf_[i];
    st += t; sx += x; stt += t * t; stx += t * x;
  }
  double den = m * stt - st * st;
  if (den <= 0) return false;
  double vss = (m * stx - st * sx) / den;
  double b = (sx - vss * st) / m;
  if (vss < 10.0 * vs_) return false;
  tau = (float)(-b / vss);
  if (tau < 0.005f) tau = 0.005f;
  if (tau > 1.0f) tau = 1.0f;
  K = (float)(vss / (uStep_ - p_.uDead));
  return true;
}

void Controller::designGains() {
  static const float LAM[3] = {1.5f, 2.5f, 4.0f};   // độ "gắt": w = lambda / tau
  static const float VF[3] = {0.40f, 0.55f, 0.70f}; // vmax = VF * vận tốc tối đa motor
  static const float AF[3] = {0.15f, 0.25f, 0.28f}; // amax = AF * vận tốc tối đa / tau
  uint8_t a = p_.aggress > 2 ? 2 : p_.aggress;
  float tau = p_.tau, K = p_.K;
  float w = LAM[a] * lamScale_ / tau;
  if (w > 60.f) w = 60.f;                 // giới hạn băng thông do nhiễu encoder & chu kỳ 1 kHz
  // Đặt 3 cực tại -w cho hệ K/(s(tau·s+1)) với PID:
  //   tau·s³ + (1 + K·Kd)s² + K·Kp·s + K·Ki = tau(s + w)³
  p_.kp = 3.f * tau * w * w / K;
  p_.kd = fmaxf(0.f, 3.f * tau * w - 1.f) / K;
  p_.ki = tau * w * w * w / K;
  float s = lamScale_ < 1.f ? lamScale_ : 1.f;
  float vfull = K * (p_.uMax - p_.uDead);
  p_.vmax = fminf(VF[a] * vfull * s, 3600.f);
  p_.amax = fminf(AF[a] * vfull / tau * s, 100000.f);
  if (p_.holdBand < 1.2f * degPerCount_) p_.holdBand = 1.2f * degPerCount_;
}

float Controller::tuneStep(float dt) {
  uint32_t el = now_ - tsStart_;
  float off = th_ - tuneOrigin_;
  if (fabsf(off) > TUNE_HARD) {   // an toàn: lỡ quay quá xa thì cắt motor ngay
    p_ = backup_;
    fault("LỖI auto-tune: quay vượt ±20° quanh vị trí bắt đầu -> đã dừng motor, giữ thông số cũ");
    return 0;
  }
  switch (ts_) {
    case TS_SETTLE0:
      if (stillFor(300)) tuneGoto(TS_DEAD_POS);
      return 0;

    case TS_DEAD_POS:
    case TS_DEAD_NEG: {
      bool pos = (ts_ == TS_DEAD_POS);
      tuneU_ += 0.3f * dt;                      // tăng PWM 30%/giây
      float d = th_ - tStartTh_;
      if (fabsf(d) >= 2.f * vs_) {                    // đã nhúc nhích 2°
        if (pos) {
          if (d < 0) p_.invert = !p_.invert;    // u>0 phải làm góc tăng -> đảo chiều nếu ngược
          uBreak_[0] = tuneU_;
          tuneGoto(TS_WAIT1);
        } else {
          if (d > 0) { fault("LỖI auto-tune: encoder chỉ đếm 1 chiều -> kiểm tra dây encoder kênh B"); return 0; }
          uBreak_[1] = tuneU_;
          tuneGoto(TS_WAIT2);
        }
        return 0;
      }
      if (tuneU_ >= 1.f) {
        fault("LỖI auto-tune: PWM 100% mà encoder không đổi -> kiểm tra nguồn motor, dây ENA/IN1/IN2, dây encoder");
        return 0;
      }
      return pos ? tuneU_ : -tuneU_;
    }

    case TS_WAIT1:
      if (stillFor(200)) tuneGoto(TS_DEAD_NEG);
      return 0;

    case TS_WAIT2:
      if (stillFor(200)) {
        // Ma sát động nhỏ hơn ma sát tĩnh -> lấy 80% ngưỡng bắt đầu quay
        p_.uDead = 0.8f * 0.5f * (uBreak_[0] + uBreak_[1]);
        if (p_.uDead > 0.6f) p_.uDead = 0.6f;
        uStep_ = p_.uDead + 0.5f * (p_.uMax - p_.uDead);
        tuneGoto(TS_STEP_POS);
      }
      return 0;

    case TS_STEP_POS:
    case TS_STEP_NEG: {
      float sg = (ts_ == TS_STEP_POS) ? 1.f : -1.f;
      sampAcc_ += dt;
      if (sampAcc_ >= 0.002f && bufN_ < NBUF) { sampAcc_ -= 0.002f; buf_[bufN_++] = (th_ - tStartTh_) * sg; }
      int n = bufN_;
      bool end = false;
      if (n >= NBUF) end = true;
      else if (n >= 100 && fabsf(off) > TUNE_SPAN) end = true;   // chạm giới hạn mềm -> dừng bước đo sớm, dùng dữ liệu đã có
      else if (n >= 150) {
        float v1 = (buf_[n - 1] - buf_[n - 26]) / 0.05f;
        float v0 = (buf_[n - 26] - buf_[n - 51]) / 0.05f;
        float tol = fmaxf(0.03f * fabsf(v1), n >= 250 ? 12.f * vs_ : 0.f);
        if (fabsf(v1) > 20.f * vs_ && fabsf(v1 - v0) < tol) end = true;
        if (n >= 250 && v1 < 20.f * vs_) {
          fault("LỖI auto-tune: motor không chạy ở bước đo đáp ứng (tải quá nặng / nguồn yếu?)");
          return 0;
        }
      }
      if (end) {
        int k = (ts_ == TS_STEP_POS) ? 0 : 1;
        if (!analyzeStep(idK_[k], idTau_[k])) { fault("LỖI auto-tune: không phân tích được đáp ứng motor"); return 0; }
        tuneGoto(ts_ == TS_STEP_POS ? TS_WAIT3 : TS_WAIT4);
        return 0;
      }
      return sg * uStep_;
    }

    case TS_WAIT3:
      if (stillFor(200)) tuneGoto(TS_STEP_NEG);
      return 0;

    case TS_WAIT4:
      if (stillFor(300)) {
        p_.K = 0.5f * (idK_[0] + idK_[1]);
        p_.tau = 0.5f * (idTau_[0] + idTau_[1]);
        p_.useProfile = true;
        designGains();
        tuneGoto(TS_VERIFY);
      }
      return 0;

    case TS_VERIFY: {
      float u = runStep(dt);
      if (state_ == CtrlState::FAULT) return 0;
      bool timeout = el > 5000;
      if (m_.done || timeout) {
        bool settled = m_.done && m_.settleMs >= 0;
        bool good = settled && m_.overshoot <= OVERSHOOT_OK;
        if (!good && iter_ < 3) {
          if (!settled) { p_.uDead *= 0.85f; lamScale_ *= 0.75f; }
          else lamScale_ *= 0.7f;
          iter_++;
          designGains();
          vDir_ = -vDir_;
          tuneGoto(TS_VERIFY);
          return u;
        }
        // Hoàn tất
        p_.tuned = true;
        saveReq_ = true;
        state_ = CtrlState::RUN;
        target_ = tuneOrigin_;          // chạy xong thì quay về đúng vị trí lúc bấm auto-tune
        progress_ = 100;
        msg_ = good ? "Auto-tune xong! Đã lưu thông số" : "Auto-tune xong (chưa đạt yêu cầu hoàn toàn) - đã lưu";
        snprintf(report_, sizeof(report_),
                 "K=%.0f độ/s/u, tau=%.0f ms, vùng chết=%.0f%%, chiều=%s | Kp=%.5f Ki=%.5f Kd=%.6f | "
                 "vmax=%.0f°/s amax=%.0f°/s² | chạy thử 10°: tới đích %.0f ms, vọt lố %.2f°, sai số %.2f° (%d lần chỉnh)",
                 p_.K, p_.tau * 1000.f, p_.uDead * 100.f, p_.invert ? "đảo" : "thuận",
                 p_.kp, p_.ki, p_.kd, p_.vmax, p_.amax,
                 m_.settleMs, m_.overshoot, m_.finalErr, iter_);
      }
      return u;
    }
  }
  return 0;
}

// ===========================================================================
//  CÔNG TẮC HÀNH TRÌNH
// ===========================================================================
void Controller::limitEnable(bool en) {
  limEn_ = en;
  if (!en) {
    limHit_ = limPend_ = false; lockDir_ = 0; limCnt_ = 0; limHas_[0] = limHas_[1] = false;
    homed_ = false;
    if (hs_) homeEnd("Đã tắt công tắc hành trình -> huỷ dò", false);
  }
}

void Controller::limitInput(bool raw, float lastU) {
  limRaw_ = raw;
  limLastU_ = lastU;
}

float Controller::limitGate(float u) const {
  if (lockDir_ != 0 && u * lockDir_ > 0.f) return 0.f;                          // đang chạm
  if (hs_) return u;                                                            // đang dò: được đi tới công tắc
  if (homed_ && spanOk_) {                                                      // đã dò 2 công tắc: khoá ngoài [0, span]
    if (u > 0.f && th_ >= span_ - LIM_GATE_GAP) return 0.f;
    if (u < 0.f && th_ <= LIM_GATE_GAP) return 0.f;
  }
  if (u > 0.f && limHas_[0] && th_ >= limPos_[0] - LIM_GATE_GAP) return 0.f;     // sát công tắc + đã học
  if (u < 0.f && limHas_[1] && th_ <= limPos_[1] + LIM_GATE_GAP) return 0.f;     // sát công tắc − đã học
  return u;
}

void Controller::limitEngage(int8_t dir) {
  lockDir_ = dir;
  limPos_[dir > 0 ? 0 : 1] = th_;
  limHas_[dir > 0 ? 0 : 1] = true;
  limEvt_ = true;
  if (state_ == CtrlState::TUNE) p_ = backup_;   // huỷ auto-tune, giữ thông số cũ
  state_ = CtrlState::RUN;
  ref_ = th_; refV_ = 0; integ_ = 0;
  holding_ = false;
  wdOn_ = stOn_ = false;
  mActive_ = false;
  target_ = th_ - dir * LIM_BACKOFF;             // lùi ngược lại 10°
  msg_ = dir > 0 ? "CHẠM CÔNG TẮC HÀNH TRÌNH (chiều +) -> đã dừng, lùi 10°. Chiều + bị khoá tới khi rời công tắc"
                 : "CHẠM CÔNG TẮC HÀNH TRÌNH (chiều −) -> đã dừng, lùi 10°. Chiều − bị khoá tới khi rời công tắc";
}

// Góc đích đi tiếp vào chiều đang bị khoá -> giữ tại chỗ
float Controller::clampLimit(float deg) {
  if (lockDir_ != 0 && (deg - th_) * lockDir_ > 0.f) {
    msg_ = "Đang chạm công tắc hành trình: chỉ cho chạy chiều ngược lại";
    return ((target_ - th_) * lockDir_ <= 0.f) ? target_ : th_;   // đang lùi thì cứ lùi tiếp
  }
  if (homed_ && spanOk_) {
    float lo = RANGE_MARGIN, hi = span_ - RANGE_MARGIN;
    if (deg < lo) { deg = lo; msg_ = "Lệnh ngoài khoảng 2 công tắc -> chỉ chạy tới 2° trên công tắc MIN"; }
    if (deg > hi) { deg = hi; msg_ = "Lệnh ngoài khoảng 2 công tắc -> chỉ chạy tới 2° dưới công tắc MAX"; }
  }
  if (limHas_[0] && deg > limPos_[0] - LIM_STOP_GAP) {
    deg = limPos_[0] - LIM_STOP_GAP;
    msg_ = "Lệnh vượt công tắc hành trình chiều + -> chỉ chạy tới cách công tắc 2°";
  }
  if (limHas_[1] && deg < limPos_[1] + LIM_STOP_GAP) {
    deg = limPos_[1] + LIM_STOP_GAP;
    msg_ = "Lệnh vượt công tắc hành trình chiều − -> chỉ chạy tới cách công tắc 2°";
  }
  return deg;
}

// ===========================================================================
//  DÒ 2 CÔNG TẮC / VỀ GỐC  (chạy trong trạng thái RUN, dùng lại cơ chế chạm -> dừng -> lùi 10°)
// ===========================================================================
bool Controller::startHome(bool full) {
  if (!limEn_) { msg_ = "Chưa bật công tắc hành trình cho động cơ này"; return false; }
  if (state_ == CtrlState::TUNE || state_ == CtrlState::CAL) { msg_ = "Đang Auto-tune / dò xung, chờ xong rồi dò công tắc"; return false; }
  if (!full && !spanOk_) { msg_ = "Chưa có khoảng 2 công tắc -> bấm \"Dò 2 công tắc\" trước"; return false; }
  if (limHit_) { msg_ = "Đang chạm công tắc -> dùng nút +/− lùi ra khỏi công tắc rồi dò lại"; return false; }
  if (hs_) return true;
  homeFull_ = full;
  homed_ = false;
  hVmax_ = p_.vmax;
  p_.vmax = fminf(p_.vmax, HOME_V);
  enterRun();
  ref_ = th_; refV_ = 0; integ_ = 0;
  hs_ = 1; hsStart_ = th_;
  target_ = th_ - HOME_TRAVEL;
  mActive_ = false;
  msg_ = full ? "Dò công tắc 1/2: đang chạy chậm chiều − tìm công tắc MIN" : "Về gốc: đang chạy chậm chiều − tìm công tắc MIN";
  return true;
}

void Controller::homeEnd(const char* why, bool ok) {
  hs_ = 0;
  p_.vmax = hVmax_;
  msg_ = why;
  if (!ok) { ref_ = th_; refV_ = 0; target_ = th_; }
}

void Controller::shiftZero(float d) {   // dời gốc: góc mới = góc cũ − d
  zeroOff_ += d;
  th_ -= d; target_ -= d; ref_ -= d;
  for (int i = 0; i < 8; i++) hist_[i] -= d;
  limPos_[0] -= d; limPos_[1] -= d;
}

void Controller::homeStep() {
  if (state_ == CtrlState::FAULT) { hs_ = 0; p_.vmax = hVmax_; return; }
  bool done = (ref_ == target_) && (refV_ == 0) && fabsf(w_) < 3.f * vs_ && !limHit_;
  switch (hs_) {
    case 1:   // tìm MIN
    case 3:   // tìm MAX
      if (lockDir_ != 0) {                         // vừa chạm -> limitEngage đã cho lùi 10°
        int8_t want = (hs_ == 1) ? -1 : 1;
        if (lockDir_ != want) { homeEnd("LỖI dò công tắc: chạm công tắc sai chiều -> chạy Auto-tune để sửa chiều motor", false); state_ = CtrlState::FAULT; return; }
        if (hs_ == 1) hNeg_ = limPos_[1];
        hs_++;
        msg_ = hs_ == 2 ? "Đã chạm công tắc MIN, đang lùi 10°" : "Đã chạm công tắc MAX, đang lùi 10°";
      } else if (fabsf(th_ - hsStart_) > HOME_TRAVEL - 2.f) {
        homeEnd("LỖI dò công tắc: đã quay 400° mà không thấy công tắc -> kiểm tra dây / chân GPIO", false);
        state_ = CtrlState::FAULT;
      }
      break;
    case 2:   // lùi khỏi MIN
      if (!done) break;
      shiftZero(hNeg_);                            // công tắc MIN = 0°
      if (!homeFull_) {
        homed_ = spanOk_;
        homeEnd(homed_ ? "Về gốc xong: công tắc MIN = 0°, đã khoá trong khoảng 2 công tắc" : "Về gốc xong", true);
        break;
      }
      hs_ = 3; hsStart_ = th_;
      target_ = th_ + HOME_TRAVEL;
      msg_ = "Dò công tắc 2/2: đang chạy chậm chiều + tìm công tắc MAX";
      break;
    case 4: { // lùi khỏi MAX -> xong
      if (!done) break;
      span_ = limPos_[0];                          // MIN đã = 0 nên vị trí MAX chính là khoảng
      spanOk_ = span_ > 1.f;
      homed_ = spanOk_;
      homeSave_ = spanOk_;
      static char buf[120];
      snprintf(buf, sizeof(buf), "Dò xong: công tắc MIN = 0°, MAX = %.1f°. Đã lưu, lệnh bị kẹp trong %.0f° … %.1f°",
               span_, RANGE_MARGIN, span_ - RANGE_MARGIN);
      homeEnd(buf, true);
      break;
    }
  }
}
