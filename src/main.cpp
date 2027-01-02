// ============================================================================
//  PID_Control_Web — điều khiển góc motor DC + encoder, có trang web theo dõi/điều khiển
//  Board: ESP32 DOIT DevKit V1 + L298N.  Xem README.md để biết cách nối dây & sử dụng.
//  2 động cơ (kênh A + B của L298N), mỗi động cơ có PID / auto-tune / chạy tay / bám sáng riêng.
//  Trên web và API: tham số m=0 -> động cơ 1, m=1 -> động cơ 2 (không có m = động cơ 1).
// ============================================================================
#include <Arduino.h>
#include <WebServer.h>
#include <Preferences.h>
#include "config.h"
#include "hw.h"
#include "controller.h"
#include "tracker.h"
#include "dht.h"         // DHT22 nhiệt độ / độ ẩm không khí (GPIO2)
#include "ina.h"         // INA219/INA226 đo dòng: tải, tấm pin, ắc quy; xem INA_CHANNELS trong config.h
#include "light.h"       // cảm biến ánh sáng DFRobot SEN0540 (lux -> bức xạ, PR ước tính)
#include "wifi_mgr.h"      // WiFi: phát riêng + vào mạng nhà (trang /wifi)
#include "cloud.h"         // giám sát + điều khiển từ xa qua Internet (trang /cloud)
#include "remote_gate.h"   // lọc lệnh từ xa
#include "ota.h"           // nạp code qua WiFi (NAP_CODE.bat trên máy tính)
#include "webpage.h"       // giao diện trang PID
#include "webpage_ldr.h"   // giao diện trang LDR / bám sáng
#include "webpage_enc.h"   // giao diện trang xem tín hiệu encoder
#include "webpage_pump.h"  // giao diện trang tưới cây (bơm + độ ẩm)
#include "webpage_app.h"   // giao diện chính "/" màu Solplanet (tổng quan, biểu đồ, nhật ký, nâng cao)

static Controller ctrl[MOTOR_N];
static Tracker trk[MOTOR_N];                 // bám sáng LDR: trk[0] lái động cơ 1, trk[1] lái động cơ 2 (dùng chung khoá ctrlMutex)
static SemaphoreHandle_t ctrlMutex;
static WebServer server(80);
static Preferences prefs;
static volatile float inaMA = 0, inaV = 0;   // dòng (mA), áp (V) của INA tải (kênh 0)
static volatile float inaDMA[INA_DEV_MAX] = {0}, inaDV[INA_DEV_MAX] = {0};   // số đo của từng CON INA (xem ina.h)
static volatile bool inaDOk[INA_DEV_MAX] = {false};
static volatile float inaAvg[INA_DEV_MAX] = {0};   // dòng trung bình ~1 s (mA), để chỉnh theo VOM
static volatile float dhtT = 0, dhtH = 0;     // DHT22: °C, %
static volatile bool dhtOk = false;
static volatile uint32_t dhtErr = 0;          // số lần đọc lỗi liên tiếp
static volatile bool inaOk = false;
// Cảm biến ánh sáng + PR (tính trong inaTask mỗi giây)
static volatile bool luxOk = false, luxSat = false;      // có cảm biến; chạm trần đo
static volatile bool pvSat = false;                      // INA tấm pin từng chạm trần đo -> PR bị tính thiếu
static volatile float luxV = 0, luxG = 0;                // lux; bức xạ ước tính W/m²
static volatile float luxK = LUX_PER_WM2, pvWp = PV_WP;  // hệ số lux -> W/m²; Wp tấm pin (đổi trên web, lưu flash)
static volatile float prNow = -1, prAvg = -1;            // PR tức thời / tích luỹ (0..1), -1 = chưa tính được
static volatile float pvWh = 0, sunWh = 0;               // điện năng tấm pin (Wh), bức xạ (Wh/m²) cộng dồn
static volatile uint32_t prSec = 0;                      // đã cộng dồn bao nhiêu giây
static volatile bool prReset = false;
static int pvCh = -1;                                    // kênh INA có khoá "pin"
static uint8_t inaNew[INA_MAX];               // cách gán INA mới do web gửi (inaNew[kênh] = con INA), inaTask nhận khi inaPend = true
static volatile bool inaPend = false;
static const char* const INA_KEY = "inamap3"; // flash: địa chỉ I2C của con INA đo từng kênh (tải, pin, ắc quy)
static const char* const SH_KEY = "inash";    // flash: điện trở đo của từng con INA (khoá = inash + địa chỉ I2C)
static const char* const DIR_KEY = "inadir";   // flash: chiều dòng; 16 bit thấp = đảo dấu, 16 bit cao = chọn tay (bit = 4 bit cuối địa chỉ). Bản cũ "inainv" bỏ, vì dây đã đấu lại
static volatile uint16_t dirMan = 0;           // các con chọn chiều bằng tay, không tự nhận
static volatile bool dirSave = false;          // inaTask vừa tự đảo -> loop() ghi flash
static const char* const INA_KEY_OLD = "inamap";  // bản 4 con trước 01/01/2027: động cơ, pin, ắc quy, bơm
static float inaPeak = 0;                    // dòng lớn nhất trong 1 chu kỳ ghi biểu đồ (10 ms) -> bắt được đỉnh lúc khởi động
static float inaVMin = 0;                    // áp thấp nhất trong 1 chu kỳ ghi biểu đồ -> thấy được sụt áp lúc khởi động
static portMUX_TYPE inaMux = portMUX_INITIALIZER_UNLOCKED;

// Chạy tay: tự đặt PWM + chiều để đo dòng. Web phải gửi lại lệnh mỗi < 1.5 s, mất kết nối -> tự dừng
static volatile bool manOn[MOTOR_N] = {false, false};
static volatile float manU[MOTOR_N] = {0, 0};            // -1..1, dấu = chiều
static volatile uint32_t manLast[MOTOR_N] = {0, 0};
static volatile uint32_t manSess[MOTOR_N] = {0, 0};      // mã phiên chạy tay: lệnh giữ (keepalive) cũ/đến trễ không bật lại motor
static const uint32_t MAN_TIMEOUT_MS = 2500; // không nhận lệnh giữ trong khoảng này -> tự dừng
static volatile bool otaBusy = false;        // đang nạp code qua WiFi -> ép PWM 2 động cơ = 0
static volatile float outU[MOTOR_N] = {0, 0};   // PWM thực sự xuất ra motor (-1..1, + = IN1/IN3 cao) — cho trang /enc
static volatile bool posKnown[MOTOR_N] = {false, false};   // từ lúc bật nguồn đã "Đặt vị trí = 0" tại chỗ -> góc trên web là góc thật
static bool angleKnown(int m) { return posKnown[m] || ctrl[m].homed(); }   // hoặc đã về gốc bằng công tắc. Gọi trong LOCK()
static int runMask();   // bit m = động cơ m đang quay (định nghĩa ở phần /cmd)
static int rstReason = 0;                    // lý do khởi động lại lần gần nhất (để báo sụt áp/brownout lên web)

// Công tắc hành trình: cấu hình từng động cơ (lưu flash)
struct LimCfg { int8_t pin; uint8_t en; uint8_t inv; };   // inv = 1: chạm thì chân xuống LOW (đấu NO)
struct HomeCfg { float span; uint8_t valid; uint8_t autoHome; };   // khoảng giữa 2 công tắc (MIN = 0°) + tự về gốc khi bật nguồn
static HomeCfg homeCfg[MOTOR_N] = {{0, 0, 0}, {0, 0, 0}};
static const char* const H_KEY[MOTOR_N] = {"home0", "home1"};
static LimCfg limCfg[MOTOR_N] = {{LIM_PIN_M1_DEFAULT, 0, 0}, {LIM_PIN_M2_DEFAULT, 0, 0}};
static volatile uint8_t limRawLv[MOTOR_N] = {0, 0};      // mức chân đọc được (để hiện lên web)
static const int8_t LIM_CHOICES[] = LIM_PIN_CHOICES;
static const char* const L_KEY[MOTOR_N] = {"lim0", "lim1"};
static bool limPinOk(int p) { if (p < 0) return true; for (int8_t c : LIM_CHOICES) if (c == p) return true; return false; }
static void limApplyPin(int m) {
  int p = limCfg[m].pin;
  if (p >= 0 && p != inaSda() && p != inaScl()) pinMode(p, p >= 34 ? INPUT : INPUT_PULLUP);
}
// Chân này có được phép thử khi tự dò SDA/SCL không (công tắc hành trình đang bật thì không)
static bool i2cPinFree(int p) {
  for (int m = 0; m < MOTOR_N; m++) if (limCfg[m].en && limCfg[m].pin == p) return false;
  return true;
}
static void i2cScanPins() {
  const bool ok = inaFindBus(i2cPinFree);
  for (int m = 0; m < MOTOR_N; m++) limApplyPin(m);   // trả lại chế độ chân công tắc hành trình
  if (ok) Serial.printf("I2C: tự dò thấy cảm biến ở SDA = GPIO%d, SCL = GPIO%d\n", inaSda(), inaScl());
}

#define LOCK()   xSemaphoreTake(ctrlMutex, portMAX_DELAY)
#define UNLOCK() xSemaphoreGive(ctrlMutex)

// ------------------------- Bộ đệm dữ liệu cho web -------------------------
struct Sample { uint32_t t; float tgt[MOTOR_N], ref[MOTOR_N], pos[MOTOR_N], u[MOTOR_N], i, v; };
static const uint32_t RING = 1024;           // ~10 s ở 100 mẫu/s
static Sample* ring = nullptr;                // cấp phát trên heap trong setup() (RAM tĩnh của ESP32 có hạn)
static volatile uint32_t ringSeq = 0;        // tổng số mẫu đã ghi
static portMUX_TYPE ringMux = portMUX_INITIALIZER_UNLOCKED;

static void ringPush(const Sample& s) {
  portENTER_CRITICAL(&ringMux);
  if (!ring) return;
  ring[ringSeq % RING] = s;
  ringSeq++;
  portEXIT_CRITICAL(&ringMux);
}

// ------------------------- Lưu / đọc thông số -------------------------
// Động cơ 1 giữ tên khoá cũ ("ver"/"p") nên thông số đã tune trước đây vẫn dùng được. Động cơ 2: "ver2"/"p2".
static const uint32_t PARAM_VER = 3;
static const char* const P_VER_KEY[MOTOR_N] = {"ver", "ver2"};
static const char* const P_KEY[MOTOR_N] = {"p", "p2"};
static void saveParams(int m, const CtrlParams& p) {
  prefs.putUInt(P_VER_KEY[m], PARAM_VER);
  prefs.putBytes(P_KEY[m], &p, sizeof(p));
  Serial.printf("[Lưu] Đã lưu thông số động cơ %d vào flash\n", m + 1);
}
static CtrlParams loadParams(int m) {
  CtrlParams p;
  if (prefs.getUInt(P_VER_KEY[m], 0) == PARAM_VER && prefs.getBytesLength(P_KEY[m]) == sizeof(p)) {
    prefs.getBytes(P_KEY[m], &p, sizeof(p));
    Serial.printf("[Lưu] Động cơ %d: đã đọc thông số từ flash\n", m + 1);
  } else {
    Serial.printf("[Lưu] Động cơ %d: chưa có thông số đã lưu -> dùng mặc định (nên chạy Auto-tune)\n", m + 1);
  }
  return p;
}

// Bám sáng mặc định: động cơ 1 so LDR1 với LDR3, động cơ 2 so LDR2 với LDR4
static TrackParams trackDefaults(int m) {
  TrackParams p;
  p.chA = m == 0 ? 0 : 1;
  p.chB = m == 0 ? 2 : 3;
  return p;
}
static const uint32_t TRACK_VER = 2;     // v2: 2 trục (v1 = 1 trục, cặp LDR1/LDR2)
static const char* const T_KEY[MOTOR_N] = {"tp", "tp2"};
static bool saveTrack(int m, const TrackParams& p) {
  prefs.putUInt("tver", TRACK_VER);
  bool ok = prefs.putBytes(T_KEY[m], &p, sizeof(p)) == sizeof(p);
  Serial.printf("[Lưu] %s cài đặt bám sáng trục %d vào flash\n", ok ? "Đã lưu" : "LỖI khi lưu", m + 1);
  return ok;
}
static TrackParams loadTrack(int m) {
  TrackParams p = trackDefaults(m);
  uint32_t ver = prefs.getUInt("tver", 0);
  if ((ver == TRACK_VER || (ver == 1 && m == 0)) && prefs.getBytesLength(T_KEY[m]) == sizeof(p)) {
    prefs.getBytes(T_KEY[m], &p, sizeof(p));
    if (ver == 1) { p.chA = 0; p.chB = 2; }   // cài đặt cũ 1 trục: giữ ngưỡng/tốc độ/hướng, đổi cặp sang LDR1/LDR3
  }
  return p;
}

// ------------------------- Đọc LDR + bám sáng (LDR_HZ) -------------------------
static void ldrTask(void*) {
  TickType_t last = xTaskGetTickCount();
  const TickType_t period = pdMS_TO_TICKS(1000 / LDR_HZ) ? pdMS_TO_TICKS(1000 / LDR_HZ) : 1;
  int64_t prevUs = esp_timer_get_time();
  for (;;) {
    vTaskDelayUntil(&last, period);
    float raw[LDR_N];
    ldrRead(raw);                              // đọc ADC ngoài khoá (mất ~0.5 ms)
    int64_t nowUs = esp_timer_get_time();
    float dt = (float)(nowUs - prevUs) * 1e-6f;
    prevUs = nowUs;
    if (dt <= 0.f || dt > 0.5f) dt = 1.f / LDR_HZ;
    LOCK();
    for (int m = 0; m < MOTOR_N; m++) trk[m].update(raw, dt, ctrl[m]);
    UNLOCK();
  }
}

// ------------------------- Cảm biến ánh sáng + PR ước tính, mỗi 1 s -------------------------
// Bức xạ G = lux / K.  PR tức thời = (P / Wp) / (G / 1000).  PR tích luỹ = (Wh / Wp) / (Wh/m² / 1000).
// P = công suất tấm pin trung bình trong 1 s vừa rồi, < 0 = không đo được.
static void lightTick(float P, float dt) {
  static bool found = false;
  static uint32_t nextTry = 0, lastCfg = 0;
  static int bad = 0;
  static double eWh = 0, hWh = 0, sec = 0;
  if (prReset) { eWh = hWh = sec = 0; pvSat = false; prReset = false; }
  const uint32_t now = millis();
  bool fresh = false;
  if (!found) {
    if ((int32_t)(now - nextTry) >= 0) {
      nextTry = now + 3000;
      found = lightBegin();                 // lần đọc đầu để sang giây sau cho cảm biến kịp đo
      bad = 0;
      lastCfg = now;
      if (found) Serial.println("SEN0540: đã thấy cảm biến ánh sáng (0x1C)");
    }
  } else {
    float lx; bool sat;
    if (lightRead(lx, sat)) {
      bad = 0;
      luxV = lx; luxG = lx / luxK; luxSat = sat; luxOk = true;
      fresh = true;
      if (now - lastCfg > 60000) { lastCfg = now; lightConfig(); }
    } else if (++bad >= 3) { found = false; luxOk = false; }   // mất 3 lần liền -> dò lại từ đầu
  }
  prNow = -1;
  const float G = luxG;
  if (fresh && P >= 0 && G >= PR_G_MIN) {
    prNow = (P / pvWp) / (G / 1000.f);
    eWh += P * dt / 3600.;
    hWh += G * dt / 3600.;
    sec += dt;
    if (fabsf(inaDMA[inaDevOf(pvCh)]) >= 0.98f * inaFullMA(pvCh)) pvSat = true;
  }
  pvWh = eWh; sunWh = hWh; prSec = (uint32_t)sec;
  prAvg = hWh > 0 ? (float)((eWh / pvWp) / (hWh / 1000.)) : -1.f;
}

// ------------------------- Đọc INA (core 0): con đo tải đọc liên tục (~500 lần/giây ở I2C 100 kHz), các con khác 5 lần/giây -------------------------
static void inaAvgAdd(int d, float mA) {
  static uint32_t last[INA_DEV_MAX] = {0};
  const uint32_t now = micros();
  const float k = last[d] ? (now - last[d]) * 1e-6f : 1;   // hằng số thời gian 1 s, lần đầu lấy luôn số đo
  last[d] = now;
  inaAvg[d] = k >= 1 ? mA : inaAvg[d] + (mA - inaAvg[d]) * k;
}
static inline uint16_t dirBit(int d) { return 1u << (inaDevAddr(d) & 15); }
static bool dirStore() { return prefs.putUInt(DIR_KEY, (uint32_t)dirMan << 16 | inaInvMask()) == sizeof(uint32_t); }
// Tự nhận chiều dòng, gọi mỗi giây trong inaTask.
static void inaDirTick() {
  static uint8_t cnt[INA_MAX] = {0}, flips[INA_DEV_MAX] = {0};
  static int8_t lastDev[INA_MAX] = {-1, -1, -1, -1};
  float w[3] = {0, 0, 0};                     // công suất trung bình (W, có dấu): tải, tấm pin, ắc quy
  int dv[3] = {-1, -1, -1};
  int chOf[3] = {-1, -1, -1};
  for (int c = 0; c < inaCount(); c++) {
    const int i = !strcmp(inaKey(c), "tai") ? 0 : !strcmp(inaKey(c), "pin") ? 1 : !strcmp(inaKey(c), "acquy") ? 2 : -1;
    const int d = inaDevOf(c);
    if (i < 0) continue;
    chOf[i] = c;
    if (!inaDOk[d] || inaIsAuto(c)) continue; // con tự dò chưa chắc đúng dây -> không suy chiều từ nó
    dv[i] = d;
    w[i] = inaAvg[d] * inaDV[d] / 1000.f;
  }
  for (int i = 0; i < 3; i++) {
    const int c = chOf[i], d = dv[i];
    if (c < 0) continue;
    if (d != lastDev[c]) { lastDev[c] = d; cnt[c] = 0; }
    if (d < 0 || (dirMan & dirBit(d))) { cnt[c] = 0; continue; }
    bool wrong = false;
    if (i < 2) wrong = inaAvg[d] < -100.f;    // tấm pin, tải: chỉ có 1 chiều
    else if (dv[0] >= 0 && dv[1] >= 0) {
      const float load = fabsf(w[0]), pv = fabsf(w[1]), e = pv - load, b = w[2];
      // chỉ xét khi một bên áp đảo và công suất ắc quy khớp với phần chênh lệch, không chắc thì để yên
      const bool sure = max(load, pv) > 5.f && max(load, pv) > 4.f * min(load, pv) && fabsf(b) > 0.4f * fabsf(e) && fabsf(b) < 1.8f * fabsf(e);
      if (!sure) continue;                    // giữ nguyên số đếm, chờ lúc rõ ràng
      wrong = (e > 0) != (b > 0);
    }
    cnt[c] = wrong ? cnt[c] + 1 : 0;
    if (cnt[c] < (i < 2 ? 3 : 10)) continue;
    cnt[c] = 0;
    if (flips[d] >= 3) continue;              // đảo tới lui nhiều lần là gán nhầm con, không phải sai chiều
    flips[d]++;
    inaSetInvMask(inaInvMask() ^ dirBit(d));
    inaAvg[d] = -inaAvg[d];
    dirSave = true;
    Serial.printf("INA %s (0x%02X): dòng ngược chiều, đã tự đảo dấu\n", inaName(c), inaDevAddr(d));
  }
}
static void inaTask(void*) {
  uint32_t lastSlow = 0, lastScan = millis(), lastLight = millis();
  float pvSum = 0;          // cộng công suất tấm pin để lấy trung bình 1 s
  int pvN = 0;
  for (;;) {
    float mA, v;
    if (inaPend) {            // web vừa đổi con INA nào đo dòng nào: đổi ở đây vì chỉ task này được dùng bus I2C
      uint8_t map[INA_MAX];
      portENTER_CRITICAL(&inaMux);
      memcpy(map, inaNew, sizeof(map));
      inaPeak = 0;            // bỏ số đo của con INA cũ
      inaVMin = 0;
      portEXIT_CRITICAL(&inaMux);
      inaAssign(map);
      inaOk = false;
      inaMA = 0;
      inaV = 0;
      for (int d = 0; d < INA_DEV_MAX; d++) inaDOk[d] = false;
      vTaskDelay(pdMS_TO_TICKS(25));   // INA226 lấy trung bình 16 mẫu ~18 ms/kênh đo: chờ có số mới
      lastSlow = millis() - 200;
      inaPend = false;
    }
    const int d0 = inaDevOf(0), dPv = inaDevOf(pvCh);
    if (inaDevType(d0)) {
      vTaskDelay(1);
      if (inaReadDev(d0, mA, v)) {
        inaOk = true;
        inaMA = mA;
        inaV = v;
        inaDMA[d0] = mA;
        inaAvgAdd(d0, mA);
        inaDV[d0] = v;
        inaDOk[d0] = true;
        portENTER_CRITICAL(&inaMux);
        if (fabsf(mA) > fabsf(inaPeak)) inaPeak = mA;
        if (inaVMin == 0 || v < inaVMin) inaVMin = v;
        portEXIT_CRITICAL(&inaMux);
      } else {
        inaOk = false;
        inaDOk[d0] = false;
        inaMA = 0;            // không giữ số cũ trên biểu đồ
        inaV = 0;
        vTaskDelay(pdMS_TO_TICKS(200));
      }
    } else {
      vTaskDelay(pdMS_TO_TICKS(20));   // không có INA tải -> chỉ đọc các con chậm
    }
    if (millis() - lastSlow >= 200) {
      lastSlow = millis();
      for (int d = 0; d < inaDevCount(); d++) {   // đọc cả con chưa dùng để web hiện số, dễ biết nó nằm ở dây nào
        if (d == d0 || !inaDevType(d)) continue;
        if (inaReadDev(d, mA, v)) {
          inaDMA[d] = mA; inaDV[d] = v; inaDOk[d] = true;
          inaAvgAdd(d, mA);
          if (d == dPv) { pvSum += max(0.f, mA * v / 1000.f); pvN++; }
        } else inaDOk[d] = false;
      }
    }
    if (millis() - lastScan >= INA_RESCAN_MS) {   // con bị mất (lỏng dây, mất nguồn) hoặc mới cắm -> tự nhận lại
      lastScan = millis();
      static int dead = 0;
      bool any = luxOk;
      for (int d = 0; d < inaDevCount(); d++) any |= inaDevType(d) != 0;
      dead = any ? 0 : dead + 1;
      if (dead >= 5) { dead = 0; i2cScanPins(); }   // ~10 s không thấy cảm biến nào -> dò lại cả chân SDA/SCL
      const bool found = inaRescan() > 0;
      if (inaAutoMap()) {                // tự lấy con khác cho dòng đang thiếu, hoặc trả về con đã gán
        portENTER_CRITICAL(&inaMux);
        inaPeak = 0;
        inaVMin = 0;
        portEXIT_CRITICAL(&inaMux);
        inaOk = false;
        inaMA = 0;
        inaV = 0;
        for (int c = 0; c < inaCount(); c++)
          if (inaIsAuto(c)) Serial.printf("INA %s: không thấy con đã gán, tự dùng con 0x%02X\n", inaName(c), inaDevAddr(inaDevOf(c)));
      }
      if (found) { vTaskDelay(pdMS_TO_TICKS(40)); lastSlow = millis() - 200; }   // chờ có số đo đầu tiên
    }
    const uint32_t el = millis() - lastLight;
    if (el >= 1000) {
      lastLight += el;
      inaDirTick();
      lightTick(pvN ? pvSum / pvN : -1.f, el * 0.001f);
      pvSum = 0;
      pvN = 0;
    }
  }
}

// ------------------------- Đọc DHT22 mỗi 2,5 s (core 0, xem dht.cpp) -------------------------
static void dhtTask(void*) {
  vTaskDelay(pdMS_TO_TICKS(1500));   // DHT22 cần ~1 s sau khi cấp nguồn
  for (;;) {
    float t, h;
    if (dhtRead(t, h)) { dhtT = t; dhtH = h; dhtOk = true; dhtErr = 0; }
    else if (++dhtErr >= 3) dhtOk = false;   // lỗi 3 lần liền mới báo mất cảm biến
    vTaskDelay(pdMS_TO_TICKS(DHT_PERIOD_MS));
  }
}

// ------------------------- Vòng điều khiển 1 kHz -------------------------
static void controlTask(void*) {
  TickType_t last = xTaskGetTickCount();
  const TickType_t period = pdMS_TO_TICKS(1000 / CONTROL_HZ) ? pdMS_TO_TICKS(1000 / CONTROL_HZ) : 1;
  int64_t prevUs = esp_timer_get_time();
  uint32_t logDiv = 0;
  for (;;) {
    vTaskDelayUntil(&last, period);
    int64_t nowUs = esp_timer_get_time();
    float dt = (float)(nowUs - prevUs) * 1e-6f;
    prevUs = nowUs;
    if (dt <= 0.f || dt > 0.02f) dt = 1.f / CONTROL_HZ;

    uint32_t nowMs = (uint32_t)(nowUs / 1000);
    float u[MOTOR_N];
    CtrlStatus st[MOTOR_N];
    for (int m = 0; m < MOTOR_N; m++) {
      int32_t c = encoderRead(m);
      int lp = limCfg[m].pin;
      uint8_t lv = lp >= 0 ? (uint8_t)digitalRead(lp) : 0;
      limRawLv[m] = lv;
      bool lhit = lp >= 0 && ((lv == HIGH) != (limCfg[m].inv != 0));
      float lastLogical = ctrl[m].params().invert ? -outU[m] : outU[m];
      LOCK();
      ctrl[m].limitInput(lhit, lastLogical);
      u[m] = ctrl[m].update(c, dt, nowMs);
      if (ctrl[m].takeLimitEvent()) manOn[m] = false;   // chạm công tắc -> thoát chạy tay (PID tự lùi 10°)
      bool inv = ctrl[m].params().invert;
      st[m] = ctrl[m].status();
      UNLOCK();
      if (manOn[m] && (int32_t)(nowMs - manLast[m]) > (int32_t)MAN_TIMEOUT_MS) manOn[m] = false;   // web mất kết nối -> dừng
      if (manOn[m]) {                                 // chạy tay: PWM thô, + = IN1/IN3 cao
        float lg = ctrl[m].limitGate(inv ? -manU[m] : manU[m]);   // chặn chiều đang chạm công tắc
        u[m] = lg; outU[m] = inv ? -lg : lg;
      } else outU[m] = inv ? -u[m] : u[m];
      if (otaBusy) { u[m] = 0; outU[m] = 0; }
      motorWrite(m, outU[m]);
    }

    if (++logDiv >= CONTROL_HZ / LOG_HZ) {
      logDiv = 0;
      portENTER_CRITICAL(&inaMux);
      float ip = inaPeak, vm = inaVMin;
      inaPeak = 0;
      inaVMin = 0;
      portEXIT_CRITICAL(&inaMux);
      if (ip == 0) ip = inaMA;
      if (vm == 0) vm = inaV;
      ringPush({nowMs, {st[0].target, st[1].target}, {st[0].ref, st[1].ref}, {st[0].pos, st[1].pos}, {u[0], u[1]}, ip, vm});
    }
  }
}

// ------------------------- Web + USB -------------------------
static char jbuf[12288];

// Một yêu cầu có thể đến từ WiFi (WebServer) hoặc từ USB/UART (trang DieuKhien_USB.html trên máy tính).
// Các hàm xử lý dùng RQ.hasArg / RQ.arg / RQ.send nên chạy y hệt cho cả 2 đường.
//  Máy tính gửi 1 dòng:   #<id> <đường dẫn>?<tham số>\n          vd: #12 /data?since=100&m=0
//  ESP32 trả về:          \x02<id> <số byte>\n<nội dung>\x03
// Các dòng Serial khác (nhật ký, lệnh gõ tay) vẫn dùng bình thường.
struct Req {
  bool usb = false;
  bool cloud = false;             // yêu cầu từ xa qua Internet (tham số cũng nằm trong k/v như USB)
  char cid[16] = "";              // máy xem đã gửi yêu cầu từ xa
  static const int NMAX = 16;
  String k[NMAX], v[NMAX];
  int n = 0;
  uint32_t id = 0;
  bool hasArg(const char* key) {
    if (!usb) return server.hasArg(key);
    for (int i = 0; i < n; i++) if (k[i] == key) return true;
    return false;
  }
  String arg(const char* key) {
    if (!usb) return server.arg(key);
    for (int i = 0; i < n; i++) if (k[i] == key) return v[i];
    return String();
  }
  int args() { return usb ? n : server.args(); }
  void send(int code, const char* type, const char* body) {
    if (!usb) { server.send(code, type, body); return; }
    if (cloud) cloudReply(cid, id, code, body, strlen(body), false);
    else sendUsb(code, body, strlen(body));
  }
  void sendP(int code, const char* type, PGM_P html) {
    if (!usb) { server.send_P(code, type, html); return; }
    if (cloud) cloudReply(cid, id, code, html, strlen_P(html), true);
    else sendUsb(code, html, strlen_P(html));
  }
  void sendUsb(int code, const char* body, size_t len) {
    char h[40];
    int hl = snprintf(h, sizeof(h), "\x02%lu %u %u\n", (unsigned long)id, (unsigned)code, (unsigned)len);
    Serial.write((const uint8_t*)h, hl);
    Serial.write((const uint8_t*)body, len);
    Serial.write((uint8_t)0x03);
  }
};
static Req RQ;
static bool remMove[MOTOR_N] = {false, false}, remPump = false;   // trục / bơm đang chạy theo lệnh từ xa (xem cloudTick)
static uint32_t usbLast = 0;        // lần cuối nhận yêu cầu qua USB -> tạm tắt in Teleplot cho đỡ nghẽn

static void jsonEsc(char* dst, size_t n, const char* s) {
  size_t j = 0;
  for (; *s && j + 2 < n; s++) {
    if (*s == '"' || *s == '\\') dst[j++] = '\\';
    dst[j++] = *s;
  }
  dst[j] = 0;
}

// Động cơ được chọn trong yêu cầu web: m=0 (động cơ 1, mặc định) hoặc m=1 (động cơ 2)
static int motorArg() {
  if (!RQ.hasArg("m")) return 0;
  return constrain((int)RQ.arg("m").toInt(), 0, MOTOR_N - 1);
}

static void handleData() {
  const int mi = motorArg();
  uint32_t since = RQ.hasArg("since") ? (uint32_t)strtoul(RQ.arg("since").c_str(), nullptr, 10) : 0;
  uint32_t seq = ringSeq;
  if (since > seq) since = 0;                        // ESP32 vừa khởi động lại
  if (seq - since > RING - 8) since = seq - (RING - 8);
  if (seq - since > 200) since = seq - 200;          // tối đa 200 mẫu / lần
  if (RQ.hasArg("ns") || RQ.cloud) since = seq;                   // ns=1: chỉ lấy trạng thái, không kèm mẫu biểu đồ (giao diện chính dùng cho nhẹ)

  int n = snprintf(jbuf, sizeof(jbuf), "{\"seq\":%lu,\"s\":[", (unsigned long)seq);
  for (uint32_t i = since; i < seq; i++) {
    Sample s;
    portENTER_CRITICAL(&ringMux);
    s = ring[i % RING];
    portEXIT_CRITICAL(&ringMux);
    n += snprintf(jbuf + n, sizeof(jbuf) - n, "%s[%lu,%.2f,%.2f,%.2f,%.3f,%.0f,%.2f]", i == since ? "" : ",",
                  (unsigned long)s.t, s.tgt[mi], s.ref[mi], s.pos[mi], s.u[mi], s.i, s.v);
    if (n > (int)sizeof(jbuf) - 1200) break;
  }

  LOCK();
  CtrlStatus st = ctrl[mi].status();
  MoveMetrics m = ctrl[mi].metrics();
  const CtrlParams& p = ctrl[mi].params();
  bool prof = p.useProfile, tuned = p.tuned;
  float cpr = p.cpr;
  bool lHit = ctrl[mi].limitHit();
  int lDir = ctrl[mi].limitDir();
  int hHomed = ctrl[mi].homed(), hStage = ctrl[mi].homeStage(), hValid = ctrl[mi].spanValid();
  float hSpan = ctrl[mi].span();
  const int known = angleKnown(mi) ? 1 : 0;
  int other[MOTOR_N];                                  // trạng thái cả 2 động cơ (hiện trên nút chọn động cơ)
  for (int k = 0; k < MOTOR_N; k++) other[k] = manOn[k] ? 9 : (int)ctrl[k].status().state;
  UNLOCK();
  char msg[200];
  jsonEsc(msg, sizeof(msg), st.msg);
  n += snprintf(jbuf + n, sizeof(jbuf) - n,
                "],\"st\":{\"state\":%d,\"msg\":\"%s\",\"pos\":%.2f,\"vel\":%.1f,\"tgt\":%.2f,\"u\":%.3f,"
                "\"hold\":%d,\"prog\":%d,\"mode\":%d,\"tuned\":%d,\"cal\":%ld,\"cpr\":%.1f,"
                "\"m\":{\"id\":%lu,\"from\":%.2f,\"to\":%.2f,\"os\":%.2f,\"ts\":%.0f,\"fe\":%.2f},"
                "\"man\":%d,\"manU\":%.3f,\"ina\":%d,\"mA\":%.1f,\"V\":%.2f,\"up\":%lu,\"rst\":%d,\"mi\":%d,\"all\":[%d,%d],\"run\":%d,\"known\":%d,"
                "\"lim\":{\"pin\":%d,\"en\":%d,\"inv\":%d,\"lv\":%d,\"hit\":%d,\"dir\":%d,"
                "\"homed\":%d,\"hs\":%d,\"sv\":%d,\"span\":%.2f,\"auto\":%d}}}",
                (int)st.state, msg, st.pos, st.vel, st.target, st.u, st.holding ? 1 : 0, st.tuneProgress,
                prof ? 1 : 0, tuned ? 1 : 0, (long)st.calCounts, cpr, (unsigned long)m.id, m.from, m.to, m.overshoot, m.settleMs, m.finalErr,
                manOn[mi] ? 1 : 0, (float)manU[mi], inaOk ? 1 : 0, (float)inaMA, (float)inaV, (unsigned long)(millis() / 1000), rstReason,
                mi, other[0], other[1], runMask(), known,
                limCfg[mi].pin, limCfg[mi].en, limCfg[mi].inv, (int)limRawLv[mi], lHit ? 1 : 0, lDir,
                hHomed, hStage, hValid, hSpan, homeCfg[mi].autoHome);
  RQ.send(200, "application/json", jbuf);
}

static void sendParams() {
  const int mi = motorArg();
  LOCK();
  CtrlParams p = ctrl[mi].params();
  char rep[400];
  jsonEsc(rep, sizeof(rep), ctrl[mi].tuneReport());
  UNLOCK();
  snprintf(jbuf, sizeof(jbuf),
           "{\"kp\":%.6f,\"ki\":%.6f,\"kd\":%.7f,\"vmax\":%.1f,\"amax\":%.1f,\"udead\":%.3f,\"umax\":%.3f,"
           "\"hold\":%.2f,\"K\":%.1f,\"tau\":%.4f,\"mode\":%d,\"inv\":%d,\"tuned\":%d,\"ag\":%d,\"cpr\":%.1f,"
           "\"report\":\"%s\"}",
           p.kp, p.ki, p.kd, p.vmax, p.amax, p.uDead, p.uMax, p.holdBand, p.K, p.tau, p.useProfile ? 1 : 0,
           p.invert ? 1 : 0, p.tuned ? 1 : 0, p.aggress, p.cpr, rep);
  RQ.send(200, "application/json", jbuf);
}

// Bit m = 1 khi động cơ m đang được cấp PWM hoặc đang chạy tay -> các trang web hiện nút NGẮT to giữa màn hình
static int runMask() {
  int r = 0;
  for (int m = 0; m < MOTOR_N; m++) if (manOn[m] || fabsf((float)outU[m]) > 0.001f) r |= 1 << m;
  return r;
}

// /estop: ngắt CẢ HAI động cơ bằng 1 lệnh (tắt chạy tay, bám sáng, auto-tune, dò công tắc). Không đụng tới bơm.
static void handleEstop() {
  LOCK();
  for (int m = 0; m < MOTOR_N; m++) {
    manOn[m] = false;
    trk[m].setEnabled(false, ctrl[m]);
    ctrl[m].stop();
  }
  UNLOCK();
  RQ.send(200, "application/json", "{\"ok\":1}");
}

static void handleCmd() {
  const int mi = motorArg();
  if (!RQ.cloud) remMove[mi] = false;     // lệnh tại chỗ -> thôi canh mất mạng cho trục này
  Controller& c = ctrl[mi];
  bool zero = false;
  if (RQ.hasArg("man")) {               // chạy tay: man=-1..1&s=<mã phiên>[&start=1], man=off để dừng
    String a = RQ.arg("man");
    uint32_t sid = (uint32_t)strtoul(RQ.arg("s").c_str(), nullptr, 10);
    bool ok = true;
    if (a == "off") manOn[mi] = false;
    else if (RQ.hasArg("start")) {      // chỉ lệnh "start" mới bật motor
      LOCK();
      trk[mi].setEnabled(false, c);         // ngắt PID + bám sáng của động cơ này
      c.stop();
      UNLOCK();
      manU[mi] = constrain(a.toFloat(), -1.f, 1.f);
      manLast[mi] = millis();
      manSess[mi] = sid;
      manOn[mi] = true;
    } else if (manOn[mi] && sid == manSess[mi]) {   // lệnh giữ / đổi PWM của đúng phiên đang chạy
      manU[mi] = constrain(a.toFloat(), -1.f, 1.f);
      manLast[mi] = millis();
    } else ok = false;                      // phiên đã dừng (bấm Dừng, hết giờ, ESP32 khởi động lại) -> bỏ qua
    RQ.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
    return;
  }
  if (RQ.args() > (RQ.hasArg("m") ? 1 : 0)) manOn[mi] = false;   // lệnh khác (đặt góc, ngắt, tune...) -> thoát chạy tay
  LOCK();
  if (RQ.hasArg("target")) c.setTarget(RQ.arg("target").toFloat());
  if (RQ.hasArg("jog")) c.jog(RQ.arg("jog").toFloat());
  if (RQ.hasArg("stop")) c.stop();
  if (RQ.hasArg("mode")) c.setMode(RQ.arg("mode") == "1");
  if (RQ.hasArg("tune")) c.startTune((uint8_t)RQ.arg("tune").toInt());
  if (RQ.hasArg("abort")) c.abortTune();
  if (RQ.hasArg("cal")) c.startCal();
  if (RQ.hasArg("calrun")) c.calRun(RQ.arg("calrun").toFloat());
  if (RQ.hasArg("calok")) c.finishCal(RQ.arg("calok").toFloat());
  if (RQ.hasArg("calcancel")) c.cancelCal();
  if (RQ.hasArg("recal")) { float v = RQ.arg("recal").toFloat(); if (v >= 20.f && v <= 1e7f) { trk[mi].setEnabled(false, c); c.rescaleCpr(v); } }   // hiệu chỉnh theo góc đo thực tế
  if (RQ.hasArg("home")) { trk[mi].setEnabled(false, c); c.startHome(RQ.arg("home") == "2"); }   // home=2: dò 2 công tắc, home=1: về gốc
  if (RQ.hasArg("zero")) zero = true;
  if (zero) { encoderReset(mi); c.onZero(); posKnown[mi] = true; }
  UNLOCK();
  RQ.send(200, "application/json", "{\"ok\":1}");
}

static void handleSet() {
  const int mi = motorArg();
  bool save = RQ.hasArg("save");
  LOCK();
  CtrlParams p = ctrl[mi].params();
  if (RQ.hasArg("defaults")) { float c = p.cpr; p = CtrlParams(); p.cpr = c; }   // giữ số xung/vòng đã dò
  auto rd = [](const char* k, float& v) { if (RQ.hasArg(k)) v = RQ.arg(k).toFloat(); };
  rd("kp", p.kp); rd("ki", p.ki); rd("kd", p.kd);
  rd("vmax", p.vmax); rd("amax", p.amax);
  rd("udead", p.uDead); rd("umax", p.uMax); rd("hold", p.holdBand);
  if (RQ.hasArg("inv")) p.invert = RQ.arg("inv") == "1";
  if (RQ.hasArg("cpr")) { float c = RQ.arg("cpr").toFloat(); if (c >= 20.f && c <= 1e7f) p.cpr = c; }
  // Chặn giá trị vô lý
  p.uMax = constrain(p.uMax, 0.05f, 1.f);
  p.uDead = constrain(p.uDead, 0.f, 0.8f);
  p.vmax = constrain(p.vmax, 1.f, 20000.f);
  p.amax = constrain(p.amax, 1.f, 500000.f);
  p.holdBand = constrain(p.holdBand, 0.f, 10.f);
  if (p.kp < 0) p.kp = 0;
  if (p.ki < 0) p.ki = 0;
  if (p.kd < 0) p.kd = 0;
  ctrl[mi].setParams(p);
  UNLOCK();
  if (save) saveParams(mi, p);
  sendParams();
}

// ------------------------- Web: trang LDR / bám sáng -------------------------
static const char* const TRACK_STATE_NAME[] = {"Tắt", "Cân bằng", "Đang quay", "Chạm giới hạn", "Chờ motor"};

// /ldrdata: giá trị 4 LDR + trạng thái bám sáng của CẢ 2 trục (ax[0] = động cơ 1, ax[1] = động cơ 2)
static void handleLdrData() {
  TrackStatus t[MOTOR_N];
  CtrlStatus st[MOTOR_N];
  LOCK();
  for (int m = 0; m < MOTOR_N; m++) { t[m] = trk[m].status(); st[m] = ctrl[m].status(); }
  UNLOCK();
  int n = snprintf(jbuf, sizeof(jbuf), "{\"t\":%lu,\"run\":%d,\"v\":[", (unsigned long)millis(), runMask());
  for (int i = 0; i < LDR_N; i++) n += snprintf(jbuf + n, sizeof(jbuf) - n, "%s%.0f", i ? "," : "", t[0].v[i]);
  n += snprintf(jbuf + n, sizeof(jbuf) - n, "],\"pin\":[");
  for (int i = 0; i < LDR_N; i++) n += snprintf(jbuf + n, sizeof(jbuf) - n, "%s%d", i ? "," : "", ldrPin(i));
  n += snprintf(jbuf + n, sizeof(jbuf) - n, "],\"ax\":[");
  for (int m = 0; m < MOTOR_N; m++) {
    char msg[200], cmsg[200];
    jsonEsc(msg, sizeof(msg), t[m].msg);
    jsonEsc(cmsg, sizeof(cmsg), st[m].msg);
    n += snprintf(jbuf + n, sizeof(jbuf) - n,
                  "%s{\"d\":%.0f,\"on\":%d,\"ts\":%d,\"tsn\":\"%s\",\"mv\":%d,\"msg\":\"%s\","
                  "\"cs\":%d,\"cmsg\":\"%s\",\"pos\":%.2f,\"tgt\":%.2f,\"hold\":%d,\"man\":%d}",
                  m ? "," : "", t[m].diff, t[m].on ? 1 : 0, (int)t[m].state, TRACK_STATE_NAME[(int)t[m].state], t[m].move, msg,
                  (int)st[m].state, cmsg, st[m].pos, st[m].target, st[m].holding ? 1 : 0, manOn[m] ? 1 : 0);
  }
  snprintf(jbuf + n, sizeof(jbuf) - n, "]}");
  RQ.send(200, "application/json", jbuf);
}

static void sendLdrParams(int saved = -1) {   // saved: -1 = không lưu, 0 = lưu lỗi, 1 = đã lưu flash
  const int mi = motorArg();
  LOCK();
  TrackParams p = trk[mi].params();
  UNLOCK();
  snprintf(jbuf, sizeof(jbuf),
           "{\"m\":%d,\"a\":%d,\"b\":%d,\"ths\":%.0f,\"thp\":%.0f,\"spd\":%.2f,\"inv\":%d,\"lim\":%d,"
           "\"min\":%.1f,\"max\":%.1f,\"flt\":%.0f,\"auto\":%d,\"sv\":%d}",
           mi, p.chA, p.chB, p.thStart, p.thStop, p.speed, p.invert ? 1 : 0, p.useLimits ? 1 : 0,
           p.minDeg, p.maxDeg, p.filterMs, p.autoStart ? 1 : 0, saved);
  RQ.send(200, "application/json", jbuf);
}

static void handleLdrSet() {
  const int mi = motorArg();
  bool save = RQ.hasArg("save");
  LOCK();
  TrackParams p = trk[mi].params();
  if (RQ.hasArg("defaults")) p = trackDefaults(mi);
  auto rd = [](const char* k, float& v) { if (RQ.hasArg(k)) v = RQ.arg(k).toFloat(); };
  auto rb = [](const char* k, bool& v) { if (RQ.hasArg(k)) v = RQ.arg(k) == "1"; };
  if (RQ.hasArg("a")) p.chA = (uint8_t)constrain(RQ.arg("a").toInt(), 0, LDR_N - 1);
  if (RQ.hasArg("b")) p.chB = (uint8_t)constrain(RQ.arg("b").toInt(), 0, LDR_N - 1);
  rd("ths", p.thStart); rd("thp", p.thStop); rd("spd", p.speed);
  rd("min", p.minDeg); rd("max", p.maxDeg); rd("flt", p.filterMs);
  rb("inv", p.invert); rb("lim", p.useLimits); rb("auto", p.autoStart);
  trk[mi].setParams(p);
  p = trk[mi].params();
  UNLOCK();
  int saved = save ? (saveTrack(mi, p) ? 1 : 0) : -1;
  sendLdrParams(saved);
}

// /ldrcmd?track=0|1&m=0|1   hoặc   /ldrcmd?track=0|1&all=1 (cả 2 trục)
static void handleLdrCmd() {
  bool ok = true;
  if (RQ.hasArg("track")) {
    bool on = RQ.arg("track") == "1";
    int m0 = RQ.hasArg("all") ? 0 : motorArg(), m1 = RQ.hasArg("all") ? MOTOR_N - 1 : m0;
    for (int m = m0; m <= m1; m++) {
      if (on) manOn[m] = false;             // đang chạy tay -> thoát chạy tay để bám sáng
      LOCK();
      if (!trk[m].setEnabled(on, ctrl[m])) ok = false;
      UNLOCK();
    }
  }
  RQ.send(200, "application/json", ok ? "{\"ok\":1}" : "{\"ok\":0}");
}

// ------------------------- Web: trang xem tín hiệu encoder -------------------------
// /encdata: cả 2 encoder — mức A/B, số xung, số cạnh từng kênh, lỗi, PWM đang xuất
static void handleEncData() {
  int n = snprintf(jbuf, sizeof(jbuf), "{\"t\":%lu,\"run\":%d,\"e\":[", (unsigned long)millis(), runMask());
  for (int m = 0; m < MOTOR_N; m++) {
    EncDiag d;
    encDiagRead(m, d);
    LOCK();
    float cpr = ctrl[m].params().cpr;
    CtrlStatus st = ctrl[m].status();
    UNLOCK();
    n += snprintf(jbuf + n, sizeof(jbuf) - n,
                  "%s{\"a\":%d,\"b\":%d,\"pa\":%d,\"pb\":%d,\"c\":%ld,\"rel\":%ld,\"ea\":%lu,\"eb\":%lu,\"bad\":%lu,\"gl\":%lu,"
                  "\"cpr\":%.1f,\"u\":%.3f,\"man\":%d,\"st\":%d}",
                  m ? "," : "", d.a, d.b, d.pinA, d.pinB, (long)d.count, (long)d.rel, (unsigned long)d.edgeA, (unsigned long)d.edgeB,
                  (unsigned long)d.bad, (unsigned long)d.glitch, cpr, (float)outU[m], manOn[m] ? 1 : 0, (int)st.state);
  }
  snprintf(jbuf + n, sizeof(jbuf) - n, "]}");
  RQ.send(200, "application/json", jbuf);
}

// /enccap?m=&start=1 bắt đầu chụp; /enccap?m= đọc kết quả: [[µs, trạng thái], ...]
static EncEvent* capTmp = nullptr;          // cấp phát trên heap trong setup()
static void handleEncCap() {
  const int mi = motorArg();
  if (RQ.hasArg("start")) encCapStart(mi);
  uint8_t s0 = 0;
  uint32_t el = 0;
  int cnt = capTmp ? encCapRead(mi, capTmp, s0, el) : 0;
  int n = snprintf(jbuf, sizeof(jbuf), "{\"m\":%d,\"s0\":%d,\"el\":%lu,\"max\":%d,\"ev\":[", mi, s0, (unsigned long)el, ENC_CAP_N);
  for (int i = 0; i < cnt && n < (int)sizeof(jbuf) - 40; i++)
    n += snprintf(jbuf + n, sizeof(jbuf) - n, "%s[%lu,%d]", i ? "," : "", (unsigned long)capTmp[i].us, capTmp[i].s);
  snprintf(jbuf + n, sizeof(jbuf) - n, "]}");
  RQ.send(200, "application/json", jbuf);
}

// ------------------------- Bảng đường dẫn (dùng chung WiFi + USB) -------------------------
static void handleIna() {
  // {"ok":..,"mA":..,"V":.. (kênh tải), "ch":[{"n":tên,"k":khoá,"a":địa chỉ,"t":219/226/0,"ok":..,"mA":..,"V":..,"inv":đảo dấu,"dm":1 = chiều chọn tay,"sh":điện trở đo Ω,"sd":số mặc định,"au":1 = con tự dò},...],
  //  "bus":{"sda","scl": chân đang dùng, "s0","c0": chân trong config.h, "lo": 1 SDA / 2 SCL mặc định bị kéo xuống 0V},
  //  "sp":[con INA có thật nhưng chưa dùng, cùng dạng, không có n và k]}
  // "lux":{"ok","lx":lux,"g":W/m²,"sat","k":lux trên 1 W/m²,"wp","pr","pra":PR tức thời/tích luỹ (-1 = chưa có),"e":Wh,"h":Wh/m²,"s":giây,"is":INA tấm pin chạm trần}
  char b[2000];
  int n = snprintf(b, sizeof(b), "{\"ok\":%d,\"mA\":%.1f,\"V\":%.2f,\"ch\":[", inaOk ? 1 : 0, (float)inaMA, (float)inaV);
  uint32_t used = 0;
  for (int c = 0; c < inaCount() && n < (int)sizeof(b) - 160; c++) {
    const int d = inaDevOf(c);
    used |= 1u << d;
    n += snprintf(b + n, sizeof(b) - n, "%s{\"n\":\"%s\",\"k\":\"%s\",\"a\":%d,\"t\":%d,\"ok\":%d,\"mA\":%.1f,\"V\":%.2f,\"inv\":%d,\"dm\":%d,\"sh\":%.5f,\"sd\":%.5f,\"au\":%d}",
                  c ? "," : "", inaName(c), inaKey(c), inaDevAddr(d), inaDevType(d), inaDOk[d] ? 1 : 0, (float)inaDMA[d], (float)inaDV[d], inaDevInv(d) ? 1 : 0, dirMan & dirBit(d) ? 1 : 0, inaShunt(d), inaDefShunt(d), inaIsAuto(c) ? 1 : 0);
  }
  n += snprintf(b + n, sizeof(b) - n, "],\"bus\":{\"sda\":%d,\"scl\":%d,\"s0\":%d,\"c0\":%d,\"lo\":%d},\"sp\":[",
                inaSda(), inaScl(), INA_SDA_PIN, INA_SCL_PIN, inaLowPins());
  bool first = true;
  for (int d = 0; d < inaDevCount() && n < (int)sizeof(b) - 500; d++) {
    if ((used & (1u << d)) || !inaDevType(d)) continue;
    n += snprintf(b + n, sizeof(b) - n, "%s{\"a\":%d,\"t\":%d,\"ok\":%d,\"mA\":%.1f,\"V\":%.2f,\"inv\":%d,\"dm\":%d,\"sh\":%.5f,\"sd\":%.5f}", first ? "" : ",",
                  inaDevAddr(d), inaDevType(d), inaDOk[d] ? 1 : 0, (float)inaDMA[d], (float)inaDV[d], inaDevInv(d) ? 1 : 0, dirMan & dirBit(d) ? 1 : 0, inaShunt(d), inaDefShunt(d));
    first = false;
  }
  n += snprintf(b + n, sizeof(b) - n, "],\"dht\":{\"pin\":%d,\"ok\":%d,\"t\":%.1f,\"h\":%.1f},",
                DHT_PIN, dhtOk ? 1 : 0, (float)dhtT, (float)dhtH);
  snprintf(b + n, sizeof(b) - n, "\"lux\":{\"ok\":%d,\"lx\":%.0f,\"g\":%.1f,\"sat\":%d,\"k\":%.2f,\"wp\":%.1f,\"pr\":%.3f,\"pra\":%.3f,"
           "\"e\":%.2f,\"h\":%.1f,\"s\":%lu,\"is\":%d}}",
           luxOk ? 1 : 0, (float)luxV, (float)luxG, luxSat ? 1 : 0, (float)luxK, (float)pvWp, (float)prNow, (float)prAvg,
           (float)pvWh, (float)sunWh, (unsigned long)prSec, pvSat ? 1 : 0);
  RQ.send(200, "application/json", b);
}
// ------------------------- Gán con INA nào đo dòng nào (web: Nâng cao -> Gán cảm biến INA) -------------------------
// Đọc cách gán đã lưu (lưu theo địa chỉ I2C). Chưa có bản 3 con thì lấy từ bản 4 con cũ: động cơ -> tải, tấm pin và ắc quy giữ nguyên, bỏ bơm.
static bool inaLoadMap(uint8_t* map) {
  uint8_t a[INA_MAX];
  const int n = inaCount();
  if (prefs.getBytesLength(INA_KEY) == (size_t)n) prefs.getBytes(INA_KEY, a, n);
  else if (n == 3 && prefs.getBytesLength(INA_KEY_OLD) == 4) prefs.getBytes(INA_KEY_OLD, a, 4);
  else return false;
  uint32_t used = 0;
  for (int c = 0; c < n; c++) {
    const int d = inaDevByAddr(a[c]);
    if (d < 0 || (used & (1u << d))) return false;   // config.h đã đổi địa chỉ -> dùng mặc định
    used |= 1u << d;
    map[c] = d;
  }
  return true;
}
// /inaset?a=<địa chỉ, vd 65>&k=<khoá dòng: tai|pin|acquy>  -> con INA ở địa chỉ a đo dòng k.
//   Con a đang đo dòng khác thì 2 con đổi chỗ; con a chưa dùng thì con cũ của k thành chưa dùng.
// /inaset?reset=1 -> về mặc định theo INA_CHANNELS. Lưu flash ngay. Trả {"ok":1,"sv":0|1}
// /inaset?keep=1 -> lưu luôn cách gán đang chạy (kể cả con tự dò).
// /inaset?a=<địa chỉ>&dir=auto|0|1 -> chiều dòng của con INA đó: tự nhận / thuận / đảo dấu (đấu ngược IN+ / IN-). inv=0|1 như dir=0|1.
// /inaset?a=<địa chỉ>&vom=<A> -> đồng hồ đang chỉ bấy nhiêu ampe: tính lại điện trở đo của con đó từ dòng trung bình 1 s.
// /inaset?a=<địa chỉ>&sh=<Ω>  -> đặt thẳng điện trở đo; sh=0 về số trong config.h. Trả thêm {"sh":số mới}
static void inaCal() {
  const int a = RQ.arg("a").toInt(), d = inaDevByAddr(a);
  const char* err = nullptr;
  float r = 0;
  if (d < 0) err = "Sai địa chỉ INA";
  else if (RQ.hasArg("vom")) {
    const float vom = fabsf(RQ.arg("vom").toFloat()), now = fabsf(inaAvg[d]) / 1000.f;
    r = vom > 0 ? inaShunt(d) * now / vom : 0;
    if (!inaDevType(d) || !inaDOk[d]) err = "Không đọc được con INA này";
    else if (fabsf(inaDMA[d]) >= 0.98f * (inaDevType(d) == 226 ? 81.92f : 320.f) / inaShunt(d)) err = "INA đang chạm trần đo, không chỉnh được";
    else if (!(vom >= 0.2f) || now * inaShunt(d) < 0.003f) err = "Dòng nhỏ quá, cần từ khoảng 0,2 A trở lên";
    else if (r < inaDefShunt(d) * 0.5f || r > inaDefShunt(d) * 2.f) err = "Lệch quá 2 lần so với số mặc định: kiểm tra mối hàn, thang đo VOM và địa chỉ con INA";
  } else {
    r = RQ.arg("sh").toFloat();
    if (r == 0) r = inaDefShunt(d);
    if (!(r >= INA_SHUNT_MIN && r <= INA_SHUNT_MAX)) err = "Điện trở đo phải từ 0,001 đến 0,2 Ω";
  }
  char b[200];
  if (err) snprintf(b, sizeof(b), "{\"ok\":0,\"err\":\"%s\"}", err);
  else {
    inaAvg[d] = inaAvg[d] * inaShunt(d) / r;           // số trung bình đang tính theo điện trở cũ -> đổi theo để bấm Chỉnh lần nữa vẫn đúng
    inaSetShunt(d, r);
    const String k = String(SH_KEY) + a;
    const bool def = RQ.hasArg("sh") && RQ.arg("sh").toFloat() == 0;
    const bool sv = def ? !prefs.isKey(k.c_str()) || prefs.remove(k.c_str()) : prefs.putFloat(k.c_str(), r) == sizeof(float);
    delay(250);                                        // chờ inaTask đọc lại với số mới
    snprintf(b, sizeof(b), "{\"ok\":1,\"sv\":%d,\"sh\":%.5f}", sv ? 1 : 0, r);
  }
  RQ.send(200, "application/json", b);
}
static void handleInaSet() {
  const int n = inaCount();
  if (RQ.hasArg("vom") || RQ.hasArg("sh")) { inaCal(); return; }
  if (RQ.hasArg("inv") || RQ.hasArg("dir")) {
    const int a = RQ.arg("a").toInt();
    if (inaDevByAddr(a) < 0) { RQ.send(200, "application/json", "{\"ok\":0,\"err\":\"Sai địa chỉ INA\"}"); return; }
    const String v = RQ.hasArg("dir") ? RQ.arg("dir") : RQ.arg("inv");
    if (v != "auto" && v != "0" && v != "1") { RQ.send(200, "application/json", "{\"ok\":0,\"err\":\"Chiều dòng phải là auto, 0 hoặc 1\"}"); return; }
    const int d = inaDevByAddr(a);
    const uint16_t bit = dirBit(d);
    if (v == "auto") dirMan = dirMan & ~bit;           // giữ dấu hiện tại, sai thì inaDirTick() tự đảo
    else {
      dirMan = dirMan | bit;
      if (inaDevInv(d) != (v == "1")) { inaSetInvMask(inaInvMask() ^ bit); inaAvg[d] = -inaAvg[d]; }
    }
    const bool sv = dirStore();
    delay(250);                                        // chờ inaTask đọc lại với dấu mới
    RQ.send(200, "application/json", sv ? "{\"ok\":1,\"sv\":1}" : "{\"ok\":1,\"sv\":0}");
    return;
  }
  uint8_t map[INA_MAX] = {0};
  for (int c = 0; c < n; c++) map[c] = RQ.hasArg("reset") ? inaDefDev(c) : inaDevOf(c);
  if (!RQ.hasArg("reset") && !RQ.hasArg("keep")) {
    const int d = inaDevByAddr(RQ.arg("a").toInt());
    const String k = RQ.arg("k");
    int to = -1, from = -1;
    for (int c = 0; c < n; c++) {
      if (k == inaKey(c)) to = c;
      if (map[c] == d) from = c;
    }
    if (to < 0 || d < 0) { RQ.send(200, "application/json", "{\"ok\":0,\"err\":\"Sai địa chỉ INA hoặc tên dòng đo\"}"); return; }
    if (from >= 0) map[from] = map[to];
    map[to] = d;
  }
  uint8_t addr[INA_MAX];
  for (int c = 0; c < n; c++) addr[c] = inaDevAddr(map[c]);
  const bool sv = prefs.putBytes(INA_KEY, addr, n) == (size_t)n;
  portENTER_CRITICAL(&inaMux);
  memcpy(inaNew, map, sizeof(inaNew));
  portEXIT_CRITICAL(&inaMux);
  inaPend = true;
  for (int i = 0; i < 100 && inaPend; i++) delay(5);   // chờ inaTask đổi xong để lần đọc /ina kế tiếp đã đúng
  if (inaPend) { RQ.send(200, "application/json", "{\"ok\":0,\"err\":\"ESP32 chưa đổi kịp, thử lại\"}"); return; }
  char b[40];
  snprintf(b, sizeof(b), "{\"ok\":1,\"sv\":%d}", sv ? 1 : 0);
  RQ.send(200, "application/json", b);
}
// ------------------------- Cài đặt bức xạ + PR (web: Nâng cao -> Cảm biến bức xạ và PR) -------------------------
// /luxset?k=120&wp=100   đổi hệ số lux trên 1 W/m² và Wp tấm pin
// /luxset?gref=850       máy đo chuẩn đang chỉ 850 W/m² -> tự tính lại hệ số từ lux hiện tại
// /luxset?reset=1        tính PR tích luỹ lại từ 0.   Đổi k hoặc wp cũng tính lại từ 0. Lưu flash ngay.
static void handleLuxSet() {
  float k = luxK, wp = pvWp;
  const char* err = nullptr;
  if (RQ.hasArg("k")) k = RQ.arg("k").toFloat();
  if (RQ.hasArg("wp")) wp = RQ.arg("wp").toFloat();
  if (RQ.hasArg("gref")) {
    const float g = RQ.arg("gref").toFloat();
    if (!luxOk) err = "Chưa thấy cảm biến SEN0540";
    else if (luxSat) err = "Cảm biến đang chạm trần đo, không hiệu chuẩn được";
    else if (!(g >= 100.f && g <= 1500.f)) err = "Số của máy đo phải từ 100 đến 1500 W/m²";
    else {
      k = luxV / g;
      if (!(k >= 20.f && k <= 500.f)) err = "Số máy đo lệch quá xa so với lux đang đo, kiểm tra lại cảm biến";
    }
  }
  if (!err && !(k >= 20.f && k <= 500.f)) err = "Hệ số phải từ 20 đến 500";
  if (!err && !(wp >= 1.f && wp <= 2000.f)) err = "Công suất tấm pin phải từ 1 đến 2000 Wp";
  char b[200];
  if (err) snprintf(b, sizeof(b), "{\"ok\":0,\"err\":\"%s\"}", err);
  else {
    const bool chg = k != luxK || wp != pvWp;
    bool sv = true;
    if (chg) {
      luxK = k;
      pvWp = wp;
      sv = prefs.putFloat("luxk", k) == sizeof(float) && prefs.putFloat("pvwp", wp) == sizeof(float);
    }
    if (chg || RQ.hasArg("reset")) prReset = true;
    snprintf(b, sizeof(b), "{\"ok\":1,\"sv\":%d,\"k\":%.2f,\"wp\":%.1f}", sv ? 1 : 0, k, wp);
  }
  RQ.send(200, "application/json", b);
}
// ------------------------- Tưới cây: relay bơm + cảm biến độ ẩm (điều khiển tay) -------------------------
static bool pumpOn = false;
static void pumpSet(bool on) {
  pumpOn = on;
#if PUMP_ACTIVE_LOW && PUMP_OFF_FLOAT
  // Bật: kéo IN xuống 0V. Tắt: thả nổi chân, module relay tự kéo IN lên 5V nên nhả chắc chắn.
  if (on) { pinMode(PUMP_RELAY_PIN, OUTPUT); digitalWrite(PUMP_RELAY_PIN, LOW); }   // lỡ ra 3,3V một chút thì relay vẫn tắt, vô hại
  else pinMode(PUMP_RELAY_PIN, INPUT);
#else
  const int lv = (on ^ (PUMP_ACTIVE_LOW != 0)) ? HIGH : LOW;
  digitalWrite(PUMP_RELAY_PIN, lv);   // đặt mức trước
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  digitalWrite(PUMP_RELAY_PIN, lv);   // ghi lại sau khi bật OUTPUT (bản Arduino mới bỏ qua lệnh ghi trước pinMode)
#endif
}
// /pumpdata: {"on":0|1,"raw":ADC,"pct":%,"do":0|1|-1}
static void handlePumpData() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(SOIL_AO_PIN);
  int raw = sum / 16;
  float pct = 100.f * (SOIL_ADC_DRY - raw) / (float)(SOIL_ADC_DRY - SOIL_ADC_WET);
  pct = constrain(pct, 0.f, 100.f);
  int dO = SOIL_DO_PIN >= 0 ? digitalRead(SOIL_DO_PIN) : -1;
  char b[80];
  snprintf(b, sizeof(b), "{\"on\":%d,\"raw\":%d,\"pct\":%.0f,\"do\":%d}", pumpOn ? 1 : 0, raw, pct, dO);
  RQ.send(200, "application/json", b);
}
// /pumpcmd?on=0|1
// GET /pins: số chân đang biên dịch trong code (config.h) để web vẽ sơ đồ chân. Chân công tắc hành trình xem /data, SDA/SCL tự dò xem /ina
static void handlePins() {
  char b[320];
  snprintf(b, sizeof(b),
           "{\"m1\":[%d,%d,%d],\"m2\":[%d,%d,%d],\"e1\":[%d,%d],\"e2\":[%d,%d],\"ldr\":[%d,%d,%d,%d],\"i2c\":[%d,%d],"
           "\"light\":%d,\"dht\":%d,\"relay\":%d,\"high\":%d,\"soil\":[%d,%d]}",
           MOTOR_PWM_PIN, MOTOR_IN1_PIN, MOTOR_IN2_PIN, MOTOR2_PWM_PIN, MOTOR2_IN1_PIN, MOTOR2_IN2_PIN,
           ENC_A_PIN, ENC_B_PIN, ENC2_A_PIN, ENC2_B_PIN, LDR_PIN_1, LDR_PIN_2, LDR_PIN_3, LDR_PIN_4, INA_SDA_PIN, INA_SCL_PIN,
           LIGHT_ADDR, DHT_PIN, PUMP_RELAY_PIN, PUMP_ACTIVE_LOW ? 0 : 1, SOIL_AO_PIN, SOIL_DO_PIN);
  RQ.send(200, "application/json", b);
}

static void handlePumpCmd() {
  if (RQ.hasArg("on")) {
    if (!RQ.cloud) remPump = false;
    pumpSet(RQ.arg("on") == "1");
    Serial.printf("Bơm: %s\n", pumpOn ? "BẬT" : "TẮT");
  }
  handlePumpData();
}

// /limset?m=0&pin=5&en=1&inv=0  -> đổi cấu hình công tắc hành trình của 1 động cơ (lưu flash)
static void handleLimSet() {
  const int mi = motorArg();
  LimCfg c = limCfg[mi];
  if (RQ.hasArg("pin")) { int p = RQ.arg("pin").toInt(); if (limPinOk(p)) c.pin = p; }
  if (RQ.hasArg("en")) c.en = RQ.arg("en") == "1";
  if (RQ.hasArg("inv")) c.inv = RQ.arg("inv") == "1";
  if (RQ.hasArg("auto")) { homeCfg[mi].autoHome = RQ.arg("auto") == "1"; prefs.putBytes(H_KEY[mi], &homeCfg[mi], sizeof(HomeCfg)); }
  if (c.pin >= 0 && c.pin == limCfg[1 - mi].pin && limCfg[1 - mi].en && c.en) {   // 2 động cơ không dùng chung 1 chân
    RQ.send(200, "application/json", "{\"ok\":0,\"err\":\"Chân này đang dùng cho động cơ kia\"}");
    return;
  }
  if (c.en && (c.pin == inaSda() || c.pin == inaScl())) {
    RQ.send(200, "application/json", "{\"ok\":0,\"err\":\"Chân này đang nối cảm biến I2C (INA)\"}");
    return;
  }
  if (c.pin < 0) c.en = 0;
  LOCK();
  limCfg[mi] = c;
  limApplyPin(mi);
  ctrl[mi].limitEnable(c.en);
  UNLOCK();
  prefs.putBytes(L_KEY[mi], &c, sizeof(c));
  char b[120];
  snprintf(b, sizeof(b), "{\"ok\":1,\"pin\":%d,\"en\":%d,\"inv\":%d}", c.pin, c.en, c.inv);
  RQ.send(200, "application/json", b);
}

// ------------------------- Nạp code qua WiFi: dừng hết trước khi ghi flash -------------------------
static void otaStop() {
  otaBusy = true;
  pumpSet(false);
  for (int m = 0; m < MOTOR_N; m++) {
    manOn[m] = false;
    LOCK();
    trk[m].setEnabled(false, ctrl[m]);
    ctrl[m].stop();
    UNLOCK();
  }
  delay(20);     // chờ vòng điều khiển 1 kHz xuất PWM = 0
}
static void otaFail() { otaBusy = false; }   // nạp lỗi: code cũ chạy tiếp, động cơ vẫn đứng yên tới khi có lệnh mới

struct Route { const char* path; void (*fn)(); };
static const Route ROUTES[] = {
  {"/", [] { RQ.sendP(200, "text/html", APP_HTML); }},      // giao diện chính mới
  {"/pid", [] { RQ.sendP(200, "text/html", INDEX_HTML); }}, // trang PID cũ (dò xung, chạy tay, biểu đồ 100 Hz)
  {"/ldr", [] { RQ.sendP(200, "text/html", LDR_HTML); }},
  {"/enc", [] { RQ.sendP(200, "text/html", ENC_HTML); }},
  {"/pump", [] { RQ.sendP(200, "text/html", PUMP_HTML); }},
  {"/pumpdata", handlePumpData},
  {"/pumpcmd", handlePumpCmd},
  {"/pins", handlePins},
  {"/ina", handleIna},
  {"/inaset", handleInaSet},
  {"/luxset", handleLuxSet},
  {"/data", handleData},
  {"/params", sendParams},
  {"/cmd", handleCmd},
  {"/estop", handleEstop},
  {"/set", handleSet},
  {"/limset", handleLimSet},
  {"/ldrdata", handleLdrData},
  {"/ldrparams", [] { sendLdrParams(); }},
  {"/ldrset", handleLdrSet},
  {"/ldrcmd", handleLdrCmd},
  {"/encdata", handleEncData},
  {"/enccap", handleEncCap},
  {"/encreset", [] { encDiagReset(motorArg()); RQ.send(200, "application/json", "{\"ok\":1}"); }},
};

// ------------------------- Yêu cầu qua USB -------------------------
static String urlDecode(const String& s) {
  String o;
  o.reserve(s.length());
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '+') o += ' ';
    else if (c == '%' && i + 2 < s.length()) { o += (char)strtol(s.substring(i + 1, i + 3).c_str(), nullptr, 16); i += 2; }
    else o += c;
  }
  return o;
}

// Tách "<đường dẫn>?<tham số>" vào RQ.k / RQ.v, trả về đường dẫn
static String parseUrl(const String& url) {
  const int q = url.indexOf('?');
  RQ.n = 0;
  if (q < 0) return url;
  String qs = url.substring(q + 1);
  int st = 0;
  while (st < (int)qs.length() && RQ.n < Req::NMAX) {
    int amp = qs.indexOf('&', st);
    if (amp < 0) amp = qs.length();
    String kv = qs.substring(st, amp);
    int eq = kv.indexOf('=');
    if (kv.length()) {
      RQ.k[RQ.n] = urlDecode(eq < 0 ? kv : kv.substring(0, eq));
      RQ.v[RQ.n] = eq < 0 ? String() : urlDecode(kv.substring(eq + 1));
      RQ.n++;
    }
    st = amp + 1;
  }
  return url.substring(0, q);
}

static void runRoute(const String& path) {
  for (const Route& r : ROUTES) if (path == r.path) { r.fn(); return; }
  RQ.send(404, "text/plain", "404");
}

static void handleUsbRequest(const String& line) {   // line = "#<id> <đường dẫn>?<tham số>"
  int sp = line.indexOf(' ');
  if (sp < 0) return;
  RQ.id = (uint32_t)strtoul(line.c_str() + 1, nullptr, 10);
  String url = line.substring(sp + 1);
  url.trim();
  String path = parseUrl(url);
  usbLast = millis();
  RQ.usb = true;
  runRoute(path);
  RQ.usb = false;
}

// ------------------------- Yêu cầu từ xa qua Internet (cloud.h, lọc bằng remote_gate.h) -------------------------
static const uint32_t REM_LOST_MS = 6000;        // máy điều khiển im lặng quá mức này khi trục đang quay -> dừng trục đó
static const uint32_t REM_PUMP_LOST_MS = 15000;  // tương tự với bơm
static const int REM_STALE_MS = 5000;            // lệnh bấm từ hơn 5 s trước (kẹt mạng) -> bỏ
static char remCid[16] = "";                     // máy vừa điều khiển
static uint32_t remHeard = 0;                    // lần cuối nghe thấy máy đó
static uint32_t remT[MOTOR_N] = {0, 0};

// Lệnh CTRL có được chạy không. Trả nullptr nếu được, ngược lại là lý do để hiện cho người bấm.
static const char* remoteCheck(const String& path, char* buf, size_t nb) {
  if (path == "/pumpcmd") return nullptr;
  const bool all = path == "/ldrcmd" && RQ.hasArg("all");
  const int m0 = all ? 0 : motorArg(), m1 = all ? MOTOR_N - 1 : m0;
  for (int m = m0; m <= m1; m++) {
    LOCK();
    const CtrlStatus st = ctrl[m].status();
    const bool homing = ctrl[m].homeStage() != 0, known = angleKnown(m);
    const TrackParams tp = trk[m].params();
    UNLOCK();
    const float lo = cloudLo(m), hi = cloudHi(m);
    if (manOn[m] || homing || st.state == CtrlState::TUNE || st.state == CtrlState::CAL) {
      snprintf(buf, nb, "Động cơ %d đang được thao tác tại chỗ", m + 1); return buf;
    }
    if (st.state == CtrlState::FAULT) { snprintf(buf, nb, "Động cơ %d đang báo lỗi, cần kiểm tra tại chỗ", m + 1); return buf; }
    if (!known) { snprintf(buf, nb, "Động cơ %d chưa biết góc thật từ lúc bật nguồn, cần về gốc hoặc đặt 0 tại chỗ", m + 1); return buf; }
    if (path == "/ldrcmd") {
      if (!tp.useLimits || tp.minDeg < lo || tp.maxDeg > hi) {
        snprintf(buf, nb, "Giới hạn bám sáng trục %d phải nằm trong %.0f đến %.0f độ, sửa ở trang Bám sáng khi ở nhà", m + 1, lo, hi); return buf;
      }
      continue;
    }
    float a;
    const bool jog = RQ.hasArg("jog");
    if (!remoteAngle(RQ.arg(jog ? "jog" : "target").c_str(), a)) return "Góc không hợp lệ";
    if (jog) a += st.state == CtrlState::RUN ? st.target : st.pos;   // giống Controller::jog
    if (!(a >= lo && a <= hi)) { snprintf(buf, nb, "Góc %.1f nằm ngoài vùng cho phép từ xa (%.0f đến %.0f độ)", a, lo, hi); return buf; }
  }
  return nullptr;
}

static void handleCloudRequest(const CloudReq& q) {
  char* p;
  RQ.id = (uint32_t)strtoul(q.line, &p, 10);
  const uint32_t sent = (uint32_t)strtoul(p, &p, 10);
  if (*p != ' ' || p[1] != '/') return;
  strlcpy(RQ.cid, q.cid, sizeof(RQ.cid));
  if (!strcmp(q.cid, remCid)) remHeard = millis();
  String path = parseUrl(String(p + 1));
  const char *k[Req::NMAX], *v[Req::NMAX];
  for (int i = 0; i < RQ.n; i++) { k[i] = RQ.k[i].c_str(); v[i] = RQ.v[i].c_str(); }
  const RemoteAccess ac = remoteAccess(path.c_str(), k, v, RQ.n);
  const char* no = nullptr;
  char why[170];
  RQ.usb = RQ.cloud = true;
  if (ac == RemoteAccess::DENY) no = "Mục này chỉ làm được khi dùng WiFi nhà";
  else if (ac != RemoteAccess::READ && !q.ctl) no = "Tài khoản này chỉ được xem";
  else if (ac == RemoteAccess::CTRL) {
    if (otaBusy) no = "ESP32 đang nạp code";
    else if (!cloudCtl()) no = "Điều khiển từ xa đang tắt. Bật ở trang Giám sát từ xa khi ở nhà";
    else if (!remoteFresh(millis(), sent, REM_STALE_MS)) no = "Mạng chậm, lệnh đến trễ nên đã bỏ. Bấm lại";
    else no = remoteCheck(path, why, sizeof(why));
  }
  if (no) {
    char b[220];
    snprintf(b, sizeof(b), "{\"ok\":0,\"err\":\"%s\"}", no);
    RQ.send(403, "application/json", b);
  } else {
    if (ac == RemoteAccess::CTRL) {
      strlcpy(remCid, q.cid, sizeof(remCid));
      remHeard = millis();
      if (path == "/cmd") {
        const int m = motorArg();
        LOCK(); trk[m].setEnabled(false, ctrl[m]); UNLOCK();
        remMove[m] = true;
        remT[m] = millis();
      } else if (path == "/pumpcmd") remPump = true;
      Serial.printf("[Từ xa] %s\n", p + 1);
    }
    runRoute(path);
  }
  RQ.usb = RQ.cloud = false;
}

// Người điều khiển từ xa mất mạng / tắt trang khi trục đang quay hoặc bơm đang chạy -> tự dừng.
// Bám sáng thì KHÔNG dừng: nó tự chạy cả ngày trong giới hạn góc của nó.
static void cloudTick() {
  const uint32_t lost = millis() - remHeard;
  for (int m = 0; m < MOTOR_N; m++) {
    if (!remMove[m] || millis() - remT[m] < 500) continue;
    LOCK();
    const CtrlStatus st = ctrl[m].status();
    const bool moving = st.state == CtrlState::RUN && !st.holding && !trk[m].status().on;
    if (!moving) remMove[m] = false;
    else if (lost > REM_LOST_MS) {
      ctrl[m].stop();
      remMove[m] = false;
      Serial.printf("[Từ xa] Mất liên lạc -> dừng động cơ %d\n", m + 1);
    }
    UNLOCK();
  }
  if (remPump && !pumpOn) remPump = false;
  if (remPump && lost > REM_PUMP_LOST_MS) { pumpSet(false); remPump = false; Serial.println("[Từ xa] Mất liên lạc -> tắt bơm"); }
}

// ------------------------- Lệnh qua Serial (như project cũ) -------------------------
static int serM = 0;   // động cơ đang nhận lệnh Serial (gõ m1 / m2 để đổi)
static void serialCommand(String s);
static void handleSerial() {           // đọc Serial không chặn; dòng bắt đầu bằng '#' = yêu cầu từ trang USB
  static char line[320];
  static int len = 0;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\r') continue;
    if (ch != '\n') { if (len < (int)sizeof(line) - 1) line[len++] = ch; continue; }
    line[len] = 0;
    len = 0;
    if (line[0] == '#') handleUsbRequest(String(line));
    else serialCommand(String(line));
  }
}

static void serialCommand(String s) {
  s.trim();
  if (s.length() == 0) return;
  if (s == "m1" || s == "m2") { serM = s == "m2" ? 1 : 0; Serial.printf("Lệnh Serial giờ áp dụng cho động cơ %d\n", serM + 1); return; }
  Controller& ctrl = ::ctrl[serM];
  LOCK();
  if (s == "stop") ctrl.stop();
  else if (s == "zero") { encoderReset(serM); ctrl.onZero(); posKnown[serM] = true; }
  else if (s == "pid") ctrl.setMode(false);
  else if (s == "profile") ctrl.setMode(true);
  else if (s.startsWith("tune")) ctrl.startTune(s.length() > 4 ? (uint8_t)s.substring(4).toInt() : 1);
  else if (s == "abort") ctrl.abortTune();
  else if (s == "cal") { ctrl.startCal(); Serial.println("Dò xung/vòng: quay trục ra N vòng rồi gõ: calok N  (vd: calok 1)"); }
  else if (s.startsWith("calok")) {
    float n = s.length() > 5 ? s.substring(5).toFloat() : 1.f;
    int32_t c = ctrl.status().calCounts;
    if (ctrl.finishCal(n > 0 ? n : 1.f)) Serial.printf("Đếm %ld xung / %.2f vòng -> %.1f xung/vòng. Hãy chạy tune\n", (long)c, n, ctrl.params().cpr);
    else Serial.println(ctrl.status().msg);
  }
  else if (s == "calcancel") ctrl.cancelCal();
  else if (s == "p") {
    const CtrlParams& p = ctrl.params();
    Serial.printf("xung/vòng=%.1f Kp=%.6f Ki=%.6f Kd=%.7f vmax=%.0f amax=%.0f deadzone=%.3f umax=%.2f K=%.0f tau=%.3f mode=%s\n",
                  p.cpr, p.kp, p.ki, p.kd, p.vmax, p.amax, p.uDead, p.uMax, p.K, p.tau, p.useProfile ? "profile" : "pid");
    Serial.println(ctrl.tuneReport());
  } else {
    float a = s.toFloat();
    ctrl.setTarget(a);
    Serial.printf("Động cơ %d — góc đích mới: %.1f°\n", serM + 1, a);
  }
  UNLOCK();
}

void setup() {
  pumpSet(false);                    // bơm TẮT ngay khi khởi động (xem pumpSet: thả nổi chân hoặc đặt mức rồi mới bật OUTPUT)
  if (SOIL_DO_PIN >= 0) pinMode(SOIL_DO_PIN, INPUT);
  Serial.setRxBufferSize(1024);
  Serial.begin(SERIAL_BAUD);
  delay(300);
  Serial.println("\n=== PID_Control_Web ===");
  rstReason = (int)esp_reset_reason();
  Serial.printf("Lý do khởi động: %d%s\n", rstReason, rstReason == ESP_RST_BROWNOUT ? " = SỤT ÁP (brownout)" : "");
  Serial.println("Lệnh Serial: m1 / m2 (chọn động cơ) | <số góc> | cal / calok N / calcancel | tune / tune0 / tune2 | stop | zero | pid | profile | p");

  ring = (Sample*)calloc(RING, sizeof(Sample));          // ~44 KB
  capTmp = (EncEvent*)calloc(ENC_CAP_N, sizeof(EncEvent));
  if (!ring || !capTmp) Serial.println("LỖI: không đủ RAM cho bộ đệm biểu đồ");

  prefs.begin("pidweb", false);
  encoderBegin();
  motorBegin();
  for (int m = 0; m < MOTOR_N; m++) {
    CtrlParams p = loadParams(m);
    if (p.cpr < 1.f) p.cpr = ENC_COUNTS_PER_REV;   // chưa dò -> lấy giá trị trong config.h
    // Một lần duy nhất sau khi lắp hộp số 120 rpm + mâm xoay 1:20: ghi số xung mới (63633) vào flash
    if (!prefs.getBool("mam20b", false)) {
      p.cpr = ENC_COUNTS_PER_REV;
      saveParams(m, p);
    }
    Serial.printf("Động cơ %d: số xung/vòng trục ra %.1f\n", m + 1, p.cpr);
    ctrl[m].begin(p);
  }
  prefs.putBool("mam20b", true);
  for (int m = 0; m < MOTOR_N; m++) {           // công tắc hành trình
    LimCfg c;
    if (prefs.getBytesLength(L_KEY[m]) == sizeof(c)) { prefs.getBytes(L_KEY[m], &c, sizeof(c)); if (limPinOk(c.pin)) limCfg[m] = c; }
    limApplyPin(m);
    ctrl[m].limitEnable(limCfg[m].en);
    if (prefs.getBytesLength(H_KEY[m]) == sizeof(HomeCfg)) prefs.getBytes(H_KEY[m], &homeCfg[m], sizeof(HomeCfg));
    ctrl[m].setSpan(homeCfg[m].span, homeCfg[m].valid);
    Serial.printf("Công tắc hành trình động cơ %d: GPIO %d, %s\n", m + 1, limCfg[m].pin, limCfg[m].en ? "BẬT" : "tắt (bật trên web)");
  }
  ctrlMutex = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(controlTask, "ctrl", 4096, nullptr, configMAX_PRIORITIES - 2, nullptr, 1);
  delay(50);
  for (int m = 0; m < MOTOR_N; m++)                // tự về gốc (tìm công tắc MIN) khi bật nguồn
    if (limCfg[m].en && homeCfg[m].autoHome && homeCfg[m].valid) {
      LOCK(); bool ok = ctrl[m].startHome(false); UNLOCK();
      Serial.printf("Động cơ %d: tự về gốc %s\n", m + 1, ok ? "..." : "không chạy được");
    }

  // Bám sáng LDR
  ldrBegin();
  uint8_t mask = 0;
  for (int i = 0; i < LDR_N; i++) if (ldrPin(i) >= 0) mask |= 1 << i;
  Serial.printf("LDR 1..4: GPIO %d, %d, %d, %d (-1 = chưa gắn)\n", ldrPin(0), ldrPin(1), ldrPin(2), ldrPin(3));
  for (int m = 0; m < MOTOR_N; m++) {
    TrackParams tp = loadTrack(m);
    LOCK();
    trk[m].begin(tp, mask);
    if (tp.autoStart) trk[m].setEnabled(true, ctrl[m]);
    UNLOCK();
    Serial.printf("Bám sáng trục %d (động cơ %d): LDR %d vs LDR %d, %s\n", m + 1, m + 1, tp.chA + 1, tp.chB + 1,
                  tp.autoStart ? "tự bật" : "tắt (bật trên web)");
  }
  xTaskCreatePinnedToCore(ldrTask, "ldr", 4096, nullptr, 2, nullptr, 1);

  const uint32_t dir = prefs.getUInt(DIR_KEY, INA_INV_DEFAULT ? 0xFFFF : 0);
  inaSetInvMask(dir & 0xFFFF);
  dirMan = dir >> 16;
  for (int d = 0; d < inaDevCount(); d++) {            // điện trở đo đã chỉnh theo VOM trên web
    const String k = String(SH_KEY) + inaDevAddr(d);
    if (prefs.isKey(k.c_str())) inaSetShunt(d, prefs.getFloat(k.c_str(), 0));
  }
  int nIna = inaBegin(i2cPinFree);
  for (int m = 0; m < MOTOR_N; m++) limApplyPin(m);
  Serial.printf("I2C: SDA = GPIO%d, SCL = GPIO%d%s\n", inaSda(), inaScl(),
                inaSda() != INA_SDA_PIN || inaScl() != INA_SCL_PIN ? " (tự dò, khác config.h)" : "");
  uint8_t inaMap[INA_MAX];
  if (inaLoadMap(inaMap)) inaAssign(inaMap);   // cách gán đã đổi trên web
  for (int c = 0; c < inaCount(); c++) {
    const int t = inaDevType(inaDevOf(c));
    Serial.printf("INA %s (0x%02X): %s\n", inaName(c), inaDevAddr(inaDevOf(c)),
                  t == 226 ? "INA226 OK" : t == 219 ? "INA219 OK" : "không thấy (vẫn dò lại mỗi 2 giây)");
  }
  if (nIna == 0) Serial.println("INA: KHÔNG thấy con nào trên I2C -> kiểm tra dây SDA 26 / SCL 25, VCC, GND, cầu hàn địa chỉ");
  for (int c = 0; c < inaCount(); c++) if (!strcmp(inaKey(c), "pin")) pvCh = c;
  const float k0 = prefs.getFloat("luxk", LUX_PER_WM2), w0 = prefs.getFloat("pvwp", PV_WP);
  if (k0 >= 20.f && k0 <= 500.f) luxK = k0;
  if (w0 >= 1.f && w0 <= 2000.f) pvWp = w0;
  xTaskCreatePinnedToCore(inaTask, "ina", 4096, nullptr, 1, nullptr, 0);

  if (DHT_PIN >= 0) {
    dhtBegin(DHT_PIN);
    xTaskCreatePinnedToCore(dhtTask, "dht", 3072, nullptr, 1, nullptr, 0);   // PHẢI ở core 0 (xem dht.cpp)
    Serial.printf("DHT22: GPIO %d (đọc mỗi %d ms, xem /ina hoặc giao diện chính)\n", DHT_PIN, DHT_PERIOD_MS);
  }

  wifiBegin();
  cloudBegin();
  for (const Route& r : ROUTES) server.on(r.path, r.fn);   // cùng bảng đường dẫn cho WiFi và USB
  wifiRoutes(server);
  cloudRoutes(server);
  otaRoutes(server, otaStop, otaFail);
  server.onNotFound([] { server.send(404, "text/plain", "404"); });
  server.begin();
}

void loop() {
  server.handleClient();
  wifiLoop();
  cloudLoop(handleCloudRequest);
  cloudTick();
  otaLoop();
  handleSerial();
  if (dirSave) { dirSave = false; dirStore(); }

  static uint32_t lastPrint = 0;
  static char rep[320];
  CtrlStatus st[MOTOR_N];
  TrackStatus ts[MOTOR_N];
  for (int m = 0; m < MOTOR_N; m++) {
    LOCK();
    bool save = ctrl[m].takeSaveRequest();
    bool hsave = ctrl[m].takeHomeSave();
    float hspan = ctrl[m].span();
    CtrlParams p = ctrl[m].params();
    st[m] = ctrl[m].status();
    ts[m] = trk[m].status();
    if (save) strlcpy(rep, ctrl[m].tuneReport(), sizeof(rep));
    UNLOCK();
    if (hsave) {
      homeCfg[m].span = hspan; homeCfg[m].valid = 1;
      prefs.putBytes(H_KEY[m], &homeCfg[m], sizeof(HomeCfg));
      Serial.printf("Động cơ %d: đã lưu khoảng 2 công tắc = %.2f°\n", m + 1, hspan);
    }
    if (save) {
      saveParams(m, p);
      Serial.printf("Động cơ %d: %s\n", m + 1, rep);
    }
  }
  // In trạng thái ra Serial 5 lần/giây (định dạng Teleplot/Serial Plotter được)
  if (millis() - lastPrint > 200 && millis() - usbLast > 3000) {   // đang dùng trang USB -> không in Teleplot
    lastPrint = millis();
    Serial.printf(">target:%.2f\n>pos:%.2f\n>ldrDiff:%.0f\n", st[0].target, st[0].pos, ts[0].diff);
    Serial.printf(">target2:%.2f\n>pos2:%.2f\n>ldrDiff2:%.0f\n", st[1].target, st[1].pos, ts[1].diff);
    if (inaOk) Serial.printf(">dong_mA:%.1f\n>ap_V:%.2f\n", (float)inaMA, (float)inaV);
    for (int c = 1; c < inaCount(); c++) {
      const int d = inaDevOf(c);
      if (inaDOk[d]) Serial.printf(">%s_mA:%.1f\n>%s_V:%.2f\n", inaKey(c), (float)inaDMA[d], inaKey(c), (float)inaDV[d]);
    }
    if (dhtOk) Serial.printf(">nhiet_do_C:%.1f\n>do_am_kk:%.1f\n", (float)dhtT, (float)dhtH);
    if (luxOk) Serial.printf(">lux:%.0f\n>buc_xa_Wm2:%.0f\n", (float)luxV, (float)luxG);
  }
  delay(1);
}
