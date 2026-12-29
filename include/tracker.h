#pragma once
// ============================================================================
//  BÁM SÁNG (solar tracking) bằng LDR — LOGIC, không phụ thuộc Arduino
//
//  - Nhận giá trị ADC (0..4095) của 4 LDR, lọc thông thấp cho đỡ nhiễu.
//  - So sánh 2 kênh được chọn: chênh lệch d = A − B.
//  - |d| > "ngưỡng bắt đầu"  -> dời góc đích của motor từ từ (tốc độ °/s) về 1 phía.
//    |d| < "ngưỡng dừng"     -> dừng, PID giữ yên vị trí.
//    (2 ngưỡng khác nhau = vùng trễ, để motor không bật/tắt liên tục khi d dao động quanh ngưỡng)
//  - Hướng quay chỉnh được trên web (đảo chiều), có giới hạn góc min/max để khỏi xoắn dây.
//  - Motor vẫn do bộ PID (controller) điều khiển vị trí -> đứng yên chắc chắn khi đã cân bằng.
// ============================================================================
#include <stdint.h>
#include "controller.h"

#ifndef LDR_N
#define LDR_N 4
#endif

struct TrackParams {
  uint8_t chA = 0, chB = 1;     // 2 kênh đem so sánh (0..3 = LDR 1..4)
  float thStart = 300.f;        // |A−B| vượt mức này -> bắt đầu quay (đơn vị ADC 0..4095)
  float thStop = 150.f;         // |A−B| xuống dưới mức này -> dừng
  float speed = 10.f;           // tốc độ bám (°/s)
  bool invert = false;          // false: A > B -> quay chiều + (góc tăng). true: ngược lại
  bool useLimits = true;        // bật giới hạn góc
  float minDeg = -180.f, maxDeg = 180.f;
  float filterMs = 200.f;       // hằng số thời gian lọc nhiễu LDR (ms). 0 = không lọc
  bool autoStart = false;       // tự bật bám sáng khi cấp nguồn
};

enum class TrackState : uint8_t { OFF = 0, BALANCED = 1, MOVING = 2, LIMIT = 3, WAITING = 4 };

struct TrackStatus {
  bool on;
  TrackState state;
  float v[LDR_N];               // giá trị LDR đã lọc (-1 = kênh chưa gắn)
  float diff;                   // A − B (đã lọc)
  int8_t move;                  // hướng motor đang quay: -1, 0, +1 (theo góc)
  const char* msg;
};

class Tracker {
public:
  // validMask: bit i = 1 nếu kênh i có gắn chân
  void begin(const TrackParams& p, uint8_t validMask);

  // Gọi đều đặn (vd 50 Hz). raw[i] = ADC mới, -1 = kênh chưa gắn. Gọi trong khoá cùng controller.
  void update(const float raw[LDR_N], float dt, Controller& c);

  bool setEnabled(bool on, Controller& c);   // false nếu không bật được (xem status().msg)
  void setParams(const TrackParams& p);
  const TrackParams& params() const { return p_; }
  TrackStatus status() const;
  uint8_t validMask() const { return mask_; }

private:
  bool pairOk() const;
  TrackParams p_;
  uint8_t mask_ = 0;
  float v_[LDR_N] = {0};
  bool primed_ = false;
  bool on_ = false;
  int8_t dir_ = 0;              // dấu của (A−B) đang được xử lý: -1/0/+1
  int8_t move_ = 0;
  TrackState st_ = TrackState::OFF;
  const char* msg_ = "Bám sáng đang tắt";
};
