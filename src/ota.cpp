#include "ota.h"
#include <Update.h>
#include <esp_ota_ops.h>
#if __has_include("ota_secret.h")
#include "ota_secret.h"      // #define OTA_PASS "..."  (NAP_CODE.bat tự tạo, không chia sẻ file này)
#endif

static const uint32_t OTA_CONFIRM_MS = 10000;

static WebServer* srv = nullptr;
static void (*cbStart)() = nullptr;
static void (*cbFail)() = nullptr;
static bool authed = false, started = false, done = false;
static bool confirmed = false;
static char err[96] = "";

// Arduino mặc định chốt bản mới ngay khi khởi động. Trả true = để otaLoop() chốt sau.
extern "C" bool verifyRollbackLater() { return true; }   // ghi đè hàm weak trong esp32-hal-misc.c

void otaLoop() {
  if (confirmed || millis() < OTA_CONFIRM_MS) return;
  esp_ota_mark_app_valid_cancel_rollback();
  confirmed = true;
}

static void handleInfo() {
  const uint8_t* s = esp_ota_get_app_description()->app_elf_sha256;
  char b[96];
  int n = snprintf(b, sizeof(b), "{\"ota\":1,\"sha\":\"");
  for (int i = 0; i < 8; i++) n += snprintf(b + n, sizeof(b) - n, "%02x", s[i]);
  snprintf(b + n, sizeof(b) - n, "\",\"up\":%lu,\"ok\":%d}", (unsigned long)(millis() / 1000), confirmed ? 1 : 0);
  srv->send(200, "application/json", b);
}

#ifdef OTA_PASS
static bool login() { return srv->authenticate("admin", OTA_PASS); }

static void fail(const char* why) {
  snprintf(err, sizeof(err), "%s", why);
  Serial.printf("[OTA] LỖI: %s\n", err);
  if (!started) return;
  started = false;
  Update.abort();
  if (cbFail) cbFail();
}

// Nhận từng khúc file. Chưa đăng nhập đúng thì bỏ qua toàn bộ dữ liệu.
static void onData() {
  HTTPRaw& r = srv->raw();
  switch (r.status) {
    case RAW_START: {
      started = done = false;
      err[0] = 0;
      authed = login();
      if (!authed) return;
      int size = srv->clientContentLength();
      String md5 = srv->header("X-MD5");
      if (size <= 0 || md5.length() != 32) { fail("thiếu kích thước hoặc MD5"); return; }
      Serial.printf("[OTA] Bắt đầu nạp %d byte -> dừng động cơ + bơm\n", size);
      started = true;
      if (cbStart) cbStart();
      if (!Update.begin(size)) { fail(Update.errorString()); return; }
      Update.setMD5(md5.c_str());
      break;
    }
    case RAW_WRITE:
      if (started && Update.write(r.buf, r.currentSize) != r.currentSize) fail(Update.errorString());
      break;
    case RAW_END:
      if (!started) return;
      if (Update.end()) done = true;
      else fail(Update.errorString());
      break;
    case RAW_ABORTED:
      fail("mất kết nối giữa chừng");
      break;
  }
}

static void onDone() {
  if (!authed) { srv->requestAuthentication(DIGEST_AUTH, "ota"); return; }
  authed = false;
  if (!done) { srv->send(500, "text/plain", err); return; }
  srv->send(200, "text/plain", "OK");
  Serial.println("[OTA] Nạp xong, khởi động lại");
  delay(500);
  ESP.restart();
}

static void handleLogin() {
  if (login()) srv->send(200, "text/plain", "OK");
  else srv->requestAuthentication(DIGEST_AUTH, "ota");
}
#endif

void otaRoutes(WebServer& server, void (*onStart)(), void (*onFail)()) {
  srv = &server;
  cbStart = onStart;
  cbFail = onFail;
#ifdef OTA_PASS
  static const char* keys[] = {"X-MD5"};
  server.collectHeaders(keys, 1);
  server.on("/otainfo", HTTP_GET, handleInfo);
  server.on("/ota", HTTP_GET, handleLogin);
  server.on("/ota", HTTP_POST, onDone, onData);
#else
  Serial.println("[OTA] Chưa có include/ota_secret.h -> tắt nạp qua WiFi (chạy NAP_CODE.bat để tạo)");
#endif
}
