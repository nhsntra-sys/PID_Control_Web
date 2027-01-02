#pragma once
#include <stdint.h>
// ---- Cảm biến dòng INA219 / INA226 (I2C), nhiều con chung bus SDA/SCL, khai báo trong config.h ----
// KÊNH (ch) = dòng cần đo, theo thứ tự INA_CHANNELS: kênh 0 = tải (đọc nhanh), rồi tấm pin, ắc quy.
// CON (d)   = module INA thật, theo thứ tự INA_DEVICES (mỗi con 1 địa chỉ). Có thể nhiều con hơn số kênh: con thừa là "chưa dùng".
// Con nào đo kênh nào đổi được lúc đang chạy bằng inaAssign() (web: Nâng cao -> Gán cảm biến INA).
// Các hàm có dùng I2C chỉ gọi trong inaTask (hoặc setup, trước khi tạo task) để không tranh bus.
#define INA_MAX 4       // số kênh tối đa
#define INA_DEV_MAX 16  // số con tối đa = mọi địa chỉ 0x40..0x4F
#define INA_SHUNT_MIN 0.001f   // Ω, khoảng hợp lệ của điện trở đo
#define INA_SHUNT_MAX 0.2f
int  inaBegin(bool (*pinFree)(int));               // tự dò chân + mở bus + dò mọi địa chỉ, trả về số con tìm thấy
bool inaFindBus(bool (*pinFree)(int));             // tìm cặp chân SDA/SCL có cảm biến trả lời; false = không thấy (giữ chân mặc định)
int  inaSda();                                     // chân đang dùng
int  inaScl();
int  inaLowPins();                                 // lần dò gần nhất: 1 = chân SDA mặc định bị kéo xuống 0V, 2 = SCL, 3 = cả hai
int  inaRescan();                                  // dò lại các con đang mất / chưa thấy, trả về số con vừa thấy thêm
void inaAssign(const uint8_t* devOfCh);            // đổi con INA cho từng kênh
bool inaAutoMap();                                 // gọi sau mỗi lần inaRescan(): kênh mất con INA thì tự lấy con chưa dùng; true = vừa đổi
bool inaIsAuto(int ch);                            // kênh đang dùng con tự dò, khác con đã gán
uint16_t inaInvMask();                             // các con đang đảo dấu dòng (bit = 4 bit cuối địa chỉ)
void inaSetInvMask(uint16_t m);
bool inaDevInv(int d);
float inaShunt(int d);                             // điện trở đo đang dùng của con d (Ω)
float inaDefShunt(int d);                          // điện trở đo mặc định trong config.h
bool inaSetShunt(int d, float ohm);                // chỉnh điện trở đo (web: chỉnh theo VOM); số vô lý thì từ chối
bool inaReadDev(int d, float& mA, float& volt);    // dòng (mA, có dấu) + áp bus (V); lỗi nhiều lần liền thì coi như mất con đó

int  inaCount();                                   // số kênh
const char* inaName(int ch);                       // tên hiện trên web, vd "Tấm pin"
const char* inaKey(int ch);                        // khoá ngắn, vd "pin"
int  inaDevOf(int ch);                             // kênh ch đang dùng con thứ mấy (-1 nếu sai kênh)
int  inaDefDev(int ch);                            // con mặc định của kênh ch theo config.h
int  inaDevCount();                                // số con khai báo
int  inaDevByAddr(int addr);                       // địa chỉ -> con thứ mấy, -1 nếu không khai báo
uint8_t inaDevAddr(int d);
int  inaDevType(int d);                            // 219, 226 hoặc 0 (không thấy)
float inaFullMA(int ch);                           // dòng lớn nhất con INA của kênh này đo được (mA), theo chip + shunt
