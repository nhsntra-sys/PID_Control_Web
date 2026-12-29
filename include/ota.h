#pragma once
// ============================================================================
//  NẠP CODE QUA WIFI (OTA) — dùng chung với NAP_CODE.bat / tools/nap_code.py trên máy tính
//
//  GET  /otainfo : {"ota":1,"sha":"<mã bản đang chạy>","up":<giây>,"ok":0|1}   (không cần mật khẩu)
//  GET  /ota     : đăng nhập (HTTP Digest, tên "admin", mật khẩu OTA_PASS trong include/ota_secret.h)
//  POST /ota     : thân = nguyên file firmware.bin, header X-MD5 = MD5 của file
//
//  Bắt đầu nạp -> gọi onStart() để dừng động cơ + bơm. Nạp lỗi giữa chừng -> gọi onFail(), code cũ vẫn chạy tiếp.
//  Bản mới chạy ổn 10 s mới được "chốt"; nếu nó treo / khởi động lại trước đó, ESP32 tự quay về bản cũ.
// ============================================================================
#include <WebServer.h>

void otaRoutes(WebServer& server, void (*onStart)(), void (*onFail)());
void otaLoop();     // gọi liên tục trong loop(): chốt bản mới sau 10 s chạy ổn
