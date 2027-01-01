#include <Arduino.h>
#include <Wire.h>
#include "ina.h"
#include "config.h"

// Đọc thẳng thanh ghi, không cần thư viện, không cần ghi thanh ghi Calibration (tự tính I = U_shunt / R_shunt):
//            Shunt (0x01, có dấu)   Bus (0x02)
//   INA219 : 10 µV / đơn vị         bit 15..3, 4 mV / đơn vị
//   INA226 : 2,5 µV / đơn vị        1,25 mV / đơn vị
// Nhận chip: INA226 có thanh ghi 0xFE (Manufacturer ID) = 0x5449 ("TI"); INA219 không có.
struct DevDef { uint8_t addr; float shunt; };
struct ChDef { uint8_t addr; const char* name; const char* key; };
static const DevDef DEV[] = INA_DEVICES;
static const ChDef CH[] = INA_CHANNELS;
static const int ND = sizeof(DEV) / sizeof(DEV[0]);
static const int NC = sizeof(CH) / sizeof(CH[0]);
static_assert(ND <= INA_DEV_MAX, "INA_DEVICES nhiều hơn INA_DEV_MAX");
static_assert(NC <= INA_MAX && NC <= ND, "INA_CHANNELS nhiều hơn INA_MAX hoặc nhiều hơn số con INA");
static int type[INA_DEV_MAX] = {0};      // 219, 226, 0 = không thấy
static uint8_t fail[INA_DEV_MAX] = {0};  // số lần đọc lỗi liên tiếp
static uint8_t dev[INA_MAX] = {0};       // dev[kênh] = con đang đo kênh đó
static const int LOST_AFTER = 5;         // lỗi 5 lần liền (~1 s) -> coi như mất, chờ inaRescan() tìm lại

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

static inline bool chOk(int ch) { return ch >= 0 && ch < NC; }
static inline bool devOk(int d) { return d >= 0 && d < ND; }

// INA226: đo liên tục shunt + bus, mỗi lần 1,1 ms. Kênh 0 (tải): không lấy trung bình (bắt đỉnh lúc motor khởi động);
// các con khác: trung bình 16 mẫu cho số đỡ nhảy. INA219: cấu hình mặc định khi bật nguồn (±320 mV, 32 V) dùng được luôn.
static void config(int d) {
  if (type[d] == 226) writeReg(DEV[d].addr, 0x00, d == dev[0] ? 0x4127 : 0x4527);
}

// Nhận chip ở địa chỉ của con d. Đọc dở dang thì coi như chưa thấy (không đoán bừa là 219, vì sai loại là sai số đo).
static bool probe(int d) {
  const uint8_t a = DEV[d].addr;
  type[d] = 0;
  Wire.beginTransmission(a);
  if (Wire.endTransmission() != 0) return false;
  uint16_t v = 0;
  if (!readReg(a, 0xFE, v)) return false;
  type[d] = v == 0x5449 ? 226 : 219;
  fail[d] = 0;
  config(d);
  return true;
}

int inaBegin() {
  for (int c = 0; c < NC; c++) dev[c] = inaDefDev(c);
  Wire.begin(INA_SDA_PIN, INA_SCL_PIN, I2C_HZ);
  Wire.setTimeOut(10);
  return inaRescan();
}

int inaRescan() {
  int n = 0;
  for (int d = 0; d < ND; d++)
    if (type[d] == 0 && probe(d)) n++;
  return n;
}

void inaAssign(const uint8_t* devOfCh) {
  for (int c = 0; c < NC; c++) dev[c] = devOfCh[c];
  for (int d = 0; d < ND; d++) config(d);
}

int inaCount() { return NC; }
const char* inaName(int ch) { return chOk(ch) ? CH[ch].name : ""; }
const char* inaKey(int ch) { return chOk(ch) ? CH[ch].key : ""; }
int inaDevOf(int ch) { return chOk(ch) ? dev[ch] : -1; }
int inaDefDev(int ch) {
  const int d = chOk(ch) ? inaDevByAddr(CH[ch].addr) : -1;
  return d >= 0 ? d : 0;
}
int inaDevCount() { return ND; }
int inaDevByAddr(int addr) {
  for (int d = 0; d < ND; d++) if (DEV[d].addr == addr) return d;
  return -1;
}
uint8_t inaDevAddr(int d) { return devOk(d) ? DEV[d].addr : 0; }
int inaDevType(int d) { return devOk(d) ? type[d] : 0; }

// INA226 ±81,92 mV; INA219 mặc định ±320 mV
float inaFullMA(int ch) {
  const int d = inaDevOf(ch);
  return inaDevType(d) ? (type[d] == 226 ? 81.92f : 320.f) / DEV[d].shunt : 0;
}

bool inaReadDev(int d, float& mA, float& volt) {
  if (!inaDevType(d)) return false;
  uint16_t sh, bus;
  if (!readReg(DEV[d].addr, 0x01, sh) || !readReg(DEV[d].addr, 0x02, bus)) {
    if (++fail[d] >= LOST_AFTER) type[d] = 0;
    return false;
  }
  if (fail[d]) { fail[d] = 0; config(d); }   // vừa có lại: chip có thể đã mất nguồn và quên cấu hình
  mA = (int16_t)sh * (type[d] == 226 ? 0.0025f : 0.01f) / DEV[d].shunt;
  volt = type[d] == 226 ? bus * 0.00125f : (bus >> 3) * 0.004f;
  return true;
}
