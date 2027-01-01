#pragma once
// ============================================================================
//  Bộ điều khiển vị trí — KHÔNG phụ thuộc Arduino (chạy được cả trên PC để mô phỏng)
//
//  Chế độ "Quỹ đạo + PID" (mặc định):
//     1. Bộ tạo quỹ đạo hình thang: điểm tham chiếu tăng tốc -> chạy đều -> giảm tốc tới đích
//     2. Feedforward từ mô hình motor: u_ff = (tau*a_ref + v_ref)/K   (đẩy trước, PID chỉ sửa sai)
//     3. PID: D tính trên (v_ref - v_đo) nên không bị "giật" khi đổi đích,
//        chống bão hoà tích phân, bù vùng chết (deadzone) của motor + L298N,
//        vùng giữ (hold band) để motor không rung khi đã tới đích.
//  Chế độ "PID thường": nhảy thẳng tới đích như project cũ (để so sánh).
//
//  Auto-tune (tự dò thông số):
//     B1. Dò chiều quay & vùng chết: tăng PWM từ từ tới khi motor nhúc nhích (2 chiều)
//     B2. Nhận dạng mô hình: đặt PWM bậc thang, đo vận tốc -> K (độ/s trên 1 đơn vị PWM), tau (s)
//     B3. Thiết kế PID bằng đặt cực (3 cực thực trùng nhau tại -w, w = lambda/tau) -> không vọt lố
//     B4. Chạy thử 90°, nếu vọt lố / không ổn định -> giảm độ "gắt" và thử lại (tối đa 4 lần)
// ============================================================================
#include <stdint.h>

enum class CtrlState : uint8_t { IDLE = 0, RUN = 1, TUNE = 2, FAULT = 3, CAL = 4 };

struct CtrlParams {
  // PID (đơn vị: u là PWM chuẩn hoá -1..1, góc tính bằng độ)
  float kp = 0.0055f;     // u / độ           (≈ Kp=1.5 của project cũ quy đổi)
  float ki = 0.0073f;     // u / (độ·s)
  float kd = 0.00013f;    // u / (độ/s)
  // Quỹ đạo
  float vmax = 360.f;     // độ/s
  float amax = 1440.f;    // độ/s²
  // Motor
  float uDead = 0.0f;     // vùng chết 0..1 (PWM tối thiểu để motor bắt đầu quay)
  float uMax = 0.9f;      // PWM tối đa 0..1
  float K = 0.f;          // hệ số khuếch đại motor: độ/s trên 1 đơn vị u (0 = chưa dò -> tắt feedforward)
  float tau = 0.f;        // hằng số thời gian cơ (s)
  float holdBand = 0.4f;  // |sai số| nhỏ hơn -> ngắt motor, giữ yên
  bool useProfile = true; // true: Quỹ đạo+FF+PID, false: PID thường
  bool invert = true;     // đảo chiều motor (auto-tune tự xác định)
  bool tuned = false;
  float cpr = 0.f;        // số xung encoder (x4) trên 1 vòng TRỤC RA (sau hộp số). 0 = dùng giá trị trong config.h
  uint8_t aggress = 1;    // 0 mềm, 1 vừa, 2 nhanh
};

struct MoveMetrics {
  float from = 0, to = 0;
  float overshoot = 0;    // độ vượt quá đích (độ)
  float settleMs = -1;    // thời gian tới và nằm yên trong ±1° (ms), -1 = chưa/không ổn định
  float finalErr = 0;     // sai số cuối (độ)
  bool done = false;
  uint32_t id = 0;        // tăng mỗi lần có kết quả mới
};

struct CtrlStatus {
  CtrlState state;
  float pos, vel, target, ref, refV, u;
  bool holding;
  const char* msg;        // mô tả trạng thái / bước auto-tune / lỗi
  uint8_t tuneProgress;   // 0..100
  int32_t calCounts;      // số xung đếm được từ lúc bắt đầu dò (chế độ CAL)
};

class Controller {
public:
  void begin(const CtrlParams& p);   // p.cpr phải > 0

  // ---- Dò số xung/vòng (hiệu chuẩn tỉ số truyền) ----
  void startCal();                      // ngắt motor, bộ đếm dò = 0
  void calRun(float u);                 // cho motor quay chậm khi đang dò (phải gửi lại mỗi < 300 ms)
  bool finishCal(float revs);           // cpr = |xung đếm được| / số vòng. false nếu quá ít xung
  void cancelCal();
  void setCpr(float cpr);               // đặt cpr (tay hoặc sau khi dò) -> cần Auto-tune lại
  void rescaleCpr(float cpr);           // hiệu chỉnh cpr theo góc đo thực tế: co các thông số theo tỉ lệ, GIỮ kết quả Auto-tune

  // Gọi đều đặn ở 1 kHz. counts = số xung encoder, trả về u logic (-1..1)
  float update(int32_t counts, float dt, uint32_t nowMs);

  void setTarget(float deg);          // đặt góc đích tuyệt đối (độ)
  void jog(float deltaDeg);           // cộng thêm vào góc đích
  bool trackTo(float deg);            // dời góc đích từ từ (bám sáng). Chỉ chạy khi đang RUN, không reset đo đạc
  void stop();                        // ngắt motor (IDLE)
  void onZero();                      // gọi SAU khi reset encoder về 0
  void setMode(bool useProfile);
  void startTune(uint8_t aggress);
  void abortTune();

  const CtrlParams& params() const { return p_; }
  void setParams(const CtrlParams& p);
  CtrlStatus status() const;
  const MoveMetrics& metrics() const { return m_; }
  const char* tuneReport() const { return report_; }
  bool takeSaveRequest() { bool r = saveReq_; saveReq_ = false; return r; }

  // ---- Công tắc hành trình (2 công tắc NC nối tiếp trên 1 chân -> chỉ biết "đang chạm", chiều suy ra từ chiều quay) ----
  //  Gọi limitInput() mỗi chu kỳ TRƯỚC update(): raw = true khi chân báo chạm (hoặc đứt dây),
  //  lastU = u logic đã xuất ra motor ở chu kỳ trước (+ = góc tăng).
  //  Chạm khi đang quay -> dừng, tự lùi LIM_BACKOFF độ, khoá chiều vừa chạm tới khi rời công tắc.
  //  Sau update(), mọi u (kể cả chạy tay) phải qua limitGate().
  void limitEnable(bool en);
  void limitInput(bool raw, float lastU);
  float limitGate(float u) const;
  // Vị trí công tắc đã học được (lần chạm gần nhất) theo từng chiều: sau khi lùi ra vẫn không cho vượt qua.
  // Xoá khi "Đặt vị trí = 0", khi tắt công tắc, hoặc khi khởi động lại.
  bool limitKnown(int8_t dir) const { return limHas_[dir > 0 ? 0 : 1]; }
  float limitPos(int8_t dir) const { return limPos_[dir > 0 ? 0 : 1]; }
  bool limitHit() const { return limHit_; }
  int8_t limitDir() const { return lockDir_; }    // +1 / -1 = chiều đang bị khoá, 0 = không khoá
  bool takeLimitEvent() { bool r = limEvt_; limEvt_ = false; return r; }

  // ---- Dò 2 công tắc / về gốc ----
  //  full = true : chạy chậm chiều − tới công tắc MIN, lùi, chạy chiều + tới công tắc MAX, lùi -> đo khoảng [0, span]
  //  full = false: chỉ tìm công tắc MIN (dùng span đã lưu)
  //  Công tắc MIN luôn được đặt = 0°. Sau khi về gốc, mọi lệnh bị kẹp trong [biên, span − biên].
  bool startHome(bool full);
  void setSpan(float span, bool valid) { span_ = span; spanOk_ = valid && span > 1.f; }
  bool homed() const { return homed_; }
  bool spanValid() const { return spanOk_; }
  float span() const { return span_; }
  uint8_t homeStage() const { return hs_; }
  bool takeHomeSave() { bool r = homeSave_; homeSave_ = false; return r; }

private:
  float runStep(float dt);
  float tuneStep(float dt);
  void profileStep(float dt);
  void startMetrics();
  void metricsStep();
  void faultStep(float e, float u);
  void fault(const char* why);
  void enterRun();
  void designGains();
  bool analyzeStep(float& K, float& tau);
  void tuneGoto(uint8_t st);
  bool stillFor(uint32_t ms);

  CtrlParams p_, backup_;
  float degPerCount_ = 360.f / 1332.f;
  float vs_ = 1.f;   // hệ số co ngưỡng tốc độ (°/s) theo tỉ số truyền: = min(1, 16600/cpr)
  CtrlState state_ = CtrlState::RUN;
  bool first_ = true;
  int32_t counts_ = 0, calStart_ = 0;
  float calU_ = 0;
  uint32_t calUTime_ = 0;

  // đo
  float hist_[8] = {0};
  uint8_t hi_ = 0;
  float th_ = 0, w_ = 0, u_ = 0;
  uint32_t now_ = 0;

  // điều khiển
  float target_ = 0, ref_ = 0, refV_ = 0, integ_ = 0;
  bool holding_ = false;

  // metrics
  MoveMetrics m_;
  bool mActive_ = false;
  uint32_t mStart_ = 0, mLastOut_ = 0;

  // lỗi
  bool wdOn_ = false, stOn_ = false;
  uint32_t wdStart_ = 0, stStart_ = 0;
  const char* msg_ = "Sẵn sàng";

  // auto-tune
  uint8_t ts_ = 0;
  uint32_t tsStart_ = 0, stillStart_ = 0;
  bool stillOn_ = false;
  float tuneU_ = 0, tStartTh_ = 0, uStep_ = 0;
  float uBreak_[2] = {0, 0};
  float idK_[2] = {0, 0}, idTau_[2] = {0, 0};
  static const int NBUF = 900;          // 900 mẫu x 2 ms = 1.8 s
  float buf_[NBUF];
  int bufN_ = 0;
  float sampAcc_ = 0;
  float lamScale_ = 1.f;
  int iter_ = 0;
  float vDir_ = 1.f;
  float tuneOrigin_ = 0;               // vị trí lúc bắt đầu auto-tune (mốc giới hạn mềm)
  uint8_t progress_ = 0;
  char report_[320] = "Chưa chạy auto-tune";
  bool saveReq_ = false;

  // công tắc hành trình
  void limitEngage(int8_t dir);
  float clampLimit(float deg);
  bool limEn_ = false, limRaw_ = false, limHit_ = false, limPend_ = false, limEvt_ = false;
  uint8_t limCnt_ = 0;
  int8_t lockDir_ = 0;
  float limLastU_ = 0, limHitPos_ = 0;
  void homeStep();
  void homeEnd(const char* why, bool ok);
  void shiftZero(float d);
  uint8_t hs_ = 0;                     // 0 = không dò, 1 tìm MIN, 2 lùi, 3 tìm MAX, 4 lùi
  bool homeFull_ = false, homed_ = false, spanOk_ = false, homeSave_ = false;
  float span_ = 0, zeroOff_ = 0, hsStart_ = 0, hNeg_ = 0, hVmax_ = 0;
  float limPos_[2] = {0, 0};           // [0] = công tắc chiều +, [1] = chiều −
  bool limHas_[2] = {false, false};
};
