#pragma once
#include <Arduino.h>

#define MOTOR_N 2   // số động cơ: 0 = động cơ 1 (kênh A L298N), 1 = động cơ 2 (kênh B)

// ---- Encoder x4 (đếm cả 4 cạnh của A và B bằng ngắt) ----
void encoderBegin();              // cả 2 encoder
int32_t encoderRead(int m);       // m = 0/1
void encoderReset(int m);

// ---- Chẩn đoán encoder (trang /enc) ----
struct EncDiag {
  int32_t count;
  int32_t rel;             // số xung tính từ lần bấm "Đặt về 0" trên trang /enc (không ảnh hưởng PID)
  uint32_t edgeA, edgeB;   // số cạnh lên+xuống của riêng kênh A / kênh B (bình thường ≈ bằng nhau)
  uint32_t bad;            // A và B đổi cùng lúc -> đã mất 1 xung (tín hiệu quá nhanh / nhiễu)
  uint32_t glitch;         // có ngắt nhưng mức không đổi -> xung nhiễu rất ngắn
  uint8_t a, b;            // mức hiện tại của chân A, B (0/1)
  uint8_t pinA, pinB;
};
struct EncEvent { uint32_t us; uint8_t s; };   // thời điểm (µs từ lúc bắt đầu chụp), trạng thái (A<<1)|B
#define ENC_CAP_N 400                           // số lần đổi trạng thái chụp mỗi lần
void encDiagRead(int m, EncDiag& d);
void encDiagReset(int m);                       // xoá bộ đếm cạnh / lỗi + đặt mốc 0 cho số xung trang /enc (PID không bị ảnh hưởng)
void encCapStart(int m);                        // bắt đầu chụp dạng sóng
int encCapRead(int m, EncEvent* out, uint8_t& s0, uint32_t& elapsedUs);   // trả về số sự kiện đã chụp

// ---- Motor qua L298N ----
void motorBegin();                // cả 2 motor
void motorWrite(int m, float u);  // u: -1..1 (dấu = chiều, độ lớn = PWM)

// ---- LDR (ADC1, 12 bit: 0..4095) ----
#define LDR_N 4
void ldrBegin();
int ldrPin(int i);                 // chân GPIO của kênh i (-1 = chưa gắn)
void ldrRead(float out[LDR_N]);    // đọc 4 kênh (trung bình LDR_OVERSAMPLE mẫu). Kênh chưa gắn -> -1
