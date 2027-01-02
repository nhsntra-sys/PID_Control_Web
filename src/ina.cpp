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
static volatile float shuntSet[INA_DEV_MAX] = {0};   // điện trở đo chỉnh trên web, 0 = dùng số trong config.h
static int type[INA_DEV_MAX] = {0};      // 219, 226, 0 = không thấy
static uint8_t fail[INA_DEV_MAX] = {0};  // số lần đọc lỗi liên tiếp
static uint8_t dev[INA_MAX] = {0};       // dev[kênh] = con đang đo kênh đó
static const int LOST_AFTER = 5;         // lỗi 5 lần liền (~1 s) -> coi như mất, chờ inaRescan() tìm lại

static int pSda = INA_SDA_PIN, pScl = INA_SCL_PIN, lowPins = 0;
static volatile uint16_t invMask = 0;    // đảo dấu dòng: module đấu ngược IN+ / IN-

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
// các con khác: trung bình 16 mẫu cho số đỡ nhảy. INA219 (±320 mV, 32 V): kênh 0 mỗi lần 0,53 ms; các con khác trung bình 128 mẫu (68 ms).
static void config(int d) {
  const bool fast = d == dev[0];
  if (type[d] == 226) writeReg(DEV[d].addr, 0x00, fast ? 0x4127 : 0x4527);
  else if (type[d] == 219) writeReg(DEV[d].addr, 0x00, fast ? 0x399F : 0x3FFF);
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

// ---- Tự dò chân SDA/SCL ----
static bool ack(uint8_t a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }
static bool busAlive() {
  if (ack(0x08)) return false;                       // địa chỉ không ai dùng mà cũng trả lời -> đường dây nhiễu, không tin
  for (int d = 0; d < ND; d++) if (ack(DEV[d].addr) && ack(DEV[d].addr)) return true;
  return ack(LIGHT_ADDR) && ack(LIGHT_ADDR);
}
// Cả 2 dây I2C lúc nghỉ phải ở mức cao. SDA bị giữ thấp thì gửi 9 xung SCL cho chip đang kẹt nhả ra.
static bool linesIdle(int sda, int scl) {
  pinMode(sda, INPUT_PULLUP);
  pinMode(scl, INPUT_PULLUP);
  delayMicroseconds(100);
  if (!digitalRead(scl)) return false;
  if (digitalRead(sda)) return true;
  digitalWrite(scl, HIGH);
  pinMode(scl, OUTPUT_OPEN_DRAIN);
  for (int i = 0; i < 9; i++) {
    digitalWrite(scl, LOW); delayMicroseconds(5);
    digitalWrite(scl, HIGH); delayMicroseconds(5);
  }
  pinMode(scl, INPUT_PULLUP);
  delayMicroseconds(20);
  return digitalRead(sda);
}
static void openBus(int sda, int scl) {
  Wire.begin(sda, scl, I2C_HZ);
  Wire.setTimeOut(10);
  pSda = sda;
  pScl = scl;
}
static bool tryPins(int sda, int scl) {
  if (!linesIdle(sda, scl)) return false;
  openBus(sda, scl);
  if (busAlive()) return true;
  Wire.end();
  pinMode(sda, INPUT_PULLUP);
  pinMode(scl, INPUT_PULLUP);
  return false;
}

bool inaFindBus(bool (*pinFree)(int)) {
  static const int8_t P[] = I2C_PIN_CANDIDATES;
  const int n = sizeof(P);
  Wire.end();
  pinMode(INA_SDA_PIN, INPUT_PULLUP);
  pinMode(INA_SCL_PIN, INPUT_PULLUP);
  delayMicroseconds(100);
  lowPins = (digitalRead(INA_SDA_PIN) ? 0 : 1) | (digitalRead(INA_SCL_PIN) ? 0 : 2);
  if (tryPins(INA_SDA_PIN, INA_SCL_PIN) || tryPins(INA_SCL_PIN, INA_SDA_PIN)) return true;
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++) {
      const int a = P[i], b = P[j];
      if (a == b || (a == INA_SDA_PIN && b == INA_SCL_PIN) || (a == INA_SCL_PIN && b == INA_SDA_PIN)) continue;
      if (pinFree(a) && pinFree(b) && tryPins(a, b)) return true;
    }
  openBus(INA_SDA_PIN, INA_SCL_PIN);
  return false;
}
int inaSda() { return pSda; }
int inaScl() { return pScl; }
int inaLowPins() { return lowPins; }
uint16_t inaInvMask() { return invMask; }
void inaSetInvMask(uint16_t m) { invMask = m; }
float inaDefShunt(int d) { return devOk(d) ? DEV[d].shunt : 0; }
float inaShunt(int d) { return devOk(d) && shuntSet[d] > 0 ? (float)shuntSet[d] : inaDefShunt(d); }
bool inaSetShunt(int d, float ohm) {
  if (!devOk(d) || !(ohm >= INA_SHUNT_MIN && ohm <= INA_SHUNT_MAX)) return false;
  shuntSet[d] = ohm;
  return true;
}
bool inaDevInv(int d) { return inaDevAddr(d) && (invMask >> (inaDevAddr(d) & 15) & 1); }

int inaBegin(bool (*pinFree)(int)) {
  for (int c = 0; c < NC; c++) dev[c] = inaDefDev(c);
  inaFindBus(pinFree);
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
  return inaDevType(d) ? (type[d] == 226 ? 81.92f : 320.f) / inaShunt(d) : 0;
}

bool inaReadDev(int d, float& mA, float& volt) {
  if (!inaDevType(d)) return false;
  uint16_t sh, bus;
  if (!readReg(DEV[d].addr, 0x01, sh) || !readReg(DEV[d].addr, 0x02, bus)) {
    if (++fail[d] >= LOST_AFTER) type[d] = 0;
    return false;
  }
  if (fail[d]) { fail[d] = 0; config(d); }   // vừa có lại: chip có thể đã mất nguồn và quên cấu hình
  mA = (int16_t)sh * (type[d] == 226 ? 0.0025f : 0.01f) / inaShunt(d);
  if (inaDevInv(d)) mA = -mA;
  volt = type[d] == 226 ? bus * 0.00125f : (bus >> 3) * 0.004f;
  return true;
}
