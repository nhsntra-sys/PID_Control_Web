#include <Arduino.h>
#include "dht.h"
#include "driver/gpio.h"

// Giao thức DHT22: ESP kéo LOW >= 1 ms rồi thả -> cảm biến trả LOW 80 µs, HIGH 80 µs, rồi 40 bit.
// Mỗi bit: LOW ~50 µs + HIGH 26–28 µs (bit 0) hoặc ~70 µs (bit 1). 5 byte: ẩm(2) nhiệt(2) checksum(1).
// Phần đọc 40 bit (~5 ms) chạy trong vùng khoá ngắt của CORE 0 (task gọi hàm này phải ghim ở core 0).
// Encoder + vòng điều khiển ở core 1 nên không bị ảnh hưởng.
static int pin = -1;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

void dhtBegin(int p) {
  pin = p;
  if (pin >= 0) pinMode(pin, INPUT_PULLUP);   // cấu hình 1 lần (bật pull-up). Sau đó chỉ bật/tắt ngõ ra bằng thanh ghi
}

// Chờ chân về mức 'level', trả về số µs đã chờ, -1 nếu quá 'maxUs'
static inline int32_t waitLevel(int level, uint32_t maxUs) {
  uint32_t t0 = micros();
  while (gpio_get_level((gpio_num_t)pin) != level) {
    if (micros() - t0 > maxUs) return -1;
  }
  return micros() - t0;
}

bool dhtRead(float& tempC, float& humPct) {
  if (pin < 0) return false;
  uint8_t d[5] = {0};
  // Dùng gpio_set_direction / gpio_set_level (chỉ ghi thanh ghi, không in log) vì phải chạy được trong vùng khoá ngắt
  gpio_set_level((gpio_num_t)pin, 0);
  gpio_set_direction((gpio_num_t)pin, GPIO_MODE_OUTPUT);
  delay(2);                        // tín hiệu bắt đầu >= 1 ms
  bool ok = true;
  portENTER_CRITICAL(&mux);
  gpio_set_direction((gpio_num_t)pin, GPIO_MODE_INPUT);   // thả dây, trở kéo lên đưa về HIGH
  if (waitLevel(LOW, 120) < 0 || waitLevel(HIGH, 120) < 0 || waitLevel(LOW, 120) < 0) ok = false;   // phản hồi 80/80 µs
  for (int i = 0; ok && i < 40; i++) {
    if (waitLevel(HIGH, 100) < 0) { ok = false; break; }          // hết phần LOW ~50 µs
    int32_t hi = waitLevel(LOW, 120);                             // đo độ dài phần HIGH
    if (hi < 0) { ok = false; break; }
    d[i / 8] = (d[i / 8] << 1) | (hi > 45 ? 1 : 0);
  }
  portEXIT_CRITICAL(&mux);
  if (!ok) return false;
  if ((uint8_t)(d[0] + d[1] + d[2] + d[3]) != d[4]) return false;   // sai checksum
  humPct = ((d[0] << 8) | d[1]) * 0.1f;
  tempC = (((d[2] & 0x7F) << 8) | d[3]) * 0.1f;
  if (d[2] & 0x80) tempC = -tempC;
  return humPct <= 100.f;
}
