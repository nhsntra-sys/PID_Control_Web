#pragma once
// ============================================================================
//  GIÁM SÁT + ĐIỀU KHIỂN TỪ XA (4G / mạng khác) qua MQTT có mã hoá TLS
//
//  ESP32 vào WiFi nhà rồi TỰ gọi ra máy chủ MQTT (EMQX Serverless, miễn phí), không cần mở cổng router, không cần máy tính bật.
//  Trang docs/index.html (GitHub Pages) đăng nhập vào cùng máy chủ, gửi yêu cầu y như trình duyệt trong nhà gửi cho ESP32:
//     trk/q/<mã máy xem>   yêu cầu XEM              "<id> <đồng hồ> <đường dẫn>?<tham số>"
//     trk/c/<mã máy xem>   yêu cầu ĐIỀU KHIỂN        (muốn có tài khoản chỉ xem: cấm tài khoản đó gửi vào trk/c/#)
//     trk/r/<mã máy xem>   ESP32 trả lời             "<id> <mã HTTP> <đồng hồ>\n<nội dung>"
//     trk/b/<mã máy xem>/<id>  nội dung trang web (gửi thẳng từ flash, không tốn RAM)
//     trk/st               (giữ lại) {"on":1,"ctl":0|1,"sha":"<bản code>"}; mất mạng -> máy chủ tự báo {"on":0}
//  Không ai mở trang từ xa thì ESP32 không gửi số liệu -> tiết kiệm 1 GB/tháng miễn phí.
//
//  Cài đặt ở trang /cloud, CHỈ mở được trong mạng nhà. Tài khoản lưu trong flash ESP32, không nằm trong code.
//  Lọc lệnh: remote_gate.h. Dừng khi mất mạng: cloudTick() trong main.cpp.
// ============================================================================
#include <WebServer.h>

struct CloudReq {
  char cid[16];       // mã máy xem
  bool ctl;           // đến từ kênh điều khiển (trk/c)
  char line[300];     // "<id> <đồng hồ> <đường dẫn>?<tham số>"
};

void cloudBegin();
void cloudRoutes(WebServer& server);                  // /cloud, /cloudstatus, /cloudset
void cloudLoop(void (*onReq)(const CloudReq&));       // gọi liên tục trong loop()
// isFlash = true: body nằm trong flash (trang HTML), gửi riêng qua trk/b
void cloudReply(const char* cid, uint32_t id, int code, const char* body, size_t len, bool isFlash);
bool cloudCtl();                                      // đã bật "điều khiển từ xa"?
float cloudLo(int m);                                 // góc nhỏ nhất / lớn nhất cho phép đặt từ xa
float cloudHi(int m);
