#pragma once
#include <stdint.h>
// ---- Cảm biến dòng INA219 / INA226 (I2C), nhiều con chung bus SDA/SCL, khai báo trong INA_LIST (config.h) ----
// Kênh = DÒNG CẦN ĐO, theo thứ tự trong INA_LIST: kênh 0 = động cơ, rồi tấm pin, ắc quy, bơm.
// Con INA nào (địa chỉ nào) phục vụ kênh nào thì đổi được lúc đang chạy bằng inaAssign() (web: Nâng cao -> Gán cảm biến INA).
// Chỉ gọi các hàm đọc từ 1 task (inaTask) để không tranh bus I2C.
#define INA_MAX 4
int  inaBegin();                                   // dò mọi địa chỉ trong INA_LIST, trả về số con tìm thấy
int  inaCount();                                   // số kênh khai báo trong INA_LIST
bool inaFound(int ch);                             // kênh này có cảm biến không
int  inaType(int ch);                              // 219, 226 hoặc 0 (không thấy)
uint8_t inaAddr(int ch);
const char* inaName(int ch);                       // tên hiện trên web, vd "Tấm pin"
const char* inaKey(int ch);                        // khoá ngắn, vd "pin"
uint8_t inaDevAddr(int d);                         // địa chỉ của con thứ d trong INA_LIST
int  inaDevOf(int ch);                             // kênh ch đang dùng con thứ mấy
void inaAssign(const uint8_t* devOfCh);            // đổi con INA cho từng kênh (có ghi I2C -> chỉ gọi trong inaTask hoặc setup)
bool inaReadCh(int ch, float& mA, float& volt);    // dòng (mA) + áp bus (V); false nếu đọc lỗi
bool inaReadCurrentCh(int ch, float& mA);          // chỉ đọc dòng (nhanh)
// Tên cũ = kênh 0 (động cơ)
inline bool inaRead(float& mA, float& volt) { return inaReadCh(0, mA, volt); }
inline bool inaReadCurrent(float& mA) { return inaReadCurrentCh(0, mA); }
