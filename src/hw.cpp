#include "hw.h"
#include "config.h"
#include "soc/gpio_reg.h"
#include "esp_timer.h"

// ============================ ENCODER ============================
// Trạng thái = (A<<1)|B. Bảng tra: chỉ số = (trạng thái cũ << 2) | trạng thái mới.
// Chuyển trạng thái không hợp lệ (nhảy 2 bước do nhiễu) -> 0, tự loại bỏ nhiễu.
// Chiều +: A lên khi B đang ở mức cao (giống project cũ).
static DRAM_ATTR const int8_t QTAB[16] = {0, +1, -1, 0, -1, 0, 0, +1, +1, 0, 0, -1, 0, -1, +1, 0};
static const uint8_t ENC_A[MOTOR_N] = {ENC_A_PIN, ENC2_A_PIN};
static const uint8_t ENC_B[MOTOR_N] = {ENC_B_PIN, ENC2_B_PIN};
static volatile int32_t encCount[MOTOR_N] = {0, 0};
static volatile uint8_t encState[MOTOR_N] = {0, 0};
static portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;

// ---- Chẩn đoán encoder (trang /enc) ----
static volatile uint32_t dEdgeA[MOTOR_N], dEdgeB[MOTOR_N];   // số cạnh của riêng kênh A / riêng kênh B
static volatile uint32_t dBad[MOTOR_N];                      // A và B đổi CÙNG LÚC = mất 1 xung (nhảy 2 bước)
static volatile uint32_t dGlitch[MOTOR_N];                   // có ngắt nhưng mức không đổi = xung nhiễu rất ngắn
static int32_t dMark[MOTOR_N];                               // mốc 0 riêng của trang /enc (vị trí PID giữ nguyên)
// Chụp dạng sóng: lưu ENC_CAP_N lần đổi trạng thái kế tiếp (thời điểm µs + trạng thái A/B)
static EncEvent capBuf[MOTOR_N][ENC_CAP_N];
static volatile uint16_t capN[MOTOR_N];
static volatile bool capOn[MOTOR_N];
static int64_t capT0[MOTOR_N];
static uint8_t capS0[MOTOR_N];

static inline uint32_t IRAM_ATTR fastRead(uint8_t pin) {
  return pin < 32 ? (REG_READ(GPIO_IN_REG) >> pin) & 1u : (REG_READ(GPIO_IN1_REG) >> (pin - 32)) & 1u;
}

static inline void IRAM_ATTR encStep(int m, uint8_t pa, uint8_t pb) {
  uint8_t s = (uint8_t)((fastRead(pa) << 1) | fastRead(pb));
  portENTER_CRITICAL_ISR(&encMux);
  uint8_t d = s ^ encState[m];
  if (d == 0) dGlitch[m]++;
  else if (d == 3) dBad[m]++;
  else if (d == 2) dEdgeA[m]++;
  else dEdgeB[m]++;
  encCount[m] += QTAB[(encState[m] << 2) | s];
  encState[m] = s;
  if (capOn[m] && capN[m] < ENC_CAP_N) {
    capBuf[m][capN[m]].us = (uint32_t)(esp_timer_get_time() - capT0[m]);
    capBuf[m][capN[m]].s = s;
    capN[m]++;
  }
  portEXIT_CRITICAL_ISR(&encMux);
}
static void IRAM_ATTR encIsr0() { encStep(0, ENC_A_PIN, ENC_B_PIN); }
static void IRAM_ATTR encIsr1() { encStep(1, ENC2_A_PIN, ENC2_B_PIN); }

void encoderBegin() {
  void (*isr[MOTOR_N])() = {encIsr0, encIsr1};
  for (int m = 0; m < MOTOR_N; m++) {
    pinMode(ENC_A[m], INPUT_PULLUP);   // có pull-up nội (vô hại nếu module encoder đã có sẵn)
    pinMode(ENC_B[m], INPUT_PULLUP);
    encState[m] = (uint8_t)((digitalRead(ENC_A[m]) << 1) | digitalRead(ENC_B[m]));
    attachInterrupt(digitalPinToInterrupt(ENC_A[m]), isr[m], CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENC_B[m]), isr[m], CHANGE);
  }
}

int32_t encoderRead(int m) {
  portENTER_CRITICAL(&encMux);
  int32_t c = encCount[m];
  portEXIT_CRITICAL(&encMux);
  return c;
}

void encoderReset(int m) {
  portENTER_CRITICAL(&encMux);
  encCount[m] = 0;
  portEXIT_CRITICAL(&encMux);
}

void encDiagRead(int m, EncDiag& d) {
  portENTER_CRITICAL(&encMux);
  d.count = encCount[m];
  d.rel = encCount[m] - dMark[m];
  d.edgeA = dEdgeA[m]; d.edgeB = dEdgeB[m];
  d.bad = dBad[m]; d.glitch = dGlitch[m];
  portEXIT_CRITICAL(&encMux);
  d.a = digitalRead(ENC_A[m]);
  d.b = digitalRead(ENC_B[m]);
  d.pinA = ENC_A[m];
  d.pinB = ENC_B[m];
}

void encDiagReset(int m) {
  portENTER_CRITICAL(&encMux);
  dEdgeA[m] = dEdgeB[m] = dBad[m] = dGlitch[m] = 0;
  dMark[m] = encCount[m];
  portEXIT_CRITICAL(&encMux);
}

void encCapStart(int m) {
  portENTER_CRITICAL(&encMux);
  capOn[m] = false;
  capN[m] = 0;
  capT0[m] = esp_timer_get_time();
  capS0[m] = encState[m];
  capOn[m] = true;
  portEXIT_CRITICAL(&encMux);
}

int encCapRead(int m, EncEvent* out, uint8_t& s0, uint32_t& elapsedUs) {
  portENTER_CRITICAL(&encMux);
  int n = capN[m];
  s0 = capS0[m];
  elapsedUs = capOn[m] ? (uint32_t)(esp_timer_get_time() - capT0[m]) : 0;
  portEXIT_CRITICAL(&encMux);
  for (int i = 0; i < n; i++) out[i] = capBuf[m][i];   // các mẫu đã ghi không bị ISR sửa nữa
  return n;
}

// ============================ MOTOR ============================
static const uint32_t PWM_MAXDUTY = (1u << MOTOR_PWM_BITS) - 1;
static const uint8_t M_PWM[MOTOR_N] = {MOTOR_PWM_PIN, MOTOR2_PWM_PIN};
static const uint8_t M_IN1[MOTOR_N] = {MOTOR_IN1_PIN, MOTOR2_IN1_PIN};
static const uint8_t M_IN2[MOTOR_N] = {MOTOR_IN2_PIN, MOTOR2_IN2_PIN};
#if ESP_ARDUINO_VERSION_MAJOR < 3
static const uint8_t PWM_CH[MOTOR_N] = {0, 2};
#endif

void motorBegin() {
  for (int m = 0; m < MOTOR_N; m++) {
    pinMode(M_IN1[m], OUTPUT);
    pinMode(M_IN2[m], OUTPUT);
    digitalWrite(M_IN1[m], LOW);
    digitalWrite(M_IN2[m], LOW);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(M_PWM[m], MOTOR_PWM_FREQ, MOTOR_PWM_BITS);
#else
    ledcSetup(PWM_CH[m], MOTOR_PWM_FREQ, MOTOR_PWM_BITS);
    ledcAttachPin(M_PWM[m], PWM_CH[m]);
#endif
    motorWrite(m, 0);
  }
}

void motorWrite(int m, float u) {
  if (u > 1.f) u = 1.f;
  if (u < -1.f) u = -1.f;
  uint32_t duty = (uint32_t)(fabsf(u) * PWM_MAXDUTY + 0.5f);
  if (duty == 0) {                     // thả trôi (coast)
    digitalWrite(M_IN1[m], LOW);
    digitalWrite(M_IN2[m], LOW);
  } else if (u > 0) {
    digitalWrite(M_IN1[m], HIGH);
    digitalWrite(M_IN2[m], LOW);
  } else {
    digitalWrite(M_IN1[m], LOW);
    digitalWrite(M_IN2[m], HIGH);
  }
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(M_PWM[m], duty);
#else
  ledcWrite(PWM_CH[m], duty);
#endif
}

// ============================ LDR ============================
static const int8_t LDR_PINS[LDR_N] = {LDR_PIN_1, LDR_PIN_2, LDR_PIN_3, LDR_PIN_4};

void ldrBegin() {
  analogReadResolution(12);          // 0..4095, suy giảm mặc định 11 dB (đo được ~0..3.1 V)
}

int ldrPin(int i) { return (i >= 0 && i < LDR_N) ? LDR_PINS[i] : -1; }

void ldrRead(float out[LDR_N]) {
  for (int i = 0; i < LDR_N; i++) {
    if (LDR_PINS[i] < 0) { out[i] = -1.f; continue; }
    uint32_t sum = 0;
    for (int k = 0; k < LDR_OVERSAMPLE; k++) sum += analogRead(LDR_PINS[i]);
    out[i] = (float)sum / LDR_OVERSAMPLE;
  }
}
