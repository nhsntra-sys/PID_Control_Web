#include "cloud.h"
#include <WiFi.h>
#include <Preferences.h>
#include <mqtt_client.h>
extern "C" esp_err_t esp_crt_bundle_attach(void* conf);   // bộ CA có sẵn trong ESP-IDF (không include vì trùng tên với WiFiClientSecure)
#include <esp_ota_ops.h>
#include "webpage_cloud.h"

static const uint32_t HEAP_MIN = 75000;      // TLS cần ~45 KB, chừa lại cho web. Thiếu RAM -> không nối, báo trên trang /cloud
static const uint32_t BLOCK_MIN = 20000;     // TLS cần 2 khối liền 16,7 KB

static WebServer* srv = nullptr;
static Preferences cp;
static esp_mqtt_client_handle_t cli = nullptr;
static QueueHandle_t qIn = nullptr, qOut = nullptr;
static volatile bool conn = false;
static char msg[160] = "Chưa bật";
static bool dirty = true;                    // cài đặt vừa đổi -> tạo lại kết nối
static uint32_t tNext = 0;

struct Cfg { bool en = false, ctl = false; String host, user, pass; float lo[2] = {-140, -25}, hi[2] = {140, 25}; };
// Mặc định lấy từ mô phỏng va chạm khung (xoay vướng ở ±146°, nghiêng vướng sớm nhất ở ~29-36°). Kích thước mâm là giả định: phải chỉnh theo khung thật.
static Cfg cfg;
static char uri[140], sha[17];

struct Out { char topic[40]; char* data; const char* flash; int len; bool retain; };

bool cloudCtl() { return cfg.ctl; }
float cloudLo(int m) { return cfg.lo[m & 1]; }
float cloudHi(int m) { return cfg.hi[m & 1]; }

static void push(Out& o) { if (xQueueSend(qOut, &o, 0) != pdTRUE) free(o.data); }   // mạng nghẽn: bỏ câu trả lời, trang sẽ hỏi lại

static void sendStatus() {
  Out o = {"trk/st", (char*)malloc(80), nullptr, 0, true};
  if (!o.data) return;
  o.len = snprintf(o.data, 80, "{\"on\":1,\"ctl\":%d,\"sha\":\"%s\"}", cfg.ctl ? 1 : 0, sha);
  push(o);
}

void cloudReply(const char* cid, uint32_t id, int code, const char* body, size_t len, bool isFlash) {
  Out o = {};
  const size_t n = 48 + (isFlash ? 0 : len);
  o.data = (char*)malloc(n);
  if (!o.data) return;
  snprintf(o.topic, sizeof(o.topic), "trk/r/%s", cid);
  o.len = snprintf(o.data, 48, "%lu %d %lu\n", (unsigned long)id, code, (unsigned long)millis());
  if (!isFlash) { memcpy(o.data + o.len, body, len); o.len += len; }
  push(o);
  if (isFlash) {
    Out b = {};
    snprintf(b.topic, sizeof(b.topic), "trk/b/%s/%lu", cid, (unsigned long)id);
    b.flash = body;
    b.len = len;
    push(b);
  }
}

// Task riêng để gửi: mạng chậm thì chỉ task này chờ, web trong nhà và nút dừng không bị đứng
static void sendTask(void*) {
  Out o;
  for (;;) {
    if (xQueueReceive(qOut, &o, portMAX_DELAY) != pdTRUE) continue;
    esp_mqtt_client_handle_t c = cli;
    if (c && conn) esp_mqtt_client_publish(c, o.topic, o.flash ? o.flash : o.data, o.len, 0, o.retain);
    free(o.data);
  }
}

static bool cidOk(const char* s, int n) {
  if (n < 4 || n > 12) return false;
  for (int i = 0; i < n; i++) if (!isalnum((unsigned char)s[i])) return false;
  return true;
}

static void onEvent(void*, esp_event_base_t, int32_t id, void* data) {
  esp_mqtt_event_handle_t e = (esp_mqtt_event_handle_t)data;
  switch (id) {
    case MQTT_EVENT_CONNECTED:
      esp_mqtt_client_subscribe(e->client, "trk/q/+", 0);
      esp_mqtt_client_subscribe(e->client, "trk/c/+", 0);
      conn = true;
      snprintf(msg, sizeof(msg), "Đã nối máy chủ, xem được từ xa");
      sendStatus();
      break;
    case MQTT_EVENT_DISCONNECTED:
      if (conn) snprintf(msg, sizeof(msg), "Mất kết nối máy chủ, tự nối lại sau vài giây");
      conn = false;
      break;
    case MQTT_EVENT_DATA: {                 // yêu cầu luôn ngắn hơn bộ đệm; khúc lẻ hoặc dài bất thường thì bỏ
      if (e->current_data_offset || e->data_len != e->total_data_len || e->retain) break;
      if (e->topic_len < 7 || strncmp(e->topic, "trk/", 4)) break;
      CloudReq r;
      const int cn = e->topic_len - 6;
      if (!cidOk(e->topic + 6, cn) || e->data_len <= 0 || e->data_len >= (int)sizeof(r.line)) break;
      memcpy(r.cid, e->topic + 6, cn);
      r.cid[cn] = 0;
      r.ctl = e->topic[4] == 'c';
      memcpy(r.line, e->data, e->data_len);
      r.line[e->data_len] = 0;
      xQueueSend(qIn, &r, 0);
      break;
    }
    case MQTT_EVENT_ERROR:
      if (e->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED)
        snprintf(msg, sizeof(msg), "Máy chủ từ chối: sai tên đăng nhập hoặc mật khẩu (mã %d)", (int)e->error_handle->connect_return_code);
      else
        snprintf(msg, sizeof(msg), "Không nối được máy chủ: sai địa chỉ, mạng nhà mất Internet hoặc bị chặn (TLS 0x%x)", (int)e->error_handle->esp_tls_last_esp_err);
      break;
    default: break;
  }
}

static void stopClient() {
  if (!cli) return;
  esp_mqtt_client_handle_t c = cli;
  if (conn) esp_mqtt_client_publish(c, "trk/st", "{\"on\":0}", 0, 0, 1);   // tắt có chủ ý thì máy chủ không tự báo thay
  conn = false;
  esp_mqtt_client_stop(c);
  cli = nullptr;
  vTaskDelay(pdMS_TO_TICKS(50));             // sendTask có thể vừa cầm con trỏ cũ
  esp_mqtt_client_destroy(c);
}

static void startClient() {
  const uint32_t fr = ESP.getFreeHeap(), bl = ESP.getMaxAllocHeap();
  if (fr < HEAP_MIN || bl < BLOCK_MIN) {
    snprintf(msg, sizeof(msg), "Không đủ RAM để nối (còn %lu KB, khối lớn nhất %lu KB), thử lại sau 30 giây", (unsigned long)fr / 1024, (unsigned long)bl / 1024);
    tNext = millis() + 30000;
    return;
  }
  snprintf(uri, sizeof(uri), "mqtts://%s:8883", cfg.host.c_str());
  esp_mqtt_client_config_t c = {};
  c.uri = uri;
  c.username = cfg.user.c_str();
  c.password = cfg.pass.c_str();
  c.crt_bundle_attach = esp_crt_bundle_attach;   // kiểm tra chứng chỉ máy chủ bằng bộ CA có sẵn
  c.keepalive = 20;
  c.buffer_size = 1024;
  c.out_buffer_size = 2048;
  c.task_stack = 6144;
  c.task_prio = 1;
  c.network_timeout_ms = 8000;
  c.reconnect_timeout_ms = 8000;
  c.lwt_topic = "trk/st";
  c.lwt_msg = "{\"on\":0}";
  c.lwt_retain = 1;
  cli = esp_mqtt_client_init(&c);
  if (!cli) { snprintf(msg, sizeof(msg), "Không tạo được kết nối, thử lại sau 30 giây"); tNext = millis() + 30000; return; }
  esp_mqtt_client_register_event(cli, (esp_mqtt_event_id_t)ESP_EVENT_ANY_ID, onEvent, nullptr);
  snprintf(msg, sizeof(msg), "Đang nối máy chủ...");
  esp_mqtt_client_start(cli);
}

void cloudBegin() {
  const uint8_t* s = esp_ota_get_app_description()->app_elf_sha256;
  for (int i = 0; i < 8; i++) snprintf(sha + i * 2, 3, "%02x", s[i]);
  cp.begin("cloud", false);
  cfg.en = cp.getBool("en", false);
  cfg.ctl = cp.getBool("ctl", false);
  cfg.host = cp.getString("host", "");
  cfg.user = cp.getString("user", "");
  cfg.pass = cp.getString("pass", "");
  float v[4];
  if (cp.getBytesLength("lim") == sizeof(v)) { cp.getBytes("lim", v, sizeof(v)); cfg.lo[0] = v[0]; cfg.hi[0] = v[1]; cfg.lo[1] = v[2]; cfg.hi[1] = v[3]; }
  qIn = xQueueCreate(6, sizeof(CloudReq));
  qOut = xQueueCreate(8, sizeof(Out));
  xTaskCreatePinnedToCore(sendTask, "cloudtx", 6144, nullptr, 1, nullptr, 0);
}

void cloudLoop(void (*onReq)(const CloudReq&)) {
  if (dirty) {
    dirty = false;
    stopClient();
    tNext = millis();
    if (!cfg.en) snprintf(msg, sizeof(msg), "Đang tắt");
    else snprintf(msg, sizeof(msg), "Chờ ESP32 vào WiFi nhà");
  }
  if (cfg.en && !cli && WiFi.status() == WL_CONNECTED && (int32_t)(millis() - tNext) >= 0) startClient();
  CloudReq r;
  if (xQueueReceive(qIn, &r, 0) == pdTRUE) onReq(r);
}

// ------------------------- Trang /cloud (chỉ trong mạng nhà) -------------------------
static void jesc(String& o, const String& s) {
  for (size_t i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (c == '"' || c == '\\') o += '\\';
    if ((unsigned char)c >= 0x20) o += c;
  }
}

static void handleStatus() {
  String o = "{\"en\":";
  o += cfg.en; o += ",\"ctl\":"; o += cfg.ctl; o += ",\"conn\":"; o += conn ? 1 : 0;
  o += ",\"host\":\""; jesc(o, cfg.host);
  o += "\",\"user\":\""; jesc(o, cfg.user);
  o += "\",\"pw\":"; o += cfg.pass.length() ? 1 : 0;      // không bao giờ gửi mật khẩu ra ngoài
  o += ",\"lim\":["; o += cfg.lo[0]; o += ','; o += cfg.hi[0]; o += ','; o += cfg.lo[1]; o += ','; o += cfg.hi[1];
  o += "],\"ram\":"; o += ESP.getFreeHeap() / 1024;
  o += ",\"msg\":\""; jesc(o, msg); o += "\"}";
  srv->send(200, "application/json", o);
}

static void bad(const char* why) { String o = "{\"err\":\""; o += why; o += "\"}"; srv->send(400, "application/json", o); }

static void handleSet() {
  if (srv->hasArg("host")) {                 // thẻ "Kết nối"
    String h = srv->arg("host"), u = srv->arg("user"), p = srv->arg("pass");
    h.trim(); u.trim();
    const bool en = srv->arg("en") == "1";
    if (h.length() > 100 || u.length() > 64 || p.length() > 64) { bad("Nội dung quá dài"); return; }
    for (size_t i = 0; i < h.length(); i++) if (!isalnum((unsigned char)h[i]) && h[i] != '.' && h[i] != '-') { bad("Địa chỉ máy chủ chỉ gồm chữ, số, dấu chấm, dấu gạch (không có mqtt:// và :8883)"); return; }
    if (en && (!h.length() || !u.length() || (!p.length() && !cfg.pass.length()))) { bad("Điền đủ địa chỉ, tên đăng nhập và mật khẩu"); return; }
    cfg.host = h; cfg.user = u; cfg.en = en;
    if (p.length()) { cfg.pass = p; cp.putString("pass", p); }
    cp.putString("host", h); cp.putString("user", u); cp.putBool("en", en);
    dirty = true;
  }
  if (srv->hasArg("ctl")) {                  // thẻ "Điều khiển từ xa"
    float v[4];
    const char* k[4] = {"lo0", "hi0", "lo1", "hi1"};
    for (int i = 0; i < 4; i++) {
      String a = srv->arg(k[i]);
      char* e;
      v[i] = strtof(a.c_str(), &e);
      if (!a.length() || *e || !(fabsf(v[i]) <= 360.f)) { bad("Góc giới hạn phải là số từ -360 đến 360"); return; }
    }
    if (v[0] >= v[1] || v[2] >= v[3]) { bad("Góc nhỏ nhất phải bé hơn góc lớn nhất"); return; }
    cfg.lo[0] = v[0]; cfg.hi[0] = v[1]; cfg.lo[1] = v[2]; cfg.hi[1] = v[3];
    cfg.ctl = srv->arg("ctl") == "1";
    cp.putBytes("lim", v, sizeof(v));
    cp.putBool("ctl", cfg.ctl);
    if (conn) sendStatus();
  }
  handleStatus();
}

void cloudRoutes(WebServer& server) {
  srv = &server;
  server.on("/cloud", HTTP_GET, [] { srv->send_P(200, "text/html", CLOUD_HTML); });
  server.on("/cloudstatus", HTTP_GET, handleStatus);
  server.on("/cloudset", HTTP_POST, handleSet);
}
