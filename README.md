# PID_Control_Web

Điều khiển motor DC có encoder quay tới góc mong muốn, dùng ESP32 + L298N, **có trang web** để xem góc/biểu đồ theo thời gian, nhập góc và **tự dò thông số (Auto-tune)**.

Phần cứng và chân nối giữ nguyên như project `PID_Control` cũ.

## 1. Nối dây

| ESP32 | Nối tới |
|---|---|
| GPIO 21 | L298N **ENA** (rút jumper ENA) — động cơ 1 |
| GPIO 22 | L298N IN1 — động cơ 1 |
| GPIO 23 | L298N IN2 — động cơ 1 |
| GPIO 16 | Encoder động cơ 1 kênh A |
| GPIO 17 | Encoder động cơ 1 kênh B |
| GPIO 19 | L298N **ENB** (rút jumper ENB) — động cơ 2 |
| GPIO 18 | L298N IN3 — động cơ 2 |
| GPIO 4 | L298N IN4 — động cơ 2 |
| GPIO 13 | Encoder động cơ 2 kênh A |
| GPIO 27 | Encoder động cơ 2 kênh B |
| GPIO 34 | LDR 1 — trục động cơ 1 |
| GPIO 32 | LDR 3 — trục động cơ 1 (cặp với LDR 1) |
| GPIO 35 | LDR 2 — trục động cơ 2 |
| GPIO 33 | LDR 4 — trục động cơ 2 (cặp với LDR 2) |
| GPIO 26 / 25 | SDA / SCL của 3 INA219/INA226: tải, tấm pin, ắc quy (mặc định tải 0x44, tấm pin 0x45, ắc quy 0x40; 0x41 cũng nhận). Mỗi con là INA219 + 3 điện trở 0,1 Ω song song = 0,025 Ω, đo tới 12,8 A, chỉnh theo VOM ở web → Nâng cao. Cắm ngược SDA/SCL hoặc cắm sang GPIO 5/15 (khi chưa bật công tắc hành trình) thì ESP32 tự dò ra. Con nào đo dòng nào: web → Nâng cao → **Gán cảm biến INA** |
| GPIO 26 / 25 (chung bus) | Cảm biến nắng DFRobot SEN0540 (0x1C): D/T → 26, C/R → 25, + → 3,3V, − → GND. **Gạt công tắc trên module sang I2C trước khi cắm** |
| GND | GND L298N + GND encoder (**bắt buộc chung mass**) |

Bám sáng 2 trục: động cơ 1 so LDR 1 với LDR 3, động cơ 2 so LDR 2 với LDR 4 (đổi cặp được trên trang /ldr).
Điều khiển qua USB (khi WiFi chập chờn): mở `pc/DieuKhien_USB.html` bằng Chrome/Edge → "Kết nối USB" → chọn cổng COM (đóng Serial Monitor trước). Serial giờ chạy 921600 baud.
Kiểm tra dây encoder: mở trang `/enc` (nút "Encoder"), xem đèn A/B, số cạnh từng kênh, số lần mất xung và chụp dạng sóng.
Trên web chọn "Động cơ 1 / Động cơ 2" (trang PID) hoặc "Trục 1 / Trục 2" (trang LDR); mỗi động cơ dò xung/vòng, Auto-tune, thông số, chạy tay riêng.
Encoder đã chuyển từ 34/35 sang 16/17 (có bật pull-up nội). GPIO 34/35 giờ dùng đọc LDR.
LDR chỉ được gắn vào chân **ADC1** (32, 33, 34, 35, 36, 39) vì ADC2 không đọc được khi bật WiFi.
Không cần lo motor quay ngược chiều: Auto-tune tự phát hiện chiều và tự sửa.

## 2. Nạp code (VS Code + PlatformIO)

1. VS Code → **File → Open Folder** → chọn thư mục `PID_Control_Web`.
2. Cắm ESP32 → bấm **→ (Upload)** ở thanh dưới cùng. Nếu log dừng ở `Connecting....___`, giữ nút **BOOT** trên board.
3. Bấm **biểu tượng ổ cắm (Serial Monitor)** để xem log. Log in ra địa chỉ web.

### Nạp bằng một nút (không cần mở VS Code)

Bấm đúp **`NAP_CODE.bat`** ở thư mục project. Nó tự build, rồi nạp qua WiFi nếu thấy ESP32, không thấy thì nạp qua cáp USB.

- **Lần đầu phải cắm cáp USB** để ESP32 có phần nhận code qua WiFi. Từ lần sau không cần cáp.
- Nạp qua WiFi: máy tính và ESP32 cùng mạng nhà, hoặc máy tính vào WiFi `PID-Motor`.
- Lúc nạp qua WiFi, 2 động cơ và bơm tự dừng. Nạp hỏng giữa chừng thì ESP32 vẫn chạy code cũ.
- Bản mới chạy ổn 10 giây mới được chốt. Đừng rút nguồn trong 10 giây đó, nếu không ESP32 quay về bản cũ.
- Nạp xong ESP32 khởi động lại nên góc hiện tại thành 0°, giống như nạp qua cáp.
- Mật khẩu nạp nằm trong `include/ota_secret.h` (tự tạo). Mất hoặc đổi file này thì chạy `NAP_CODE.bat usb` một lần.
- Ép cách nạp: `NAP_CODE.bat wifi` hoặc `NAP_CODE.bat usb`.

Lần build đầu PlatformIO sẽ tự tải thư viện ESP32. Project **không cần cài thêm thư viện nào**.

## 3. Mở trang web & kết nối WiFi

ESP32 **luôn tự phát WiFi riêng** và **có thể vào thêm mạng WiFi nhà** cùng lúc (chế độ AP + STA).

**Lần đầu:**

1. Máy tính/điện thoại kết nối WiFi **`PID-Motor`**, mật khẩu **`12345678`**. Máy có thể báo "không có internet": chọn *vẫn kết nối*.
2. Mở **http://192.168.4.1/wifi**, hoặc mở http://192.168.4.1 rồi bấm nút **WiFi** ở góc trên.
3. Bấm **Quét mạng**, chọn mạng nhà, nhập mật khẩu, bấm **Kết nối & lưu**.
4. Khi trang hiện **địa chỉ IP màu xanh** (vd `http://192.168.1.47`), chuyển máy về mạng nhà rồi mở địa chỉ đó. Máy vừa có internet vừa điều khiển được project.

**Lần sau:** cấp nguồn là ESP32 tự vào mạng nhà (tên + mật khẩu lưu trong flash). Mở `http://pidmotor.local` (Windows 10+/macOS/iPhone thường mở được), hoặc xem IP ở Serial Monitor. Không vào được thì kết nối lại WiFi `PID-Motor` → `192.168.4.1/wifi`.

Lưu ý:
- ESP32 chỉ bắt được WiFi **2.4 GHz**. Router 2 băng tần thì chọn tên mạng 2.4 GHz.
- WiFi riêng `PID-Motor` luôn bật. Khi ESP32 vừa vào mạng nhà, WiFi riêng có thể rớt 1–2 giây vì phải đổi sang cùng kênh với router; máy sẽ tự kết nối lại.
- Rớt mạng nhà → tự thử lại sau 3 s. Không vào được (sai mật khẩu, không thấy mạng) → trang báo lý do và 30 s sau tự thử lại.
- IP do router cấp và có thể đổi sau khi router khởi động lại. Muốn cố định thì đặt "DHCP reservation" trong router, hoặc dùng `pidmotor.local`.
- `STA_SSID` / `STA_PASS` trong `config.h` chỉ là mặc định khi chưa cài trên web.

### Trang web có gì

- **Số liệu trực tiếp:** góc hiện tại, góc đích, sai số, vận tốc, PWM.
- **Biểu đồ theo thời gian:** góc đích, quỹ đạo tham chiếu, góc thực và PWM. Rê chuột hoặc chạm vào biểu đồ để đọc giá trị. Chọn khung 5/10/30 s, có nút Tạm dừng và **Tải CSV**.
- **Nhập góc:** gõ số rồi Enter, hoặc bấm nút nhanh (−90, 0, 90, 180, 360, ±1, ±10...).
- **Lần di chuyển gần nhất:** thời gian tới đích (vào và nằm yên trong ±1°), độ vọt lố, sai số cuối. Dùng để so sánh hai chế độ.
- **Chế độ:** *Quỹ đạo + PID* (mới) hoặc *PID thường* (giống project cũ).
- **Auto-tune** và **chỉnh thông số tay**. Thông số lưu vào flash, tắt nguồn không mất.

## 4. Lần đầu chạy (hoặc khi đổi motor / hộp số)

### Bước 1: Dò số xung/vòng (tỉ số truyền)

Mỗi motor + hộp số cho số xung encoder trên 1 vòng trục ra khác nhau. Code mặc định 1332 (= 333 × 4, motor cũ). Đổi motor thì phải dò lại:

1. Trên web, ở ô **Bước 1**, bấm **Bắt đầu dò**. Motor được ngắt và bộ đếm về 0.
2. Đánh dấu trục ra (dán băng dính hay vạch bút), rồi quay đúng **N vòng**. Quay tay được. Nếu hộp số nặng, **giữ nút “Giữ để quay ◀ / ▶”** để motor tự quay chậm; thả tay là motor dừng. Số xung đếm được hiện trực tiếp trên màn hình.
3. Nhập số vòng đã quay rồi bấm **Nhận thông số**. Kết quả là số xung/vòng = xung đếm được / N, được lưu vào flash.

Mẹo: quay 3–5 vòng rồi nhập đúng số vòng sẽ chính xác hơn quay 1 vòng, vì sai lệch khi canh vạch được chia nhỏ ra. Nếu đã biết sẵn con số thì nhập tay ở ô bên dưới.

Đổi số xung/vòng thì mô hình motor cũ không còn đúng, nên web sẽ nhắc chạy lại Auto-tune.

### Bước 2: Auto-tune

**Tháo vật cản và dây vướng quanh trục** (trục sẽ quay vài vòng qua lại), chọn mức **Vừa**, rồi bấm **Bắt đầu Auto-tune**. Mất khoảng 5–10 giây, gồm 4 bước:

1. **Dò chiều & vùng chết:** tăng PWM từ từ tới khi motor vừa nhúc nhích (cả 2 chiều). Bước này cho biết motor có cần đảo chiều không và PWM tối thiểu để thắng ma sát.
2. **Nhận dạng mô hình:** cấp PWM bậc thang rồi đo vận tốc. Từ đó ra hai con số: **K** (motor chạy nhanh cỡ nào) và **τ** (motor tăng tốc nhanh cỡ nào).
3. **Tính PID bằng công thức** (đặt cực) thay vì mò. Với mô hình `K/(s(τs+1))`, chọn 3 cực trùng nhau tại `−ω`, `ω = λ/τ`:
   `Kp = 3τω²/K`, `Kd = (3τω − 1)/K`, `Ki = τω³/K`. Cách đặt cực này cho đáp ứng không dao động. Vận tốc và gia tốc tối đa của quỹ đạo cũng tính từ K và τ.
4. **Chạy thử 90°:** nếu vọt lố quá 1.5° hoặc không đứng yên được, giảm độ “gắt” rồi thử lại (tối đa 4 lần). Xong thì tự lưu.

Mức **Mềm / Vừa / Nhanh** quyết định độ gắt (λ) và tốc độ quỹ đạo.

## 5. Vì sao tới đích nhanh và chính xác hơn PID cũ

| | PID cũ | Project này |
|---|---|---|
| Encoder | x1 (1.08°/xung) | **x4 (0.27°/xung)**, lọc nhiễu bằng bảng trạng thái |
| Chu kỳ điều khiển | không cố định (phụ thuộc `Serial.print`) | **1 kHz cố định** (task FreeRTOS riêng) |
| Cách đi tới đích | nhảy thẳng, PID tự xoay xở | **Quỹ đạo hình thang** + **feedforward** theo mô hình motor. PID chỉ sửa phần sai lệch |
| Khâu D | trên sai số, giật khi đổi đích | trên vận tốc đo, lọc thông thấp |
| Tích phân | không chống bão hoà | chống bão hoà + giới hạn |
| Ma sát/vùng chết | không bù | **bù vùng chết** + **vùng giữ** (không rung ở đích) |
| Thông số | thử tay | **Auto-tune** |
| An toàn | – | tự ngắt khi motor chạy ngược chiều encoder hoặc bị kẹt |

Kết quả mô phỏng trên PC (`sim/sim.cpp`, motor giả lập có ma sát tĩnh/động và encoder lượng tử hoá):

| Motor giả lập | PID cũ: 0→90° | Auto-tune “Vừa”: 90° |
|---|---|---|
| Motor giảm tốc thường (τ = 40 ms) | 1.08 s | **0.27 s**, vọt lố ≤ 0.27° |
| Motor chậm, quán tính lớn (τ = 120 ms) | vọt lố 5.7°, không ổn định | **0.60 s**, vọt lố 0° |
| Motor nhanh, ma sát nhỏ (τ = 25 ms) | 0.58 s, sai số 0.54° | **0.15 s**, vọt lố 0.27° |

0.27° là 1 xung encoder, tức giới hạn độ phân giải. Motor thật sẽ lệch khác mô phỏng một chút; con số thật xem ở ô “Lần di chuyển gần nhất” trên web.

## 6. Thông số chỉnh tay (trên web)

| Thông số | Ý nghĩa | Chỉnh khi |
|---|---|---|
| Kp, Ki, Kd | PID. Đơn vị theo PWM 0–1 và độ, nên số nhỏ hơn project cũ là bình thường | muốn cứng/mềm hơn |
| Vận tốc tối đa, Gia tốc tối đa | hình dạng quỹ đạo | muốn chạy chậm/êm hơn: giảm |
| Vùng chết | PWM bù ma sát | motor rung ở đích: giảm; không tới hẳn đích: tăng |
| Vùng giữ | trong khoảng này motor được ngắt để đứng yên | muốn chính xác hơn: giảm (tối thiểu ~0.3°) |
| PWM tối đa | giới hạn công suất | motor giật mạnh / nguồn yếu: giảm |

**Áp dụng** có hiệu lực ngay. **Áp dụng + Lưu** giữ lại sau khi tắt nguồn. **Mặc định** quay về thông số tương đương project cũ.

## 7. Trang Bám sáng (LDR)

Mở bằng nút **Bám sáng (LDR) →** ở góc trên trang PID, hoặc nút **Xác nhận thông số & sang trang LDR** (lưu thông số PID rồi chuyển trang), hoặc vào thẳng `http://192.168.4.1/ldr`.

- **4 ô LDR**: giá trị 0–4095 (đã lọc nhiễu). Kênh đặt chân `-1` trong `config.h` hiện "chưa gắn".
- **Chênh lệch A − B**: thanh đo có vùng xanh lá (dưới ngưỡng dừng) và vùng xanh dương (vượt ngưỡng quay).
- **Bật/Tắt bám sáng**: khi |A − B| > *ngưỡng bắt đầu quay*, motor dời góc từ từ với *tốc độ bám* (°/s) cho tới khi |A − B| < *ngưỡng dừng*, rồi PID giữ yên vị trí. Hai ngưỡng khác nhau để motor không bật/tắt liên tục.
- **Hướng quay**: `A > B → chiều +` hoặc `A > B → chiều −`. Áp dụng ngay để thử (che 1 LDR xem motor quay về đâu), đúng rồi thì bấm **Áp dụng + Lưu**.
- **Giới hạn góc** min/max (tính từ vị trí 0°) để tránh xoắn dây. **Tự bật khi cấp nguồn** nếu muốn chạy độc lập.
- Bám sáng tự tắt khi bấm Ngắt motor, chạy Auto-tune / dò xung, hoặc motor báo lỗi.
- Biểu đồ 30 s / 2 phút / 10 phút: giá trị LDR, A − B kèm ngưỡng, góc motor. Có Tải CSV.

## 7b. Bức xạ và PR ước tính (SEN0540)

- Giao diện chính → thẻ **Bức xạ và hiệu suất (PR)**: lux, W/m², PR tức thời, PR tích luỹ, Wh tấm pin, Wh/m². Trang Phân tích và file CSV cũng có.
- W/m² = lux / hệ số (mặc định 120, chỉ gần đúng). PR = (Wh tấm pin / Wp) ÷ (Wh/m² / 1000). PR cần INA tấm pin đọc được.
- Nâng cao → **Cảm biến bức xạ và PR**: đổi hệ số, Wp tấm pin, hiệu chuẩn theo máy đo, tính lại từ 0. Số cộng dồn mất khi tắt nguồn.
- Dưới 50 W/m² không tính PR. Ắc quy gần đầy thì bộ sạc giảm công suất nên PR tụt dù hệ thống không lỗi.
- Không gắn cảm biến thì các phần khác vẫn chạy bình thường. INA mất tín hiệu thì ESP32 tự dò lại mỗi 2 giây, không cần khởi động lại; lúc mất và lúc có lại ghi ở trang Nhật ký.

## 7c. Giám sát và điều khiển từ xa (4G / mạng khác)
ESP32 vào WiFi nhà rồi tự nối ra máy chủ MQTT miễn phí (EMQX Serverless). Không cần máy tính bật, không mở cổng router, không cần tên miền.

1. Tạo tài khoản ở https://www.emqx.com/en/cloud/serverless-mqtt, tạo deployment gói **Serverless**, Spend Limit để **0** (không cần thẻ).
2. Trong deployment đó, mục Authentication, thêm 2 tài khoản: một cho ESP32, một cho người xem. Mật khẩu dài, khác nhau.
3. Ở nhà, mở `http://<IP ESP32>/cloud`, điền Address và tài khoản của ESP32, bật giám sát từ xa.
4. Từ mạng bất kỳ, mở trang `docs/index.html` (bật GitHub Pages: Settings → Pages → nhánh `main`, thư mục `/docs`), đăng nhập bằng tài khoản người xem.

- Miễn phí mỗi tháng 1 triệu phút kết nối + 1 GB. Trang mở liên tục tốn ước tính 2,4 KB/giây (cả gửi và nhận), tức khoảng 110 giờ xem/tháng. Hết hạn mức thì máy chủ tạm dừng, không bị tính tiền; sang tháng vào trang EMQX bấm chạy lại. 30 ngày không có thiết bị nào nối thì EMQX tự tắt deployment.
- **Điều khiển từ xa mặc định TẮT.** Bật ở `/cloud` sau khi đã hiệu chỉnh góc và gắn công tắc hành trình. Khi tắt vẫn xem và bấm dừng được.
- Từ xa chỉ làm được: đặt góc, nhích góc, bật/tắt bám sáng, bật/tắt bơm, dừng. Auto-tune, chạy tay, đặt lại 0°, đổi thông số, WiFi, nạp code chỉ làm được ở nhà (`include/remote_gate.h`).
- Góc bị chặn theo giới hạn ở `/cloud`. Sau mỗi lần bật nguồn phải về gốc hoặc "Đặt vị trí = 0" tại chỗ thì từ xa mới quay được.
- Đang quay theo lệnh từ xa mà mất liên lạc 6 giây thì động cơ tự dừng, bơm thì 15 giây. Bám sáng vẫn chạy tiếp trong giới hạn của nó.
- Muốn có tài khoản chỉ xem: trong EMQX, cấm tài khoản đó publish vào `trk/c/#`.

## 8. Lệnh Serial (vẫn dùng được như cũ)

`90` (nhập góc) · `cal` → quay trục → `calok 3` (đã quay 3 vòng) · `calcancel` · `tune` / `tune0` / `tune2` · `stop` · `zero` · `pid` / `profile` · `p` (in thông số)

Serial còn in `>target:` / `>pos:` 5 lần/giây. Có thể vẽ bằng extension **Teleplot** trong VS Code.

## 9. Sửa lỗi nhanh

| Hiện tượng | Nguyên nhân thường gặp |
|---|---|
| “PWM 100% mà encoder không đổi” | chưa cấp nguồn 12V cho L298N, còn jumper ENA, lỏng dây encoder |
| “motor chạy ngược chiều encoder” | chưa Auto-tune; chạy Auto-tune là tự sửa |
| “encoder chỉ đếm 1 chiều” | đứt dây kênh B (GPIO17) |
| LDR nhảy lung tung khi chưa gắn | chân để hở → đặt `-1` trong `config.h` |
| Motor bám sáng quay ngược phía sáng | đổi **Hướng quay** trên trang LDR |
| Motor rung qua lại khi bám sáng | tăng khoảng cách giữa 2 ngưỡng, tăng Lọc nhiễu, giảm Tốc độ bám |
| Cắm SEN0540 vào thì các INA mất hết | công tắc trên module đang ở UART → rút ra, gạt sang I2C, cắm lại |
| Web báo mất kết nối | điện thoại tự nhảy sang WiFi khác hoặc 4G → kết nối lại `PID-Motor` |
| Trang /wifi báo "sai mật khẩu" / "không tìm thấy mạng" | kiểm tra mật khẩu; mạng phải là 2.4 GHz; đặt ESP32 gần router hơn |
| Mở `pidmotor.local` không được | dùng thẳng IP (xem trang /wifi hoặc Serial Monitor) |
| Góc trên web lệch so với góc thật (vd: bảo 90° mà quay ~120°) | số xung/vòng sai → làm Bước 1 |
| Motor rung ở đích | tăng Vùng giữ hoặc giảm Vùng chết, hoặc Auto-tune mức Mềm |

## 10. Cấu trúc

```
include/config.h      chân (encoder, motor, LDR), WiFi, số xung/vòng   <- sửa ở đây
include/controller.h  bộ điều khiển + auto-tune (không phụ thuộc Arduino)
src/controller.cpp
include/tracker.h     LOGIC bám sáng LDR (không phụ thuộc Arduino)
src/tracker.cpp
src/hw.cpp            encoder x4 (ngắt), PWM L298N, đọc ADC LDR
include/wifi_mgr.h    LOGIC WiFi: phát riêng + vào mạng nhà, lưu mật khẩu, tự kết nối lại
src/wifi_mgr.cpp
include/light.h       cảm biến nắng SEN0540 (lux)
src/light.cpp
src/main.cpp          vòng 1 kHz, web server, Serial
include/webpage.h     GIAO DIỆN trang PID (HTML/JS nhúng, không cần internet)
include/webpage_ldr.h GIAO DIỆN trang LDR / bám sáng
include/webpage_wifi.h GIAO DIỆN trang cài WiFi (/wifi)
sim/sim.cpp           mô phỏng motor trên PC (không nạp vào ESP32)
```

Chạy mô phỏng (cần g++): `cd sim && g++ -O2 -std=c++17 -I../include sim.cpp ../src/controller.cpp -o sim && ./sim`
