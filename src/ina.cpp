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

// dev[kênh] = con INA (chỉ số trong INA_LIST) đang đo kênh đó. Mặc định con nào đo đúng dòng ghi cạnh nó trong INA_LIST.
// type[] và DEF[].addr/.shunt đi theo CON INA (phần cứng); DEF[].name/.key đi theo KÊNH.
static uint8_t dev[INA_MAX] = {0, 1, 2, 3};
static_assert(INA_MAX == 4, "đổi INA_MAX thì sửa cả giá trị đầu của dev[]");
static inline bool chOk(int ch) { return ch >= 0 && ch < N; }

// INA226: đo liên tục shunt + bus, mỗi lần 1,1 ms. Kênh động cơ: không lấy trung bình (bắt đỉnh lúc khởi động);
// các kênh khác: trung bình 16 mẫu cho số đỡ nhảy. INA219: cấu hình mặc định khi bật nguồn (±320 mV, 32 V) dùng được luôn.
static void configAll() {
  for (int c = 0; c < N; c++)
    if (type[dev[c]] == 226) writeReg(DEF[dev[c]].addr, 0x00, c == 0 ? 0x4127 : 0x4527);
}

int inaBegin() {
  Wire.begin(INA_SDA_PIN, INA_SCL_PIN, 400000);
  Wire.setTimeOut(10);
  int found = 0;
  for (int d = 0; d < N; d++) {
    type[d] = 0;
    Wire.beginTransmission(DEF[d].addr);
    if (Wire.endTransmission() != 0) continue;
    uint16_t id = 0;
    type[d] = (readReg(DEF[d].addr, 0xFE, id) && id == 0x5449) ? 226 : 219;
    found++;
  }
  configAll();
  return found;
}

void inaAssign(const uint8_t* devOfCh) {
  for (int c = 0; c < N; c++) dev[c] = devOfCh[c];
  configAll();
}

int inaCount() { return N; }
uint8_t inaDevAddr(int d) { return chOk(d) ? DEF[d].addr : 0; }
int inaDevOf(int ch) { return chOk(ch) ? dev[ch] : -1; }
bool inaFound(int ch) { return chOk(ch) && type[dev[ch]] != 0; }
int inaType(int ch) { return chOk(ch) ? type[dev[ch]] : 0; }
uint8_t inaAddr(int ch) { return chOk(ch) ? DEF[dev[ch]].addr : 0; }
const char* inaName(int ch) { return chOk(ch) ? DEF[ch].name : ""; }
const char* inaKey(int ch) { return chOk(ch) ? DEF[ch].key : ""; }

static float shuntMV(int d, uint16_t raw) { return (int16_t)raw * (type[d] == 226 ? 0.0025f : 0.01f); }

bool inaReadCurrentCh(int ch, float& mA) {
  if (!inaFound(ch)) return false;
  const int d = dev[ch];
  uint16_t sh;
  if (!readReg(DEF[d].addr, 0x01, sh)) return false;
  mA = shuntMV(d, sh) / DEF[d].shunt;
  return true;
}

bool inaReadCh(int ch, float& mA, float& volt) {
  if (!inaFound(ch)) return false;
  const int d = dev[ch];
  uint16_t sh, bus;
  if (!readReg(DEF[d].addr, 0x01, sh) || !readReg(DEF[d].addr, 0x02, bus)) return false;
  mA = shuntMV(d, sh) / DEF[d].shunt;
  volt = type[d] == 226 ? bus * 0.00125f : (bus >> 3) * 0.004f;
  return true;
}
