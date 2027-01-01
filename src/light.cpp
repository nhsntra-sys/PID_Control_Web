#include <Arduino.h>
#include <Wire.h>
#include "light.h"
#include "config.h"

// Module SEN0540 có vi điều khiển riêng đứng giữa ESP32 và chip LTR390, nên KHÔNG dùng được thư viện LTR390 thường.
// Bảng thanh ghi theo thư viện DFRobot_LTR390UV. Thanh ghi 16 bit, byte thấp đi trước.
//   Đọc : 0x02 địa chỉ module · 0x07..0x08 số đo ánh sáng (32 bit)
//   Ghi : 0x0B hệ số khuếch đại · 0x12 độ phân giải + chu kỳ đo · 0x13 chế độ
static const uint8_t R_ADDR = 0x02, R_ALS = 0x07, W_GAIN = 0x0B, W_RATE = 0x12, W_MODE = 0x13;
static const uint32_t RAW_MAX = 262143;   // 18 bit

// Thư viện gốc chạy 100 kHz. Nếu bus INA đặt nhanh hơn thì hạ tốc độ lúc nói chuyện với module rồi trả lại.
struct SlowBus {
  SlowBus() { if (I2C_HZ > 100000) Wire.setClock(100000); }
  ~SlowBus() { if (I2C_HZ > 100000) Wire.setClock(I2C_HZ); }
};

static bool rd(uint8_t reg, uint8_t* b, int n) {
  Wire.beginTransmission(LIGHT_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if ((int)Wire.requestFrom((int)LIGHT_ADDR, n) != n) return false;
  for (int i = 0; i < n; i++) b[i] = Wire.read();
  return true;
}
static bool wr(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(LIGHT_ADDR);
  Wire.write(reg);
  Wire.write(v);
  Wire.write((uint8_t)0);
  return Wire.endTransmission() == 0;
}

bool lightConfig() {
  SlowBus s;
  // khuếch đại x1 để không bão hoà giữa nắng (x3 mặc định chỉ tới ~52.000 lux); 18 bit, đo mỗi 100 ms; chế độ ánh sáng
  return wr(W_GAIN, 0x00) && wr(W_RATE, 0x22) && wr(W_MODE, 0x02);
}

bool lightBegin() {
  uint8_t b[2];
  {
    SlowBus s;
    if (!rd(R_ADDR, b, 2) || b[0] != LIGHT_ADDR) return false;
  }
  return lightConfig();
}

bool lightRead(float& lux, bool& sat) {
  SlowBus s;
  uint8_t b[4];
  if (!rd(R_ALS, b, 4)) return false;
  const uint32_t raw = (uint32_t)b[3] << 24 | (uint32_t)b[2] << 16 | (uint32_t)b[1] << 8 | b[0];
  if (raw > RAW_MAX) return false;        // đọc hỏng (vd toàn 0xFF)
  sat = raw == RAW_MAX;
  lux = 0.6f * raw;                       // lux = 0,6 x số đo / (khuếch đại 1 x thời gian đo 1)
  return true;
}
