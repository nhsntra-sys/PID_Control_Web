#include "tracker.h"
#include <math.h>

static const float MAX_LAG = 5.f;   // góc đích không được chạy trước góc thực quá 5° (motor đuổi không kịp thì chờ)

static inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

void Tracker::begin(const TrackParams& p, uint8_t validMask) {
  mask_ = validMask;
  setParams(p);
  on_ = false; dir_ = 0; move_ = 0;
  st_ = TrackState::OFF;
  primed_ = false;
}

void Tracker::setParams(const TrackParams& np) {
  TrackParams p = np;
  if (p.chA >= LDR_N) p.chA = 0;
  if (p.chB >= LDR_N) p.chB = 1;
  p.thStart = clampf(p.thStart, 1.f, 4095.f);
  p.thStop = clampf(p.thStop, 0.f, p.thStart);           // ngưỡng dừng luôn <= ngưỡng bắt đầu
  p.speed = clampf(p.speed, 0.1f, 360.f);
  if (p.minDeg > p.maxDeg) { float t = p.minDeg; p.minDeg = p.maxDeg; p.maxDeg = t; }
  p.filterMs = clampf(p.filterMs, 0.f, 5000.f);
  p_ = p;
  if (on_ && !pairOk()) { on_ = false; msg_ = "Đã tắt bám sáng: cặp LDR không hợp lệ"; }
}

bool Tracker::pairOk() const {
  return p_.chA != p_.chB && (mask_ >> p_.chA & 1) && (mask_ >> p_.chB & 1);
}

bool Tracker::setEnabled(bool on, Controller& c) {
  dir_ = 0; move_ = 0;
  if (!on) {
    on_ = false; st_ = TrackState::OFF;
    msg_ = "Bám sáng đang tắt";
    return true;
  }
  if (!pairOk()) { msg_ = "Không bật được: chọn 2 LDR khác nhau và đã gắn chân"; return false; }
  CtrlStatus s = c.status();
  if (s.state == CtrlState::TUNE || s.state == CtrlState::CAL) {
    msg_ = "Không bật được: đang Auto-tune / dò xung/vòng"; return false;
  }
  if (s.state == CtrlState::FAULT) { msg_ = "Không bật được: motor đang báo LỖI (xem trang PID)"; return false; }
  if (s.state != CtrlState::RUN) c.setTarget(s.pos);   // đang ngắt motor -> bật lại, giữ vị trí hiện tại
  on_ = true;
  st_ = TrackState::BALANCED;
  msg_ = "Đang bám sáng";
  return true;
}

void Tracker::update(const float raw[LDR_N], float dt, Controller& c) {
  // ---- Lọc thông thấp (EMA) ----
  float a = (p_.filterMs <= 0.f) ? 1.f : dt / (dt + p_.filterMs * 1e-3f);
  for (int i = 0; i < LDR_N; i++) {
    if (raw[i] < 0.f) { v_[i] = -1.f; continue; }
    v_[i] = primed_ ? v_[i] + a * (raw[i] - v_[i]) : raw[i];
  }
  primed_ = true;

  move_ = 0;
  if (!on_) { st_ = TrackState::OFF; dir_ = 0; return; }

  CtrlStatus s = c.status();
  if (s.state != CtrlState::RUN) {   // người dùng ngắt motor / lỗi / auto-tune -> tắt bám sáng cho an toàn
    on_ = false; dir_ = 0; st_ = TrackState::OFF;
    msg_ = s.state == CtrlState::FAULT ? "Bám sáng đã tắt vì motor báo LỖI"
                                       : "Bám sáng đã tắt vì motor bị ngắt / đang auto-tune";
    return;
  }

  // ---- Quyết định có quay hay không (có vùng trễ) ----
  float d = v_[p_.chA] - v_[p_.chB];
  float ad = fabsf(d);
  int8_t sd = d > 0 ? 1 : -1;
  if (dir_ == 0) {
    if (ad > p_.thStart) dir_ = sd;
  } else if (sd != dir_ || ad < p_.thStop) {
    dir_ = (ad > p_.thStart) ? sd : 0;
  }
  if (dir_ == 0) { st_ = TrackState::BALANCED; msg_ = "Cân bằng — motor giữ yên"; return; }

  // ---- Dời góc đích từ từ ----
  int8_t m = p_.invert ? -dir_ : dir_;
  float tgt = s.target;
  if (p_.useLimits && ((m > 0 && tgt >= p_.maxDeg) || (m < 0 && tgt <= p_.minDeg))) {
    st_ = TrackState::LIMIT;
    msg_ = m > 0 ? "Chạm giới hạn góc lớn nhất — không quay tiếp" : "Chạm giới hạn góc nhỏ nhất — không quay tiếp";
    return;
  }
  move_ = m;
  if ((tgt - s.pos) * m > MAX_LAG) {   // motor chưa đuổi kịp góc đích -> chờ
    st_ = TrackState::WAITING;
    msg_ = "Đang chờ motor đuổi kịp (tải nặng? giảm tốc độ bám)";
    return;
  }
  float nt = tgt + m * p_.speed * dt;
  if (p_.useLimits) nt = (m > 0) ? fminf(nt, p_.maxDeg) : fmaxf(nt, p_.minDeg);
  c.trackTo(nt);
  st_ = TrackState::MOVING;
  msg_ = m > 0 ? "Lệch sáng — đang quay chiều + (góc tăng)" : "Lệch sáng — đang quay chiều − (góc giảm)";
}

TrackStatus Tracker::status() const {
  TrackStatus s;
  s.on = on_;
  s.state = st_;
  for (int i = 0; i < LDR_N; i++) s.v[i] = v_[i];
  s.diff = (p_.chA < LDR_N && p_.chB < LDR_N && v_[p_.chA] >= 0 && v_[p_.chB] >= 0) ? v_[p_.chA] - v_[p_.chB] : 0.f;
  s.move = move_;
  s.msg = msg_;
  return s;
}
