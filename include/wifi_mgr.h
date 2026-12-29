#pragma once
// ============================================================================
//  QUẢN LÝ WIFI — LOGIC (giao diện nằm ở webpage_wifi.h)
//
//  ESP32 chạy đồng thời 2 chế độ (AP + STA):
//   - AP  : luôn phát WiFi riêng "PID-Motor" (192.168.4.1) -> lúc nào cũng vào cài đặt được
//   - STA : vào mạng WiFi nhà/công ty mà bạn chọn trên trang http://192.168.4.1/wifi
//           (tên + mật khẩu lưu vào flash, lần sau tự vào lại)
//  Khi ESP32 đã vào mạng nhà, máy tính chỉ cần dùng mạng nhà (có internet)
//  rồi mở IP của ESP32 (hiện trên trang /wifi và Serial) hoặc http://pidmotor.local
// ============================================================================
#include <WebServer.h>

void wifiBegin();                    // gọi 1 lần trong setup()
void wifiLoop();                     // gọi liên tục trong loop(): tự kết nối lại khi rớt mạng
void wifiRoutes(WebServer& server);  // đăng ký /wifi, /wifistatus, /wifiscan, /wificonnect, /wififorget, /wifiretry
