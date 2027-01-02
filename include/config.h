#pragma once
// ============================================================================
//  CẤU HÌNH PHẦN CỨNG & MẠNG — sửa ở đây là đủ, không cần đụng file khác
// ============================================================================

// ---------------- Chân encoder (giữ nguyên như project cũ) ----------------
#define ENC_A_PIN 16          // kênh A  (đã chuyển từ GPIO34 sang 16 để nhường 34/35 cho LDR)
#define ENC_B_PIN 17          // kênh B  (đã chuyển từ GPIO35 sang 17)

// ---------------- Chân L298N ----------------
#define MOTOR_PWM_PIN 21      // -> ENA (nhớ rút jumper ENA)
#define MOTOR_IN1_PIN 22      // -> IN1
#define MOTOR_IN2_PIN 23      // -> IN2

// ---------------- ĐỘNG CƠ 2 (kênh B của L298N) ----------------
// Chân an toàn, không phải chân strapping (0,2,5,12,15), không phải chân flash (6-11)
#define MOTOR2_PWM_PIN 19     // -> ENB (nhớ rút jumper ENB)
#define MOTOR2_IN1_PIN 18     // -> IN3
#define MOTOR2_IN2_PIN 4      // -> IN4
#define ENC2_A_PIN 13         // encoder động cơ 2 kênh A
#define ENC2_B_PIN 27         // encoder động cơ 2 kênh B

#define MOTOR_PWM_FREQ 5000   // Hz. L298N chạy ổn 1–10 kHz
#define MOTOR_PWM_BITS 10     // độ phân giải PWM: 10 bit = 0..1023

// ---------------- Encoder ----------------
// GIÁ TRỊ MẶC ĐỊNH khi chưa dò. Đổi motor/hộp số -> dùng nút "Dò xung/vòng" trên web
// (kết quả lưu vào flash, ưu tiên hơn giá trị ở đây).
// Project cũ: 333 xung/vòng trục ra khi chỉ đếm cạnh lên kênh A (x1).
// Project này đếm cả 4 cạnh của A và B (x4) nên độ phân giải gấp 4.
// 04/12/2026: cùng motor + encoder. Hộp số cũ ra 23 rpm: 16600 xung x4 / vòng trục ra.
//   Hộp số mới ra 120 rpm -> tỉ số nhỏ hơn 120/23 lần: 16600 x 23/120 = 3181.7 xung x4 / vòng
//   + mâm xoay YCR40-20 (1:20): 3181.7 x 20 = 63633 xung x4 / 1 vòng mâm (~0.0057°/xung)
#define ENC_CPR_23RPM      16600.f                    // xung x4 / vòng trục hộp số 23 rpm (đã dò)
#define GEAR_RPM_OLD       23.f
#define GEAR_RPM_NEW       120.f
#define MAM_XOAY_RATIO     20.f                       // mâm xoay 1:20
#define ENC_COUNTS_PER_REV (ENC_CPR_23RPM * GEAR_RPM_OLD / GEAR_RPM_NEW * MAM_XOAY_RATIO)   // = 63633

// ---------------- Vòng điều khiển ----------------
#define CONTROL_HZ 1000       // chu kỳ điều khiển cố định 1 kHz
#define LOG_HZ 100            // tần số gửi dữ liệu lên web (mẫu/giây)

// ---------------- LDR (bám sáng / solar tracking) ----------------
// 4 kênh LDR. Bám sáng 2 trục (mặc định, đổi được trên web):
//   Động cơ 1 so LDR 1 (GPIO34) với LDR 3 (GPIO32)
//   Động cơ 2 so LDR 2 (GPIO35) với LDR 4 (GPIO33) CHỈ dùng chân ADC1: 32, 33, 34, 35, 36 (VP), 39 (VN).
// (ADC2 — GPIO 0,2,4,12-15,25-27 — KHÔNG đọc được khi bật WiFi.)
// Kênh nào chưa gắn thì đặt -1, web sẽ hiện "chưa gắn".
#define LDR_PIN_1 34          // LDR 1 — trục động cơ 1
#define LDR_PIN_2 35          // LDR 2 — trục động cơ 2
#define LDR_PIN_3 32          // LDR 3 — trục động cơ 1 (cặp với LDR 1)
#define LDR_PIN_4 33          // LDR 4 — trục động cơ 2 (cặp với LDR 2)

#define LDR_HZ 50             // tần số đọc LDR + chạy logic bám sáng (lần/giây)
#define LDR_OVERSAMPLE 8      // mỗi lần đọc lấy trung bình 8 mẫu ADC cho đỡ nhiễu

// ---------------- CẢM BIẾN DÒNG INA (I2C, nhiều con chung 1 bus) ----------------
// Các con INA219 / INA226 đấu SONG SONG vào cùng 2 chân SDA 26 / SCL 25. Mỗi con 1 địa chỉ, đặt bằng cầu hàn:
//   không hàn = 0x40 · A0 -> VCC = 0x41 · A1 -> VCC = 0x44 · A0 + A1 -> VCC = 0x45
// Firmware tự nhận ra chip ở mỗi địa chỉ là INA219 hay INA226. Con nào chưa gắn thì bỏ qua và dò lại mỗi 2 giây:
// cắm lại dây, hoặc mất nguồn rồi có lại, thì web tự hiện lại, không cần khởi động lại ESP32.
#define INA_SDA_PIN 26        // chân ưu tiên, thử trước
#define INA_SCL_PIN 25
// Tự dò chân: không thấy cảm biến nào thì thử mọi cặp SDA/SCL trong danh sách này, kể cả 2 dây cắm ngược nhau.
// CHỈ để chân trống hoặc chân công tắc hành trình (đang bật công tắc thì tự bỏ qua). KHÔNG thêm chân động cơ, relay, encoder,
// LDR, DHT22; không thêm 12 (kéo lên lúc bật nguồn là ESP32 không khởi động được), 34-39 (chỉ đọc), 6-11 (flash).
#define I2C_PIN_CANDIDATES {26, 25, 5, 15}
#define I2C_HZ 100000         // tốc độ bus I2C. 100 kHz chịu dây dài tốt hơn 400 kHz (đến 01/01/2027 là 400000)
#define INA_RESCAN_MS 2000    // chu kỳ dò lại con INA bị mất

// Các địa chỉ hay dùng: { địa chỉ, điện trở shunt Ω }. Firmware dò cả 0x40..0x4F: địa chỉ không có trong bảng thì lấy INA_SHUNT_DEFAULT.
// Dòng nào không thấy con INA đã gán sau ~6 giây thì tự lấy con khác đang có mà chưa dùng (web báo "tự dò"); con cũ có lại thì tự trả về.
#define INA_SHUNT_DEFAULT 0.025f
// Chiều dòng: từ 02/01/2027 cả 3 con đấu đảo Vin+ / Vin- nên mặc định đảo dấu (1). Đấu lại đúng chiều thì đặt 0.
// Từng con chọn được trên web: Tự động / Thuận / Đảo (lưu trong ESP32). Tự động: tấm pin, tải âm kéo dài 3 giây thì tự đảo;
// ắc quy so với tấm pin và tải (chỉ có tải -> phải âm, chỉ có nắng -> phải dương) vì dòng ắc quy có 2 chiều thật.
#define INA_INV_DEFAULT 1
// Từ 02/01/2027 cả 3 con là INA219 (R100) hàn song song thêm 3 điện trở sứ 0,1 Ω: 4 con 0,1 Ω song song = 0,025 Ω, đo tới 12,8 A.
// Module để nguyên thì ghi theo chữ in trên điện trở to: R100 = 0.1 · R050 = 0.05 · R010 = 0.01 · R002 = 0.002
// Đây là số MẶC ĐỊNH. Chỉnh từng con theo đồng hồ VOM: web, Nâng cao -> "Gán cảm biến INA" (lưu trong ESP32, bản trên web thắng bảng này).
#define INA_DEVICES { \
  {0x40, 0.025f},   /* không hàn  */ \
  {0x41, 0.025f},   /* A0 -> VCC  */ \
  {0x44, 0.025f},   /* A1 -> VCC  */ \
  {0x45, 0.0193f},  /* A0+A1->VCC: con tấm pin, sáng 02/01/2027 VOM 0,57 A, INA 0,44 A khi đặt 0,025 -> 0,025 x 0,44 / 0,57 */ \
}
// 3 dòng cần đo: { địa chỉ con INA mặc định, tên hiện trên web, khoá ngắn (Serial/Teleplot, web) }
// Dòng ĐẦU TIÊN (tải) được đọc nhanh cho biểu đồ dòng / chạy tay, các dòng còn lại đọc 5 lần/giây.
// Đổi con nào đo dòng nào: web, Nâng cao -> "Gán cảm biến INA" (lưu trong ESP32, bản trên web thắng bảng này; "Về mặc định" để quay lại).
#define INA_CHANNELS { \
  {0x44, "Tải",     "tai"},    /* ắc quy -> L298N (2 động cơ) + bơm */ \
  {0x45, "Tấm pin", "pin"},    /* tấm pin -> bộ sạc                 */ \
  {0x40, "Ắc quy",  "acquy"},  /* dây dương ắc quy                  */ \
}

// ---------------- CẢM BIẾN ÁNH SÁNG DFRobot SEN0540 (LTR390) -> bức xạ + PR ước tính ----------------
// Chung bus với INA: D/T -> SDA 26, C/R -> SCL 25, + -> 3,3V, − -> GND. GẠT CÔNG TẮC TRÊN MODULE SANG I2C TRƯỚC KHI CẮM.
// Chưa gắn thì tự bỏ qua, cắm vào lúc đang chạy thì vài giây sau tự nhận.
// Gắn cùng mặt phẳng với tấm pin, không để vật gì che.
#define LIGHT_ADDR 0x1C
// 2 số dưới là MẶC ĐỊNH, đổi được trên web: Nâng cao -> "Cảm biến bức xạ và PR" (lưu trong ESP32).
#define LUX_PER_WM2 120.f       // bức xạ (W/m²) = lux / số này. Số gần đúng cho nắng trời, cần hiệu chuẩn với máy đo
#define PV_WP 100.f             // công suất danh định tấm pin (Wp)
#define PR_G_MIN 50.f           // dưới mức bức xạ này (W/m²) thì không tính PR (sáng sớm, chiều tối, trong nhà)

// ---------------- DHT22 nhiệt độ / độ ẩm không khí ----------------
// DATA -> GPIO2, trở 10k kéo lên 3,3V, VCC 3,3V, GND. Không gắn thì đặt -1.
// GPIO2 là chân strapping: nếu bấm Upload báo "Failed to connect / Wrong boot mode" thì rút dây DATA
// của DHT22 ra lúc nạp (hoặc giữ nút BOOT), nạp xong cắm lại. Chạy bình thường không ảnh hưởng.
#define DHT_PIN 2
#define DHT_PERIOD_MS 2500      // DHT22 chỉ đọc được tối đa 1 lần / 2 giây

// ---------------- TƯỚI CÂY: relay bơm + cảm biến độ ẩm đất ----------------
#define PUMP_RELAY_PIN 14       // chân IN của module relay (bơm)
#define PUMP_ACTIVE_LOW 0       // 27/12: relay mới, jumper ở H -> kích mức CAO (0). Relay kích mức THẤP thì đặt 1
// 1 = lúc TẮT bơm thả nổi chân (INPUT) thay vì xuất 3,3V. Module relay 5V kích mức thấp thường không nhả được
//     với mức 3,3V của ESP32 (22/12: relay bị giữ đóng suốt). Thả nổi -> module tự kéo IN lên 5V -> relay nhả.
//     Chỉ dùng khi PUMP_ACTIVE_LOW = 1. Đặt 0 nếu sau này dùng transistor/module kích 3,3V.
#define PUMP_OFF_FLOAT 0        // 27/12: relay mới kích mức cao, không cần thả nổi
#define SOIL_AO_PIN 36          // AO cảm biến độ ẩm (GPIO36 = VP, ADC1 -> đọc được khi bật WiFi)
#define SOIL_DO_PIN 39          // DO (ngõ ra so sánh LM393) — GPIO39 = VN, chỉ đọc. Không nối thì đặt -1
// Hiệu chuẩn % độ ẩm: đọc số ADC trên trang /pump khi cảm biến để KHÔ ngoài không khí và khi nhúng NƯỚC, rồi ghi vào đây
#define SOIL_ADC_DRY 4095       // ADC khi khô  -> 0 %
#define SOIL_ADC_WET 1200       // ADC khi ướt  -> 100 %

// ---------------- CÔNG TẮC HÀNH TRÌNH ----------------
// 2 công tắc (MIN + MAX) của 1 trục đấu NỐI TIẾP qua tiếp điểm NC: GND -> COM(MIN) , NC(MIN) -> COM(MAX) , NC(MAX) -> GPIO.
// Bình thường chân = LOW (nối GND qua 2 tiếp điểm NC). Chạm 1 trong 2 công tắc hoặc đứt dây -> HIGH (điện trở kéo lên).
// Giá trị dưới đây chỉ là MẶC ĐỊNH lần đầu. Chọn chân / bật / tắt trên trang web (thẻ "Công tắc hành trình"), lưu vào flash.
#define LIM_PIN_M1_DEFAULT 5    // động cơ 1
#define LIM_PIN_M2_DEFAULT 15   // động cơ 2
// Chân cho phép chọn trên web (chân còn trống). 39 không có điện trở kéo lên trong -> phải gắn 10k lên 3.3V.
#define LIM_PIN_CHOICES {5, 15, 12, 2, 0, 39}

// ---------------- USB / Serial ----------------
// Tốc độ Serial (cũng là tốc độ của trang điều khiển qua USB). Nhớ để monitor_speed trong platformio.ini giống số này.
// Nếu cáp/mạch USB chập chờn ở 921600 thì hạ xuống 460800 hoặc 115200 (sửa cả trong trang USB).
#define SERIAL_BAUD 921600

// ---------------- WiFi ----------------
// ESP32 LUÔN tự phát WiFi riêng -> kết nối vào rồi mở http://192.168.4.1
// Muốn ESP32 vào mạng nhà: mở http://192.168.4.1/wifi, quét, chọn mạng, nhập mật khẩu
// (lưu vào flash, lần sau tự vào). Sau đó máy bạn dùng mạng nhà và mở IP hiện trên trang đó.
#define AP_SSID "PID-Motor"
#define AP_PASS "12345678"    // tối thiểu 8 ký tự

// Mạng nhà MẶC ĐỊNH — chỉ dùng khi CHƯA cài trên trang /wifi. Để trống "" là không dùng.
// Đã cài trên web thì cài trên web được ưu tiên.
#define STA_SSID ""
#define STA_PASS ""

#define MDNS_NAME "pidmotor"  // khi vào WiFi nhà, mở http://pidmotor.local
