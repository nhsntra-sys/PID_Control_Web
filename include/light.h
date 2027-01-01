#pragma once
#include <stdint.h>
// ---- Cảm biến ánh sáng DFRobot SEN0540 (LTR390), đọc lux qua I2C, chung bus với các INA ----
// Chỉ gọi trong inaTask để không tranh bus I2C.
bool lightBegin();                      // dò + cài đặt cảm biến. false = không thấy
bool lightRead(float& lux, bool& sat);  // độ rọi (lux); sat = true khi cảm biến chạm trần đo (~157.000 lux)
bool lightConfig();                     // ghi lại cài đặt (phòng khi cảm biến bị mất nguồn chớp nhoáng rồi về mặc định)
