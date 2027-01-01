#pragma once
// ============================================================================
//  LỌC LỆNH TỪ XA — KHÔNG phụ thuộc Arduino (thử được trên PC: sim/test_remote_gate.cpp)
//
//  Yêu cầu qua mạng ngoài chỉ được đi qua nếu nằm trong danh sách dưới đây, còn lại bị từ chối:
//   READ : xem số liệu, xem trang
//   STOP : dừng động cơ, tắt bám sáng, tắt bơm  -> luôn cho phép với tài khoản điều khiển, kể cả khi "điều khiển từ xa" đang tắt
//   CTRL : đặt góc, nhích góc, bật bám sáng, bật bơm -> chỉ khi đã bật "điều khiển từ xa" trên trang /cloud ở mạng nhà
//   DENY : Auto-tune, chạy tay PWM, dò xung, đặt lại 0°, đổi thông số, WiFi, nạp code... chỉ làm được ở mạng nhà
// ============================================================================
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum class RemoteAccess : unsigned char { DENY = 0, READ = 1, STOP = 2, CTRL = 3 };

// key[i], val[i]: tham số trên đường dẫn. Mọi tham số lạ đều bị từ chối.
inline RemoteAccess remoteAccess(const char* path, const char* const* key, const char* const* val, int n) {
  static const char* const RD[] = {"/", "/ldr", "/pump", "/data", "/ina", "/pins", "/params", "/ldrdata", "/ldrparams", "/pumpdata"};
  for (const char* p : RD) if (!strcmp(path, p)) return RemoteAccess::READ;
  if (!strcmp(path, "/estop")) return RemoteAccess::STOP;
  const char* what = !strcmp(path, "/cmd") ? "cmd" : !strcmp(path, "/ldrcmd") ? "track" : !strcmp(path, "/pumpcmd") ? "on" : nullptr;
  if (!what) return RemoteAccess::DENY;
  const bool isCmd = !strcmp(path, "/cmd");
  RemoteAccess r = RemoteAccess::DENY;
  int acts = 0;
  for (int i = 0; i < n; i++) {
    const char *k = key[i], *v = val[i];
    if (!strcmp(k, "m")) { if (strcmp(v, "0") && strcmp(v, "1")) return RemoteAccess::DENY; continue; }
    if (!strcmp(path, "/ldrcmd") && !strcmp(k, "all")) continue;
    acts++;
    if (isCmd && !strcmp(k, "stop")) r = RemoteAccess::STOP;
    else if (isCmd && (!strcmp(k, "target") || !strcmp(k, "jog"))) r = RemoteAccess::CTRL;
    else if (!isCmd && !strcmp(k, what)) {
      if (!strcmp(v, "0")) r = RemoteAccess::STOP;
      else if (!strcmp(v, "1")) r = RemoteAccess::CTRL;
      else return RemoteAccess::DENY;
    } else return RemoteAccess::DENY;
  }
  return acts == 1 ? r : RemoteAccess::DENY;   // mỗi yêu cầu đúng 1 việc
}

// Đọc số góc; false nếu không phải một con số trọn vẹn (chữ, nan, inf, thừa ký tự)
inline bool remoteAngle(const char* s, float& out) {
  char* e = nullptr;
  const float v = strtof(s, &e);
  if (e == s || *e || !isfinite(v)) return false;
  out = v;
  return true;
}

// Lệnh ghi kèm đồng hồ ESP32 (ms) lúc bấm. Lệch quá maxMs -> lệnh cũ bị kẹt trên mạng, không chạy nữa. Tính đúng cả khi millis() tràn số.
inline bool remoteFresh(unsigned int nowMs, unsigned int sentMs, int maxMs) {
  const int d = (int)(nowMs - sentMs);
  return d > -maxMs && d < maxMs;
}
