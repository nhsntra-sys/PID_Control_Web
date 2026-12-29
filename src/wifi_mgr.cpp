#include "wifi_mgr.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "config.h"
#include "webpage_wifi.h"

enum WState : uint8_t { WS_NONE = 0, WS_CONNECTING = 1, WS_OK = 2, WS_WAIT = 3 };

static const uint32_t CONNECT_TIMEOUT_MS = 15000;   // quá 15 s chưa vào được -> coi là lỗi
static const uint32_t RETRY_MS = 30000;             // lỗi thì 30 s sau thử lại (lúc thử, WiFi PID-Motor có thể chậm 1-2 s)
static const uint32_t RETRY_LOST_MS = 3000;         // đang dùng mà rớt mạng -> 3 s sau thử lại

static WebServer* srv = nullptr;
static Preferences wp;
static WState wst = WS_NONE;
static String sSsid, sPass;
static uint32_t tStart = 0, tRetry = 0;
static volatile uint8_t lastReason = 0;
static char wmsg[160] = "Chưa cài mạng WiFi — chọn mạng bên dưới";
static bool scanning = false, scanFail = false;
static char scanJson[2600] = "[]";
static char jb[3200];

// ------------------------------------------------------------------
static void jsonEsc(char* dst, size_t n, const char* s) {
  size_t j = 0;
  for (; *s && j + 7 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') { dst[j++] = '\\'; dst[j++] = c; }
    else if (c < 0x20) j += snprintf(dst + j, n - j, "\\u%04x", c);
    else dst[j++] = c;
  }
  dst[j] = 0;
}

static void onStaDisconnected(WiFiEvent_t, WiFiEventInfo_t info) {
  lastReason = info.wifi_sta_disconnected.reason;
}

static const char* reasonText(uint8_t r) {
  switch (r) {
    case WIFI_REASON_NO_AP_FOUND:
      return "không tìm thấy mạng (sai tên, ở xa, hoặc mạng 5 GHz — ESP32 chỉ dùng 2.4 GHz)";
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_AUTH_EXPIRE:
      return "sai mật khẩu";
    case WIFI_REASON_ASSOC_FAIL:
      return "router từ chối kết nối (lọc MAC / đủ số thiết bị?)";
    default:
      return "không kết nối được (sóng yếu?)";
  }
}

static void startMdns() {
  MDNS.end();
  if (MDNS.begin(MDNS_NAME)) MDNS.addService("http", "tcp", 80);
}

static void startConnect() {
  if (sSsid.length() == 0) { wst = WS_NONE; return; }
  WiFi.disconnect(false);
  lastReason = 0;
  WiFi.begin(sSsid.c_str(), sPass.c_str());
  wst = WS_CONNECTING;
  tStart = millis();
  snprintf(wmsg, sizeof(wmsg), "Đang vào mạng \"%s\"...", sSsid.c_str());
  Serial.printf("[WiFi] Đang vào mạng \"%s\"...\n", sSsid.c_str());
}

// ------------------------------------------------------------------
void wifiBegin() {
  WiFi.persistent(false);          // tự quản lý lưu mật khẩu, không để SDK ghi flash
  WiFi.setAutoReconnect(false);    // tự quản lý thử lại (tránh dò kênh liên tục làm chập WiFi PID-Motor)
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  WiFi.setSleep(false);            // giảm độ trễ
  WiFi.onEvent(onStaDisconnected, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

  wp.begin("wifi", false);
  if (wp.getUChar("set", 0)) {     // đã lưu từ trang web
    sSsid = wp.getString("ssid", "");
    sPass = wp.getString("pass", "");
  } else {                         // chưa lưu -> dùng giá trị trong config.h (mặc định để trống)
    sSsid = STA_SSID;
    sPass = STA_PASS;
  }
  startMdns();
  Serial.printf("[WiFi] WiFi riêng: \"%s\" (mật khẩu %s) -> http://%s  (cài mạng nhà: http://%s/wifi)\n",
                AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str(), WiFi.softAPIP().toString().c_str());
  if (sSsid.length()) startConnect();
}

void wifiLoop() {
  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last < 250) return;
  last = now;

  wl_status_t s = WiFi.status();
  switch (wst) {
    case WS_CONNECTING:
      if (s == WL_CONNECTED) {
        wst = WS_OK;
        startMdns();
        snprintf(wmsg, sizeof(wmsg), "Đã vào mạng \"%s\"", sSsid.c_str());
        Serial.printf("[WiFi] Đã vào mạng \"%s\". Mở: http://%s  hoặc  http://%s.local\n", sSsid.c_str(),
                      WiFi.localIP().toString().c_str(), MDNS_NAME);
      } else if (now - tStart > CONNECT_TIMEOUT_MS) {
        WiFi.disconnect(false);
        wst = WS_WAIT;
        tRetry = now + RETRY_MS;
        snprintf(wmsg, sizeof(wmsg), "Không vào được \"%s\": %s. Tự thử lại sau %lu s",
                 sSsid.c_str(), reasonText(lastReason), (unsigned long)(RETRY_MS / 1000));
        Serial.printf("[WiFi] %s\n", wmsg);
      }
      break;
    case WS_OK:
      if (s != WL_CONNECTED) {
        wst = WS_WAIT;
        tRetry = now + RETRY_LOST_MS;
        snprintf(wmsg, sizeof(wmsg), "Mất kết nối \"%s\" — đang thử lại", sSsid.c_str());
        Serial.printf("[WiFi] %s\n", wmsg);
      }
      break;
    case WS_WAIT:
      if ((int32_t)(now - tRetry) >= 0 && !scanning) startConnect();
      break;
    default:
      break;
  }
}

// ------------------------------------------------------------------
//  Web
// ------------------------------------------------------------------
static void sendStatus() {
  char ssid[100], msg[340];
  jsonEsc(ssid, sizeof(ssid), sSsid.c_str());
  jsonEsc(msg, sizeof(msg), wmsg);
  bool ok = (wst == WS_OK) && WiFi.status() == WL_CONNECTED;
  snprintf(jb, sizeof(jb),
           "{\"ap\":\"%s\",\"apip\":\"%s\",\"apn\":%d,\"ssid\":\"%s\",\"st\":%d,\"ok\":%d,\"ip\":\"%s\",\"rssi\":%d,"
           "\"mdns\":\"%s\",\"msg\":\"%s\",\"retry\":%ld}",
           AP_SSID, WiFi.softAPIP().toString().c_str(), WiFi.softAPgetStationNum(), ssid, (int)wst, ok ? 1 : 0,
           ok ? WiFi.localIP().toString().c_str() : "", ok ? (int)WiFi.RSSI() : 0, MDNS_NAME, msg,
           wst == WS_WAIT ? (long)((int32_t)(tRetry - millis()) / 1000) : -1L);
  srv->send(200, "application/json", jb);
}

static void buildScanList(int n) {
  // gộp mạng trùng tên (lấy sóng mạnh nhất), sắp xếp sóng mạnh -> yếu, tối đa 25 mạng
  static const int MAXN = 25;
  String names[MAXN];
  int rssi[MAXN];
  bool lock[MAXN];
  int m = 0;
  for (int i = 0; i < n; i++) {
    String nm = WiFi.SSID(i);
    if (nm.length() == 0) continue;
    int r = WiFi.RSSI(i);
    int k = -1;
    for (int j = 0; j < m; j++) if (names[j] == nm) { k = j; break; }
    if (k >= 0) { if (r > rssi[k]) rssi[k] = r; continue; }
    if (m >= MAXN) continue;
    names[m] = nm; rssi[m] = r; lock[m] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN; m++;
  }
  for (int a = 0; a < m; a++)
    for (int b = a + 1; b < m; b++)
      if (rssi[b] > rssi[a]) {
        String t = names[a]; names[a] = names[b]; names[b] = t;
        int r = rssi[a]; rssi[a] = rssi[b]; rssi[b] = r;
        bool l = lock[a]; lock[a] = lock[b]; lock[b] = l;
      }
  int p = snprintf(scanJson, sizeof(scanJson), "[");
  for (int i = 0; i < m && p < (int)sizeof(scanJson) - 120; i++) {
    char e[100];
    jsonEsc(e, sizeof(e), names[i].c_str());
    p += snprintf(scanJson + p, sizeof(scanJson) - p, "%s{\"s\":\"%s\",\"r\":%d,\"l\":%d}", i ? "," : "", e, rssi[i],
                  lock[i] ? 1 : 0);
  }
  snprintf(scanJson + p, sizeof(scanJson) - p, "]");
}

static void handleScan() {
  if (srv->hasArg("start") && !scanning) {
    WiFi.scanDelete();
    int r = WiFi.scanNetworks(true, false);   // quét nền, không chặn web
    scanning = (r == WIFI_SCAN_RUNNING);
    scanFail = !scanning;
  }
  if (scanning) {
    int n = WiFi.scanComplete();
    if (n >= 0) { buildScanList(n); WiFi.scanDelete(); scanning = false; scanFail = false; }
    else if (n == WIFI_SCAN_FAILED) { scanning = false; scanFail = true; }
  }
  snprintf(jb, sizeof(jb), "{\"run\":%d,\"fail\":%d,\"list\":%s}", scanning ? 1 : 0, scanFail ? 1 : 0, scanJson);
  srv->send(200, "application/json", jb);
}

static void handleConnect() {
  String ss = srv->arg("ssid"), pw = srv->arg("pass");
  if (ss.length() == 0 || ss.length() > 32) {
    srv->send(400, "application/json", "{\"err\":\"Tên mạng phải từ 1 đến 32 ký tự\"}");
    return;
  }
  if (pw.length() != 0 && (pw.length() < 8 || pw.length() > 63)) {
    srv->send(400, "application/json", "{\"err\":\"Mật khẩu WiFi phải từ 8 đến 63 ký tự (hoặc để trống nếu mạng không có mật khẩu)\"}");
    return;
  }
  sSsid = ss; sPass = pw;
  wp.putString("ssid", sSsid);
  wp.putString("pass", sPass);
  wp.putUChar("set", 1);
  Serial.printf("[WiFi] Đã lưu mạng \"%s\"\n", sSsid.c_str());
  if (scanning) { WiFi.scanDelete(); scanning = false; }
  startConnect();
  sendStatus();
}

static void handleForget() {
  wp.clear();
  wp.putUChar("set", 1);           // đánh dấu "đã cài là: không dùng mạng nhà" (không quay về config.h)
  sSsid = ""; sPass = "";
  WiFi.disconnect(false);
  wst = WS_NONE;
  snprintf(wmsg, sizeof(wmsg), "Đã quên mạng — chỉ còn WiFi riêng \"%s\"", AP_SSID);
  Serial.println("[WiFi] Đã quên mạng nhà");
  sendStatus();
}

static void handleRetry() {
  startConnect();
  sendStatus();
}

void wifiRoutes(WebServer& server) {
  srv = &server;
  server.on("/wifi", HTTP_GET, [] { srv->send_P(200, "text/html", WIFI_HTML); });
  server.on("/wifistatus", HTTP_GET, sendStatus);
  server.on("/wifiscan", HTTP_GET, handleScan);
  server.on("/wificonnect", HTTP_POST, handleConnect);
  server.on("/wififorget", HTTP_POST, handleForget);
  server.on("/wifiretry", HTTP_POST, handleRetry);
}
