#include <Arduino.h>
#include <Wire.h>
#include "ina.h"
#include "config.h"

// Đọc thẳng thanh ghi, không cần thư viện, không cần ghi thanh ghi Calibration (tự tính I = U_shunt / R_shunt):
//            Shunt (0x01, có dấu)   Bus (0x02)
//   INA219 : 10 µV / đơn vị         bit 15..3, 4 mV / đơn vị
//   INA226 : 2,5 µV / đơn vị        1,25 mV / đơn vị
// Nhận chip: INA226 có thanh ghi 0xFE (Manufacturer ID) = 0x5449 ("TI"); INA219 không có.
struct InaDef { uint8_t addr; const char* name; const char* key; float shunt; };
static const InaDef DEF[] = INA_LIST;
static const int N = sizeof(DEF) / sizeof(DEF[0]);
static_assert(N <= INA_MAX, "INA_LIST nhiều hơn INA_MAX");
static int type[INA_MAX] = {0};

static bool readReg(uint8_t a, uint8_t reg, uint16_t& v) {
  Wire.beginTransmission(a);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)a, 2) != 2) return false;
  v = ((uint16_t)Wire.read() << 8) | Wire.read();
  return true;
}
static bool writeReg(uint8_t a, uint8_t reg, uint16_t v) {
  Wire.beginTransmission(a);
  Wire.write(reg);
  Wire.write(v >> 8);
  Wire.write(v & 0xFF);
  return Wire.endTransmission() == 0;
}

int inaBegin() {
  Wire.begin(INA_SDA_PIN, INA_SCL_PIN, 400000);
  Wire.setTimeOut(10);
  int found = 0;
  for (int c = 0; c < N; c++) {
    type[c] = 0;
    Wire.beginTransmission(DEF[c].addr);
    if (Wire.endTransmission() != 0) continue;
    uint16_t id = 0;
    if (readReg(DEF[c].addr, 0xFE, id) && id == 0x5449) {
      type[c] = 226;
      // Đo liên tục shunt + bus, mỗi lần 1,1 ms. Kênh động cơ: không lấy trung bình (bắt đỉnh lúc khởi động);
      // các kênh khác: trung bình 16 mẫu cho số đỡ nhảy.
      writeReg(DEF[c].addr, 0x00, c == 0 ? 0x4127 : 0x4527);
    } else {
      type[c] = 219;   // cấu hình mặc định khi bật nguồn (±320 mV, 32 V) dùng được luôn
    }
    found++;
  }
  return found;
}

int inaCount() { return N; }
bool inaFound(int ch) { return ch >= 0 && ch < N && type[ch] != 0; }
int inaType(int ch) { return (ch >= 0 && ch < N) ? type[ch] : 0; }
uint8_t inaAddr(int ch) { return (ch >= 0 && ch < N) ? DEF[ch].addr : 0; }
const char* inaName(int ch) { return (ch >= 0 && ch < N) ? DEF[ch].name : ""; }
const char* inaKey(int ch) { return (ch >= 0 && ch < N) ? DEF[ch].key : ""; }

static float shuntMV(int ch, uint16_t raw) { return (int16_t)raw * (type[ch] == 226 ? 0.0025f : 0.01f); }

bool inaReadCurrentCh(int ch, float& mA) {
  if (!inaFound(ch)) return false;
  uint16_t sh;
  if (!readReg(DEF[ch].addr, 0x01, sh)) return false;
  mA = shuntMV(ch, sh) / DEF[ch].shunt;
  return true;
}

bool inaReadCh(int ch, float& mA, float& volt) {
  if (!inaFound(ch)) return false;
  uint16_t sh, bus;
  if (!readReg(DEF[ch].addr, 0x01, sh) || !readReg(DEF[ch].addr, 0x02, bus)) return false;
  mA = shuntMV(ch, sh) / DEF[ch].shunt;
  volt = type[ch] == 226 ? bus * 0.00125f : (bus >> 3) * 0.004f;
  return true;
}
