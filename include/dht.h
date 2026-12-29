#pragma once
// ---- DHT22 (AM2302): nhiệt độ + độ ẩm không khí, 1 dây, không cần thư viện ----
void dhtBegin(int pin);
bool dhtRead(float& tempC, float& humPct);   // false nếu không thấy cảm biến / sai checksum. Gọi cách nhau >= 2 s
