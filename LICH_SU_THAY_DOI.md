# Lịch sử thay đổi & bối cảnh (đọc file này trước khi tiếp tục với Claude khác)

Project: Solar tracking + tưới cây tự động. Mã ESP32 DOIT + L298N + motor DC encoder (PlatformIO, Arduino).
Thư mục trên máy: `C:\Users\LOQ\Documents\PlatformIO\Projects\PID_Control_Web`.
Cách làm đã thống nhất: code đơn giản, chạy được nhanh; không thêm thư viện ngoài; người dùng tự Upload và báo lại.

## Trạng thái gốc (trước 14/10/2026)
- Điều khiển góc 1 motor (quỹ đạo + feedforward + PID 1 kHz), Auto-tune, dò xung/vòng.
- Bám sáng 1 trục bằng 2 LDR (GPIO 34/35; LDR 3/4 giữ chỗ GPIO 32/33 chưa dùng).
- Web nhúng: `/` (PID), `/ldr`, `/wifi`; WiFi AP `PID-Motor` + STA, `pidmotor.local`.
- Chưa có: phần tưới cây (cảm biến ẩm, bơm, lịch), trục thứ 2, chế độ ban đêm, homing. (Trục thứ 2 đã thêm 15/10/2026, xem dưới.)

## 14/10/2026

### 1. Đọc dòng điện bằng INA219
Yêu cầu: "thêm INA đo dòng, SCL chân 25, SDA chân 26, đo dòng từ ắc quy vào L298N, làm đơn giản".
- Mới `include/ina.h`, `src/ina.cpp`: đọc thẳng thanh ghi INA219 qua Wire (không cần thư viện). Tự dò địa chỉ 0x40/0x41/0x44/0x45.
- `config.h`: `INA_SDA_PIN 26`, `INA_SCL_PIN 25`, `INA_SHUNT_OHM 0.1f` (module R100). Giới hạn đo ≈ 3,2 A với shunt 0,1 Ω.
- Web trang PID: 2 ô "Dòng ắc quy (mA)", "Áp ắc quy (V)". Endpoint `/ina` (JSON). Serial in `>dong_mA:` `>ap_V:`.
- Giả định là INA219; nếu là INA226 phải sửa lại.

### 2. Chạy tay PWM + biểu đồ dòng
Yêu cầu: "tạo mục tự chỉnh PWM và hướng để xem chạy tối đa ăn dòng bao nhiêu" + "thêm biểu đồ dòng để xem lúc khởi động vọt tới đâu, chạy ổn định ở đâu".
- Thẻ "Chạy tay (đo dòng motor)": chọn chiều, thanh PWM 0–100%, Chạy/Dừng, ô dòng hiện tại / dòng đỉnh / áp.
  Khi chạy tay: ngắt PID + bám sáng. PWM thô (+ = IN1 cao), không qua đảo chiều của Auto-tune.
- Task `inaTask` (core 0) đọc INA ~1 kHz; mỗi mẫu biểu đồ (100 Hz) lưu dòng ĐỈNH trong 10 ms.
- Biểu đồ "Dòng (mA)" dưới biểu đồ PWM; CSV thêm cột `dong_mA`.

### 3. Sửa lỗi chạy tay chập chờn, bấm Dừng không dừng
Báo lỗi: "chạy 1–2 s tự dừng rồi chạy tiếp, bấm Dừng đôi khi không dừng".
- Nguyên nhân: lệnh giữ (keepalive) từ web đến trễ (WebServer xử lý tuần tự + dữ liệu biểu đồ lớn) → hết giờ → dừng → lệnh sau bật lại; lệnh giữ đến trễ sau "Dừng" bật lại motor.
- Sửa: mỗi lần Chạy có mã phiên `s`; chỉ lệnh `start=1` mới bật motor; lệnh cũ/đến trễ bị bỏ qua; Dừng gửi 3 lần; timeout 2,5 s (`MAN_TIMEOUT_MS`), keepalive 0,3 s.
  API: `/cmd?man=<-1..1>&s=<id>&start=1` (bắt đầu), `/cmd?man=<u>&s=<id>` (giữ/đổi PWM), `/cmd?man=off`.
- Thêm phát hiện ESP32 khởi động lại: `/data` gửi `up` (giây) + `rst` (`esp_reset_reason`, 9 = brownout/sụt áp). Web báo "ESP32 vừa KHỞI ĐỘNG LẠI. Lý do: …". Serial in lý do khi khởi động.

### 4. Biểu đồ điện áp + kéo/giữ biểu đồ
Yêu cầu: "hiển thị đồ thị điện áp; dùng chuột giữ đồ thị đứng yên để xem giá trị, nút bám sát hiện tại".
- `inaTask` đọc cả dòng + áp mỗi ~1 ms; mỗi mẫu biểu đồ lưu áp THẤP NHẤT trong 10 ms (thấy sụt áp khởi động). Mẫu `/data` giờ là `[t, đích, quỹ đạo, góc, pwm, dòng_mA, áp_V]`.
- Biểu đồ "Áp ắc quy (V)"; CSV thêm `ap_V`.
- Kéo chuột/vuốt ngang trên biểu đồ = giữ + xem lại (lưu 5 phút); lăn chuột = đổi khung 1 s–5 phút; nút "⏵ Bám hiện tại"; thêm nút 60s.

### Kết quả đo thực tế (người dùng báo)
- Khởi động motor: dòng vọt ~3 A (chạm gần trần đo của shunt 0,1 Ω), áp ắc quy 12,3 V → ~11,3 V.

## Việc còn mở / ý tưởng
- Có thể thêm khởi động mềm (tăng PWM dần) để giảm dòng vọt và sụt áp.
- Có thể thêm bộ đếm "dấu hiệu nhiễu": số lần encoder nhảy sai trạng thái, số lần đọc I2C lỗi, số lần khởi động lại.
- Phần tưới cây chưa làm. Chân ADC1 còn trống: 36, 39.

### 2026-10-14 — Tạo project anh em `Motor_Optical_Counter`
Yêu cầu: làm project mới cạnh PID_Control_Web, chỉ L298N (chân như project này) + cảm biến quang DO → GPIO12 đếm vòng (2 xung = 1 vòng) + web.
- Project nằm ở `Projects\Motor_Optical_Counter` (có README và LICH_SU_THAY_DOI.md riêng). Dùng lại wifi_mgr + trang /wifi của project này.
- KHÔNG sửa code PID_Control_Web. So sánh: encoder ở đây 333 xung/vòng (x1) / 1332 (x4) so với 2 xung/vòng của cảm biến quang.

## 15/10/2026

### 5. Thêm động cơ 2 + bám sáng 2 trục (4 LDR)
Yêu cầu: "thêm 1 động cơ nữa y chang động cơ 1 (tune, chạy tay...), bám sáng: động cơ 1 dùng LDR 1–3, động cơ 2 dùng LDR 2–4".
- Chân động cơ 2 (kênh B L298N): ENB = GPIO19, IN3 = GPIO18, IN4 = GPIO4. Encoder 2: A = GPIO13, B = GPIO27 (`config.h`: `MOTOR2_*`, `ENC2_*`).
- LDR giữ nguyên chân: LDR1 = 34, LDR2 = 35, LDR3 = 32, LDR4 = 33. Mặc định trục 1 = LDR1 vs LDR3, trục 2 = LDR2 vs LDR4 (đổi được trên web).
- `hw`: `encoderRead(m)`, `encoderReset(m)`, `motorWrite(m, u)` với m = 0/1. PWM động cơ 2 dùng kênh LEDC 2.
- `main.cpp`: `ctrl[2]`, `trk[2]`, chạy tay riêng từng động cơ (`manOn[m]`...). Vòng 1 kHz điều khiển cả 2. Bộ đệm biểu đồ lưu cả 2 động cơ.
- Flash: động cơ 1 vẫn dùng khoá cũ `p`/`ver` (giữ thông số đã tune), động cơ 2 dùng `p2`/`ver2`. Bám sáng: `tp`, `tp2`, `tver` = 2 (cài đặt cũ 1 trục tự chuyển cặp sang LDR1/LDR3, giữ ngưỡng/tốc độ/hướng).
- API: thêm `m=0|1` vào `/data`, `/params`, `/cmd`, `/set`, `/ldrparams`, `/ldrset`, `/ldrcmd` (không có `m` = động cơ 1). `/ldrcmd?all=1&track=1` bật cả 2 trục. `/ldrdata` trả `ax[0..1]` cho 2 trục.
- Web: trang PID có nút chọn "Động cơ 1 / Động cơ 2" (kèm trạng thái động cơ kia); trang LDR có nút chọn "Trục 1 / Trục 2", nút "Bật/Tắt cả 2 trục", biểu đồ + CSV lưu cả 2 trục.
- Serial: gõ `m1` / `m2` để chọn động cơ nhận lệnh; Teleplot thêm `target2`, `pos2`, `ldrDiff2`.
- Đã biên dịch thử (lõi Arduino-ESP32 2.0.17): không lỗi, không cảnh báo. Chưa chạy trên phần cứng.

### 6. Trang xem tín hiệu encoder `/enc` (tìm chỗ mất tín hiệu)
Yêu cầu: "thêm mục xem tín hiệu encoder trả về cho từng trục để xem lỗi mất tín hiệu encoder nằm ở đâu trên phần cứng".
- `hw.cpp`: trong ngắt encoder đếm thêm cho từng động cơ: số cạnh riêng kênh A, riêng kênh B, "mất xung" (A và B đổi cùng lúc), "nhiễu ngắn" (có ngắt mà mức không đổi). Hàm `encDiagRead/encDiagReset`.
- Chụp dạng sóng: `encCapStart(m)` ghi 400 lần đổi mức kế tiếp (thời điểm µs + mức A/B) ngay trong ngắt. `encCapRead(...)`.
- `main.cpp`: `outU[m]` = PWM thực xuất ra motor. Endpoint `/enc` (trang), `/encdata` (cả 2 encoder), `/enccap?m=&start=1` (chụp) / `/enccap?m=` (đọc), `/encreset?m=` (xoá bộ đếm).
- Trang `/enc` (nút "Encoder" ở trang PID và LDR): mỗi động cơ 1 thẻ — đèn mức A/B theo GPIO, số xung, tốc độ (xung/s, v/ph), PWM, số cạnh A/B, tỉ lệ A:B, mất xung, nhiễu; tự kết luận (mất kênh A/B, không có xung khi đang cấp PWM, nhiễu…); biểu đồ tốc độ + PWM 30 s; nút chạy thử (dùng API chạy tay); chụp + vẽ dạng sóng A/B, phóng to ×4/×16/×64, đánh dấu chỗ mất xung / cạnh lặp cùng kênh.
- Đã biên dịch thử: không lỗi. Chưa chạy trên phần cứng.

### 7. Sửa lỗi build "DRAM segment data does not fit" (thiếu 5,7 KB RAM tĩnh)
- Nguyên nhân: thêm bộ đệm chụp dạng sóng encoder làm RAM tĩnh (.bss) vượt giới hạn của ESP32.
- Sửa: bộ đệm biểu đồ `ring` (~44 KB) và `capTmp` chuyển sang cấp phát heap (`calloc`) trong `setup()`. Giải phóng ~48 KB RAM tĩnh.

### 8. Web hay báo "Mất kết nối – đang thử lại"
Báo lỗi: web thường xuyên báo mất kết nối; hỏi có nên chuyển sang UART với máy tính.
- Nhận định: WebServer của ESP32 xử lý TUẦN TỰ; 3 trang (PID 70 ms/lần tới 12 KB, LDR 150 ms, Encoder 100 ms) + lệnh giữ chạy tay dễ làm nghẽn → yêu cầu chờ > 1,5 s thì trang báo mất kết nối dù ESP32 vẫn chạy. Khả năng khác: reset do sụt áp (trang PID sẽ báo "KHỞI ĐỘNG LẠI"), hoặc đã lưu WiFi nhà nhưng không vào được (mỗi lần thử lại làm chập WiFi PID-Motor).
- Sửa (cả 3 trang): chờ tối đa 4 s thay vì 1,5 s; lỗi 1 lần chỉ hiện "Chậm…", lỗi 2 lần liên tiếp mới báo mất kết nối; tab đang ẩn chỉ hỏi 2 s/lần (nhường ESP32 cho tab đang xem); trang PID hỏi 100 ms/lần thay vì 70 ms.
- Phương án dự phòng nếu vẫn chập chờn: giao tiếp USB/UART (trang chạy trên Chrome dùng Web Serial). Chờ người dùng chọn.

### 9. Điều khiển qua USB/UART song song với WiFi
Yêu cầu: "sửa thêm phần uart luôn, tôi có thể lựa chọn ra lệnh và nhận tín hiệu qua uart hay wifi vì mất kết nối xảy ra khá nhiều".
- Mới `pc/DieuKhien_USB.html`: mở bằng Chrome/Edge trên máy tính → "Kết nối USB" → chọn cổng COM. Trang tải các trang PID / Bám sáng / Encoder TỪ ESP32 qua USB (luôn khớp code đã nạp) và chuyển mọi `fetch` của các trang đó qua cổng COM (Web Serial). Có ô "Nhật ký Serial" xem log + gõ lệnh Serial (m1/m2, tune, stop...).
- Giao thức: máy tính gửi `#<id> /duong-dan?tham=so\n`; ESP32 trả `\x02<id> <mã> <số byte>\n<nội dung>\x03`. Dòng Serial khác (log, lệnh gõ tay) vẫn chạy như cũ.
- `main.cpp`: lớp `Req RQ` (hasArg/arg/args/send/sendP) thay cho `server.*` trong mọi hàm xử lý → cùng code cho WiFi và USB. Bảng `ROUTES[]` dùng chung cho `server.on` và USB. Đọc Serial không chặn (bỏ `readStringUntil`). Đang dùng USB thì tạm tắt in Teleplot.
- Tốc độ Serial: `SERIAL_BAUD 921600` trong `config.h`; `monitor_speed = 921600` trong `platformio.ini` (Serial Monitor phải đặt 921600). WiFi vẫn chạy song song.
- Đã biên dịch thử; đã chạy thử trang USB với cổng COM giả (cắt gói ngẫu nhiên + log xen giữa): PID/LDR/Encoder chạy, chuyển trang, gửi lệnh OK. Chưa chạy trên phần cứng.

### 10. Tưới cây: relay bơm (bật/tắt tay) + cảm biến độ ẩm đất
Yêu cầu: "thêm relay bật tắt bơm và 1 chân ADC nhận tín hiệu cảm biến độ ẩm (LM393); thêm 1 trang web bật tắt bơm manual + hiển thị độ ẩm, chưa cần logic tự động, làm đơn giản".
- `config.h`: `PUMP_RELAY_PIN 14`, `PUMP_ACTIVE_LOW 1` (relay kích mức thấp; đổi 0 nếu relay kích mức cao), `SOIL_AO_PIN 36` (ADC1, chạy được khi bật WiFi), `SOIL_DO_PIN 39` (ngõ DO LM393, -1 nếu không nối), `SOIL_ADC_DRY 4095` / `SOIL_ADC_WET 1200` để quy đổi %.
- `main.cpp`: bơm luôn TẮT khi khởi động. `/pumpdata` → `{on, raw, pct, do}` (ADC trung bình 16 mẫu), `/pumpcmd?on=0|1` bật/tắt. Có trong bảng `ROUTES[]` nên chạy cả WiFi lẫn USB.
- Mới `include/webpage_pump.h`: trang `/pump` "Tưới cây" — nút BẬT/TẮT bơm, trạng thái bơm, độ ẩm %, thanh %, số ADC, mức DO. Nút "Tưới cây" thêm ở trang PID, LDR, Encoder và tab trong `pc/DieuKhien_USB.html`.
- Lưu ý: cấp cảm biến 3,3 V (cấp 5 V thì AO có thể lên 5 V, hỏng chân ESP32).
- Đã biên dịch thử (Arduino-ESP32 2.0.17): không lỗi, không cảnh báo. Chưa chạy trên phần cứng.

### 11. Trang Encoder: đặt về 0, đếm xung 1 vòng, báo đấu nhầm encoder · Trang Bám sáng: báo đã áp dụng/đã lưu, khoảng giá trị, giải thích (i)
Yêu cầu: nút đặt lại số xung không về 0 (phải quay ngược trục lại); cần đếm xung 1 vòng theo điểm mốc (Chạy → Dừng) và biết khi đấu nhầm encoder 2 động cơ. Trang bám sáng: bấm Áp dụng / Lưu không thấy dấu hiệu gì, không biết giá trị tối đa/tối thiểu, nhiều thông số, cần giải thích từng thông số.
- Nguyên nhân lỗi không về 0: `/encreset` chỉ gọi `encDiagReset()` (xoá đếm cạnh/lỗi), không đụng số xung.
- `hw.cpp/hw.h`: thêm mốc 0 riêng cho trang `/enc` (`dMark`), `EncDiag.rel` = số xung từ lúc bấm "Đặt về 0". KHÔNG đổi số xung PID dùng → động cơ không bị dịch chuyển khi đặt về 0.
- `main.cpp`: `/encdata` thêm `rel`. `saveTrack()` trả về đúng/sai; `/ldrset` trả thêm `sv` (-1 không lưu, 1 đã lưu flash, 0 lưu lỗi). `/ldrparams` gọi qua lambda.
- `webpage_enc.h`: khối "Đếm số xung 1 vòng" (số xung to, ≈ số vòng, Đặt về 0 / ◀ Chạy / Chạy ▶ / Dừng, PWM mặc định 25 %), nhập số vòng đã quay → tính xung/vòng → nút "Lưu cho Động cơ N" (`/set?cpr=..&save=1`, báo ✓/✗ theo giá trị ESP32 trả về). Băng báo đấu dây trên cùng: chạy 1 động cơ mà xung về encoder động cơ kia → "Đấu nhầm encoder!"; đúng → "Đúng dây"; cả 2 có xung → nhiễu chéo; không có xung → kiểm tra nguồn/dây. Ô "Số xung (x4)" đổi thành "Xung/vòng đang dùng"; bỏ nút "Xoá bộ đếm" (gộp vào "Đặt về 0"); khối "Chạy thử" gộp lên khối đếm xung.
- `webpage_ldr.h`: thông số cơ bản (ngưỡng bắt đầu quay, ngưỡng dừng, tốc độ bám, hướng quay) để ngoài; cặp LDR, lọc nhiễu, giới hạn góc, tự bật đưa vào mục "Nâng cao" (thu gọn). Mỗi ô có dòng "Cho phép min – max · thường …" và nút (i) mở giải thích. Kiểm tra giá trị trước khi gửi (ngoài khoảng / ngưỡng dừng > ngưỡng quay → báo đỏ, không gửi). Ô đã sửa chưa áp dụng viền cam + "Có N thay đổi chưa áp dụng". Sau khi bấm: nút "Đang gửi…", thẻ nháy viền xanh, dòng "✓ Đã áp dụng lúc … (chưa lưu)" hoặc "✓ Đã áp dụng và lưu vào bộ nhớ lúc …"; ESP32 tự chỉnh giá trị nào thì liệt kê; mất kết nối → "✗ … chưa được áp dụng". Đổi hướng quay, Mặc định, Đọc lại cũng có thông báo.
- Không bỏ thông số nào khỏi firmware (đều đang dùng); chỉ gom thông số ít chỉnh vào "Nâng cao".
- Bản cũ: `_backup/2026-11-15_truoc_sua_enc_ldr/`.
- Đã biên dịch thử (PlatformIO, espressif32 mới nhất, Arduino-ESP32 3.3.12): thành công. Đã chạy thử 2 trang với ESP32 giả lập (đấu đúng / đấu chéo encoder, nhập quá giới hạn, lưu). Chưa chạy trên phần cứng.

## 2026-12-04 — Ngưỡng tốc độ co theo tỉ số truyền
- Lắp mâm xoay YCR40-20 (1:20): cpr 16600 -> 332000, trục ra tối đa ~36°/s nên auto-tune báo "nguồn yếu" sai.
- Thêm vs_ = min(1, 16600/cpr) trong Controller; nhân vào mọi ngưỡng °/s (giữ vị trí, sai chiều, kẹt, stillFor, auto-tune bước chết 2°, bước đo đáp ứng, analyzeStep). cpr <= 16600 thì không đổi gì.
- Backup: _backup/2026-12-04_truoc_sua_nguong_toc_do
- main.cpp: nới giới hạn nhập số xung/vòng 1e6 -> 1e7 (motor 775 + hành tinh + mâm 1:20 có thể > 1 triệu xung/vòng).
- config.h: mặc định ENC_COUNTS_PER_REV = 16600 x 20 = 332000 (motor 120 rpm + mâm 1:20). main.cpp: lần khởi động đầu (cờ flash "mam20") tự ghi đè số xung cũ trong flash = 332000 cho cả 2 motor -> chỉ cần Auto-tune lại.
- SỬA LẠI: 16600 là của hộp số 23 rpm. Hộp 120 rpm + mâm 1:20 -> 16600 x 23/120 x 20 = 63633 xung x4/vòng mâm. config.h tính theo công thức; cờ flash đổi "mam20" -> "mam20b" để ghi đè cả trường hợp đã nạp bản 332000.

## 2026-12-15 — Giao diện chính mới "/" (màu Solplanet, giống giaodien_moi.py)
Yêu cầu: chuyển giao diện PyQt5 màu Solplanet (hồng đỏ + xanh logo) vào web của ESP32.
- Mới `include/webpage_app.h` (`APP_HTML`, ~45 KB, HTML/CSS/JS thuần, icon Lucide nhúng sẵn, chạy offline). Trang có 4 mục: Tổng quan (công suất/áp/dòng ắc quy từ INA219, độ ẩm, biểu đồ công suất 10 phút, vị trí 2 trục, LDR, bơm, chỉnh tay đặt góc/nhích 5°/góc có sẵn, ô Vận hành Tự động/Bằng tay theo trục, Dừng, Về 0°), Biểu đồ (góc thực/đích 2 trục, chênh lệch LDR, độ ẩm), Nhật ký (sự kiện, dừng khẩn cấp, tải CSV 1 dòng/giây), Nâng cao (mật khẩu 1111, chỉ chặn ở giao diện: PID, bám sáng, công tắc hành trình, auto-tune).
- Chỉ dùng API có sẵn, không đổi logic điều khiển: /data (gửi since gần đúng nên mỗi lần chỉ vài mẫu), /ldrdata, /pumpdata, /pumpcmd, /cmd, /ldrcmd, /params, /set, /ldrparams, /ldrset, /limset. Hỏi ESP32 tuần tự mỗi ~0,4 s (tab ẩn 2 s), chờ tối đa 4 s, lỗi 2 lần liên tiếp mới báo mất kết nối.
- Lệnh tay (đặt góc, nhích, về 0°, dò công tắc, auto-tune) tự tắt bám sáng trục đó trước khi gửi.
- `main.cpp`: "/" -> APP_HTML; trang PID cũ chuyển sang "/pid". Các trang cũ thêm nút "← Giao diện chính" và "Trang PID". `pc/DieuKhien_USB.html` thêm tab "Tổng quan".
- Bơm vẫn chỉ bật/tắt tay (firmware chưa có tưới tự động).
- Bản cũ: `_backup/2026-12-15_truoc_giao_dien_solplanet/`.
- Đã chạy thử với ESP32 giả lập trên máy tính. Chưa biên dịch PlatformIO được (máy của Claude bị chặn tải bộ biên dịch), chỉ kiểm tra riêng file trang bằng g++. Chưa chạy trên phần cứng.
- Sửa cùng ngày (báo motor quay không mượt sau khi nạp): `/data` thêm tham số `ns=1` = chỉ trả trạng thái, không kèm mẫu biểu đồ. Giao diện chính dùng `ns=1` (trước đó đoán `since` nên có lúc ESP32 phải gửi cả 200 mẫu ~10 KB). Hỏi thưa lại: 0,6 s/lần (tab ẩn 3 s), độ ẩm 3 s/lần. Tải lên ESP32 giờ nhẹ hơn trang PID cũ (trang cũ 0,1 s/lần kèm mẫu).

## 2026-12-15 — Motor giật khi điều khiển: nới phần giới hạn PWM chống sụt áp
Báo lỗi: "khi điều khiển động cơ nó cứ bị giật giật" (sau các bản 13/12).
- Nguyên nhân khả dĩ nhất: hàm `pwmRamp` thêm ngày 13/12 (backup `_backup/2026-12-13_truoc_ramp_pwm`) áp cho MỌI mức PWM: mỗi lần PID đổi chiều (rất hay xảy ra khi tới gần đích / giữ vị trí) motor bị ép về 0, nghỉ 40 ms rồi tăng lại từ 0 với 1/120 mỗi ms -> trễ 60–80 ms, PID không biết nên tích phân dồn lên -> vọt -> đổi chiều -> lại nghỉ: chuyển động giật.
- Sửa `main.cpp` (`pwmRamp`): PWM nhỏ |u| <= 0,25 (`PWM_FREE`) đổi ngay, kể cả đảo chiều. Chỉ PWM lớn hơn 0,25 mới tăng dần (0,25 -> 100% trong ~90 ms), và chỉ khi đang chạy mạnh (> 0,25) mà đảo chiều mới về 0 + nghỉ 40 ms. Vẫn chống được dòng khởi động/đảo chiều lớn gây sụt áp.
- Nếu vẫn reset vì sụt áp: giảm `PWM_FREE` (ví dụ 0,15). Nếu vẫn giật: tăng lên 0,35 hoặc thử bản trước ramp.
- Bản trước khi sửa: `_backup/2026-12-15_truoc_sua_ramp/main.cpp`.
- Đã thử riêng hàm pwmRamp bằng g++ trên máy tính. Chưa biên dịch PlatformIO, chưa chạy trên phần cứng.

## 2026-12-15 — Bỏ hẳn giới hạn PWM chống sụt áp (pwmRamp)
Người dùng xác nhận: vụ "sụt áp" ngày 13/12 thực ra là nguồn hết pin, không phải lỗi -> không cần sửa code.
- `main.cpp`: xoá hàm `pwmRamp` (thêm 13/12) và lời gọi trong vòng điều khiển. Xuất PWM motor giống hệt trước 13/12 (so với `_backup/2026-12-13_truoc_ramp_pwm/main.cpp` chỉ còn khác 3 chỗ của giao diện web mới: include `webpage_app.h`, `/data?ns=1`, route `/` và `/pid`).
- Giữ nguyên: công tắc hành trình, giới hạn auto-tune ±15°/±20°, giao diện web mới.
- Thay cho mục "nới phần giới hạn PWM" ở trên (PWM_FREE không còn).
- Bản trước khi bỏ: `_backup/2026-12-15_truoc_bo_ramp/main.cpp`.

## 20/12/2026 — Đọc nhiều cảm biến INA + DHT22
Yêu cầu: "INA đo dòng cho động cơ là không hàn gì hết, INA đo dòng áp từ tấm PIN là hàn A0 -> VCC, chỉnh lại code để đọc mấy cái này" + "DHT22 cắm vào chân D2".
Backup trước khi sửa: `_backup/2026-12-20_truoc_doc_nhieu_INA/`.
- `config.h`: bỏ `INA_SHUNT_OHM`, thay bằng bảng `INA_LIST` {địa chỉ, tên, khoá, shunt Ω}: 0x40 Động cơ (không hàn), 0x41 Tấm pin (A0->VCC),
  0x44 Ắc quy, 0x45 Bơm (2 con sau chưa gắn thì tự bỏ qua). Shunt mặc định 0.1 Ω (R100) — module khác thì sửa số này.
  Thêm `DHT_PIN 2`, `DHT_PERIOD_MS 2500`.
- `ina.h/.cpp`: đọc nhiều con chung bus SDA 26/SCL 25, tự nhận INA219 hay INA226 (thanh ghi 0xFE = 0x5449). Kênh 0 (động cơ) vẫn đọc ~1 kHz
  cho biểu đồ dòng / chạy tay như cũ; các kênh khác 5 lần/giây. `inaRead()`/`inaReadCurrent()` giữ nguyên = kênh động cơ.
- Mới `dht.h/.cpp`: đọc DHT22 không cần thư viện, task ghim core 0 (encoder + điều khiển ở core 1 không bị ảnh hưởng), 2,5 s/lần.
  Lưu ý: GPIO2 là chân strapping, Upload báo "Failed to connect" thì rút dây DATA DHT22 lúc nạp.
- `/ina` trả thêm `ch:[{n,k,a,t,ok,mA,V}]` và `dht:{pin,ok,t,h}`. Serial in thêm `>pin_mA`, `>pin_V`, `>nhiet_do_C`, `>do_am_kk`, khởi động in từng INA tìm thấy.
- Giao diện chính "/": KPI Công suất tấm pin / Điện áp ắc quy / Công suất động cơ / Nhiệt độ không khí; thẻ mới "Đo điện và môi trường"
  (bảng từng INA + DHT22); biểu đồ công suất vẽ cả tấm pin và động cơ; CSV thêm cột tấm pin + DHT22.
- Chưa build được trên máy cloud (PlatformIO bị chặn mạng); đã kiểm tra cú pháp main.cpp, ina.cpp, dht.cpp bằng g++ với Arduino giả lập.

## 22/12/2026 — Relay bơm không nhả
Đo thực tế: D14 bật 0V / tắt 3,3V đúng, nhưng relay 5V kích mức thấp bị giữ đóng suốt (rút dây IN thì mới nhả) vì 3,3V không đủ để tắt module 5V.
Backup: `_backup/2026-12-22_truoc_sua_kich_relay/`.
- `config.h`: thêm `PUMP_OFF_FLOAT 1`. `pumpSet()`: bật = OUTPUT LOW, tắt = INPUT (thả nổi, module tự kéo IN lên 5V). Khởi động cũng ở trạng thái thả nổi -> bơm tắt.
- Cần GND ESP32 nối chung GND relay. Nếu vẫn không nhả: dùng transistor NPN (2N2222/S8050) kích IN, hoặc module có jumper JD-VCC tách nguồn opto.

## 27/12/2026 — Relay bơm mới (kích mức cao)
Anh Nhân thay module relay mới (5V, opto, jumper L/H để ở H), IN nối thẳng D14, bỏ phương án transistor.
Backup: `_backup/2026-12-27_truoc_relay_kich_muc_cao/`.
- `config.h`: `PUMP_ACTIVE_LOW 0`, `PUMP_OFF_FLOAT 0` -> bật bơm = D14 lên 3,3V, tắt = 0V.
- `pumpSet()`: ghi mức cả trước và sau `pinMode(OUTPUT)`; `pumpSet(false)` vẫn là lệnh đầu tiên trong `setup()` nên D14 về 0V sớm nhất có thể.

## 27/12/2026 — Nạp code bằng một nút + nạp qua WiFi
Yêu cầu: "tạo cái gì đó để anh nhấn nút là nó tự nạp lại code luôn hoặc cho nó tự cập nhật code qua wifi".
Backup: `_backup/2026-12-27_truoc_nap_qua_wifi/`.
- Mới `NAP_CODE.bat` + `tools/nap_code.py`: build, tìm ESP32 trên WiFi rồi nạp, không thấy thì nạp qua USB. Cách dùng: README mục 2.
- Mới `ota.h/.cpp`: `GET /otainfo` (mã bản đang chạy), `POST /ota` (nhận firmware.bin, đăng nhập Digest, kiểm tra MD5). Máy tính gửi thẳng qua HTTP
  chứ không dùng ArduinoOTA/espota, vì espota bắt ESP32 nối ngược về máy tính và hay bị tường lửa Windows chặn.
- `main.cpp`: `otaStop()` tắt bơm, bám sáng, PID, chạy tay; cờ `otaBusy` ép PWM 2 động cơ = 0 trong lúc nạp.
- Bản mới chạy ổn 10 s mới chốt (`verifyRollbackLater`), treo trước đó thì bootloader quay về bản cũ.
- Phân vùng mặc định đã có 2 vùng app 1.310.720 byte; firmware sau khi thêm khoảng 1,11 MB (85%). Vượt 1.310.720 là không build/nạp được.
- Đã biên dịch + link đủ bằng bộ biên dịch ESP32 chính thức (Arduino 2.0.17, tải từ GitHub), thử `nap_code.py` với ESP32 giả lập. Chưa chạy trên board thật, chưa chạy file .bat trên Windows.

## 29/12/2026 — Chọn trên web con INA nào đo dòng nào
Yêu cầu: "làm 1 bản code có thể điều chỉnh cho 4 con INA ấy con nào là của dòng nào để tụi anh tự check luôn, ví dụ bật bơm mà trên web hiện dòng PV".
Backup: `_backup/2026-12-29_truoc_gan_INA/`.
- Web: Nâng cao → thẻ "Gán cảm biến INA": mỗi hàng là 1 con INA theo địa chỉ, có số dòng/áp trực tiếp, ô chọn dòng đo (Động cơ, Tấm pin, Ắc quy, Bơm),
  nút bật/tắt bơm để thử. Chọn trùng dòng thì 2 con đổi chỗ. Lưu ngay vào flash (khoá `inamap`, lưu theo địa chỉ I2C).
- API: `/inaset?a=<địa chỉ hệ 10>&k=<dongco|pin|acquy|bom>`, `/inaset?reset=1` về mặc định. `/ina` giữ nguyên dạng cũ.
- `INA_LIST` trong `config.h` giờ là cách gán mặc định; đã đổi trên web thì bản lưu trong ESP32 thắng. Shunt đi theo con INA (địa chỉ), không theo tên dòng.
- Con được gán "Động cơ" tự chuyển sang đọc nhanh ~1 kHz cho biểu đồ dòng / chạy tay. Đổi cấu hình I2C chỉ làm trong `inaTask`.
- Đã biên dịch + link đủ bằng bộ biên dịch ESP32 (Arduino 2.0.17), thử giao diện với ESP32 giả lập. Chưa chạy trên board thật.

## 01/01/2027 — Cảm biến nắng DFRobot SEN0540 (LTR390): lux, W/m², PR ước tính
Yêu cầu: "cập nhật code và các sơ đồ sau khi anh gắn con cảm biến df vào".
Backup: `_backup/2027-01-01_truoc_cam_bien_nang/`.
- Mới `light.h/.cpp`: đọc SEN0540 ở 0x1C, chung bus I2C với INA (SDA 26 / SCL 25), khuếch đại x1, 18 bit -> tới ~157.000 lux. Module có vi điều khiển riêng
  nên bảng thanh ghi lấy theo thư viện DFRobot_LTR390UV, không phải chip LTR390 trần. Lúc nói chuyện với module thì bus tạm về 100 kHz.
- `inaTask` gọi `lightTick()` mỗi 1 s: G = lux / hệ số, PR tức thời + tích luỹ (chỉ khi G >= 50 W/m² và INA tấm pin đọc được). Không thấy cảm biến thì 3 s dò lại một lần.
- `/ina` trả thêm `lux:{ok,lx,g,sat,k,wp,pr,pra,e,h,s,is}`. API mới `/luxset?k=&wp=`, `/luxset?gref=<W/m² máy đo>`, `/luxset?reset=1`. Flash: `luxk`, `pvwp`.
- `config.h`: `I2C_HZ`, `LIGHT_ADDR`, `LUX_PER_WM2 120`, `PV_WP 100`, `PR_G_MIN 50`. Shunt INA giữ nguyên.
- Web: thẻ "Bức xạ và hiệu suất (PR)", 2 biểu đồ mới, 3 cột CSV mới, thẻ cài đặt trong Nâng cao. `webpage_app.h` sửa trực tiếp, không sinh lại từ app_tpl.html.
- Sơ đồ mới trong `docs/` (5 hình, png + html), sửa luôn địa chỉ INA và mức kích relay đã cũ.
- Đã biên dịch + link đủ (Arduino 2.0.17, khoảng 1,13 MB / 1,31 MB), thử phần đọc cảm biến với module giả lập và web với ESP32 giả lập. Chưa chạy trên board thật.

## 01/01/2027 — Còn 3 INA: tải, tấm pin, ắc quy; tự dò lại INA bị mất
Yêu cầu: "bây giờ hệ chỉ có acquy - tấm pin và tải thôi, 3 con INA thôi". Cùng ngày: đưa tấm pin ra nắng thì các INA mất tín hiệu cùng lúc, SEN0540 vẫn chạy (chưa rõ nguyên nhân).
Backup: `_backup/2027-01-01_truoc_3_INA/`.
- `config.h`: `INA_LIST` tách thành `INA_DEVICES` (4 địa chỉ được dò + shunt, vẫn 0,1 Ω) và `INA_CHANNELS` (tải 0x40, tấm pin 0x41, ắc quy 0x44).
  "Tải" = dòng chung của 2 động cơ + bơm, thay cho 2 kênh động cơ và bơm. Điều khiển động cơ và bơm không đổi.
- Cách gán đã lưu kiểu 4 con (`inamap`) tự chuyển: con động cơ -> tải, tấm pin và ắc quy giữ nguyên. Bản mới lưu ở khoá `inamap3`.
- Trước đây INA chỉ được dò 1 lần lúc khởi động. Giờ đọc lỗi 5 lần liền thì coi là mất và dò lại mỗi 2 s (`INA_RESCAN_MS`), cắm lại là tự hiện.
- `I2C_HZ` 400000 -> 100000 (SEN0540 vốn chạy 100 kHz và không bị mất). Con đo tải đọc khoảng 500 lần/giây thay vì ~1000.
- `/ina` thêm `sp` (con INA có thật nhưng chưa dùng). `/inaset` dùng khoá `tai|pin|acquy`. Serial: `>dong_mA`, `>ap_V` giờ là của tải.
- Web: "Công suất tải", báo con INA nào mất và gợi ý chỗ kiểm tra, ghi nhật ký lúc mất / có lại, CSV thêm 3 cột ắc quy ở cuối.

## 01/01/2027 — Tự dò chân SDA/SCL, dòng có dấu âm dương
Yêu cầu: "chương trình tự dò chân INA luôn, dòng nhận tín hiệu âm dương luôn, kiểu tự dò SDA SCL luôn".
Backup: `_backup/2027-01-01_truoc_tu_do_chan/`.
- `inaFindBus()`: thử SDA 26 / SCL 25, rồi đảo ngược 2 dây, rồi mọi cặp trong `I2C_PIN_CANDIDATES` (26, 25, 5, 15). Nhận khi có INA hoặc SEN0540 trả lời.
  Chạy lúc khởi động và khi ~10 s không thấy cảm biến nào. Chân công tắc hành trình đang bật thì bỏ qua. SDA bị giữ thấp thì gửi 9 xung SCL để gỡ kẹt.
- Dòng vốn đọc có dấu; thêm "Đảo dấu" cho từng con (flash `inainv`, `/inaset?a=&inv=0|1`) khi đấu ngược IN+ / IN-.
  Quy ước: tấm pin, tải dương; ắc quy dương = đang sạc, âm = đang xả. PR chỉ tính phần dương của tấm pin.
- `/ina` thêm `bus:{sda,scl,s0,c0,lo}` và `inv` ở từng con. Web hiện chân đang dùng, báo 2 dây cắm ngược, báo chân bị kéo xuống 0V, báo dòng tấm pin / tải bị âm.

## 01/01/2027 — Giao diện web theo mẫu Solplanet (D:\28.1\15_Giao_dien_Solplanet_mon_hoc)
Yêu cầu: "đây là giao diện mẫu cái nào lấy được em lấy theo giao diện này", tạm gác phần đo dòng cao, chỉ làm giao diện và điều khiển.
Backup: `_backup/2027-01-01_truoc_giao_dien_mau/src_include_docs.tgz` (include, src, README, lịch sử; không có ota_secret.h).
- Chỉ sửa các file `include/webpage*.h`. Không đổi main.cpp, điều khiển, INA, shunt, API.
- `webpage_app.h`: thanh trên và menu trái theo mẫu (điện thoại thì menu xuống dưới), 4 thẻ số liệu màu, sơ đồ dòng năng lượng có chấm chạy, 2 thanh tỷ lệ điện, biểu đồ theo màu từng nguồn.
  Ngôi nhà trong mẫu thay bằng hình tấm pin 2 trục quay theo góc encoder (hình minh hoạ, nét đứt là vị trí đích).
- Mới: trang "Điều khiển" gom hết nút điều khiển, chọn bước nhích 1/5/15°, nút DỪNG khẩn cấp ở mọi trang, biểu đồ xem 2 phút / 10 phút / 1 giờ.
- Lệnh gửi không được thì báo đỏ ngay, kể cả dừng khẩn cấp (trước đây vẫn ghi là đã dừng). Đang auto-tune mà đặt góc thì báo thay vì im lặng.
- Sửa lỗi cũ: nút "Huỷ" auto-tune bấm không có tác dụng.
- Các trang /pid /ldr /enc /pump /wifi: chỉ đổi màu theo mẫu, bỏ nền tối tự động.
- Đã biên dịch + link đủ (Arduino 2.0.17, khoảng 1,18 MB / 1,31 MB), thử từng nút với ESP32 giả lập. Chưa chạy trên board thật.

## 01/01/2027 — Sơ đồ năng lượng có vệt sáng chạy, biểu tượng mới, sơ đồ chân trong Nâng cao
Yêu cầu: "Làm cái hiệu ứng năng lượng đi từ đâu tới đâu luôn sao cho đẹp", biểu tượng theo kiểu app mẫu; "tổng hợp lại các bản sơ đồ chân của các linh kiện động cơ cảm biến các thứ vô web luôn, đưa vào phần nâng cao".
Backup: `_backup/2027-01-01_truoc_hieu_ung_so_do_chan/`.
- `webpage_app.h`: vệt sáng chạy từ nguồn tới nơi nhận, đổi màu theo nguồn cấp, ắc quy xả thì đổi chiều; biểu tượng chuyển động khi đang chạy (bánh răng, bơm, mặt trời, vạch ắc quy); một câu nói rõ điện từ đâu tới đâu. Biểu tượng tự vẽ bằng SVG.
- Nâng cao -> "Sơ đồ chân ESP32": hình 30 chân và bảng từng thiết bị kèm số đang đọc, báo khi 2 thiết bị trùng chân, có nút Tải ảnh.
- `main.cpp`: thêm `GET /pins` trả số chân trong config.h (đổi chân trong config.h thì web tự đổi theo). Không đổi phần điều khiển, INA, shunt.
- Đã biên dịch + link đủ (Arduino 2.0.17, khoảng 1,20 MB / 1,31 MB, 91%), thử lại mọi nút với ESP32 giả lập. Chưa chạy trên board thật.
- Sửa thêm cùng ngày, anh Nhân báo không thấy hiệu ứng: máy tắt "Animation effects" của Windows thì trước đây vệt sáng đứng yên, giờ vẫn chạy. Tấm pin đo ra dòng âm cũng hiện vệt sáng. Thêm nút "Chạy thử" 10 giây (không gửi lệnh, không đổi số đo).

## 01/01/2027 — Hiệu chỉnh góc bằng điện thoại, nút NGẮT to giữa màn hình
Yêu cầu: "em thêm 1 mục hiệu chỉnh đi anh sẽ dùng điện thoại canh chỉnh trục nghiêng"; "khi điều khiển xoay thì hiện cái nút ngắt to ngay giữa màn hình".
Backup: `_backup/2027-01-01_truoc_hieu_chinh_goc_nut_ngat/`.
- Trang chính -> Điều khiển -> thẻ "Hiệu chỉnh góc bằng điện thoại": nhập góc điện thoại lúc đầu, quay trục, nhập góc sau. Web báo sai số % và số xung/vòng mới = cũ x (góc web đo / góc điện thoại đo). Áp dụng cho cả 2 động cơ hoặc chỉ trục đang đo.
- `/cmd?m=&recal=<số xung/vòng>` -> `Controller::rescaleCpr()`: đổi số xung/vòng nhưng GIỮ kết quả Auto-tune (đổi đơn vị Kp, Ki, Kd, K, vmax, amax theo tỉ lệ), lưu flash, ngắt motor. Khoảng công tắc hành trình đã dò thì phải dò lại. (Đổi bằng ô "số xung/vòng" ở trang /pid vẫn như cũ: xoá Auto-tune.)
- Nút NGẮT tròn, to, giữa màn hình ở trang chính, /pid, /ldr, /enc: hiện khi ESP32 báo có motor đang được cấp PWM hoặc vừa gửi lệnh quay, tự ẩn 1,5 s sau khi motor dừng. Bấm -> `/estop` ngắt cả 2 motor bằng 1 lệnh (tắt chạy tay, bám sáng, auto-tune, dò công tắc), không đụng tới bơm.
- `/data` (trong `st`), `/ldrdata`, `/encdata` thêm `run`: bit 0 = motor 1 đang quay, bit 1 = motor 2.
- Đã biên dịch main.cpp + controller.cpp (Arduino 2.0.17), thử thẻ hiệu chỉnh và nút NGẮT với ESP32 giả lập ở trang chính, /pid, /ldr. Trang /enc chưa thử được vì bản giả lập không có /encdata. Chưa chạy trên board thật.

## 01/01/2027 — Giám sát và điều khiển từ xa qua Internet
Yêu cầu: "esp32 tự kết nối với mạng nhà sau đó anh đi xa dùng 4g hay mạng khác vẫn giám sát và điều khiển được".
Backup: `_backup/2027-01-01_truoc_giam_sat_tu_xa/`.
- **Lần này phải nạp bằng cáp USB 1 lần (`NAP_CODE.bat usb`)**: code khoảng 1,40 MB, vượt vùng 1,25 MB cũ, nên `platformio.ini` đổi sang `min_spiffs.csv` (2 vùng 1,9 MB, 71%). Thông số đã lưu vẫn giữ, lần sau lại nạp qua WiFi được.
- Mới `cloud.h/.cpp` (MQTT + TLS bằng thư viện có sẵn trong ESP-IDF, không thêm thư viện ngoài), `webpage_cloud.h` (trang `/cloud`), `remote_gate.h` (danh sách lệnh được phép từ xa), `docs/index.html` (trang đăng nhập, tải giao diện từ chính ESP32). Cách dùng: README mục 7c.
- Chọn EMQX Serverless vì HiveMQ Cloud bỏ gói miễn phí từ 31/12/2026, còn Firebase cần 2 kết nối TLS cùng lúc nên tốn gấp đôi RAM.
- `main.cpp`: `Req` thêm đường `cloud`; `handleCloudRequest()` kiểm tra quyền, góc, lệnh trễ quá 5 giây; `cloudTick()` dừng động cơ / bơm khi mất liên lạc. `/data` thêm `known` (từ lúc bật nguồn đã biết góc thật chưa).
- Tài khoản nhập trên web, lưu trong flash, không nằm trong code.
- Đã biên dịch + link đủ. Đã chạy main.cpp, controller.cpp, tracker.cpp, cloud.cpp thật trên PC với phần cứng giả lập và máy chủ MQTT thử: 33 mục đều đạt. `sim/test_remote_gate.cpp` thử riêng bộ lọc lệnh. CHƯA chạy trên board thật và chưa nối EMQX thật (RAM còn lại khi bật TLS xem ở trang `/cloud`).

## 02/01/2027 — INA219 + 3 điện trở 0,1 Ω (đo tới 12,8 A), chỉnh theo VOM trên web
Yêu cầu: "anh hiện tại đã đổi hết ina219 sang ina219 + 3 cái điện trở 0.1 ohm … em cập nhật code nhé".
Backup: `_backup/2027-01-02_truoc_ina219_3_dien_tro/`.
- `config.h`: điện trở đo 0,1 -> 0,025 Ω (R100 song song 3 con 0,1 Ω). Riêng 0x45 (tấm pin) = 0,0193 Ω vì sáng 02/01 VOM chỉ 0,57 A còn INA báo 0,44 A.
  Gán mặc định đổi theo sơ đồ đang dùng: tải 0x44, tấm pin 0x45, ắc quy 0x40. Cách gán đã lưu trên web vẫn thắng.
- Web, Nâng cao -> Gán cảm biến INA: thêm cột "Điện trở đo" và ô "Chỉnh theo đồng hồ VOM" cho từng con, lưu flash (`inash<địa chỉ>`). API: `/inaset?a=&vom=<A>`, `/inaset?a=&sh=<Ω>` (0 = về config.h). `/ina` thêm `sh`, `sd`.
- INA219 của tấm pin và ắc quy lấy trung bình 128 mẫu (68 ms) cho số đỡ nhảy; con tải vẫn đọc nhanh để bắt dòng đỉnh.
- Con ắc quy và con tải CHƯA so với VOM. Độ lệch 23% của con tấm pin lớn hơn sai số 5% của điện trở, nên 2 con kia cũng cần chỉnh.
- Yêu cầu thêm cùng ngày: "cho tự dò địa chỉ ina nếu không tìm được". Trước chỉ dò 0x40, 0x41, 0x44, 0x45; giờ dò cả 0x40..0x4F. Dòng nào không thấy con đã gán
  ~6 giây thì tự lấy con INA khác chưa dùng, web báo "Tự dò" và có nút "Giữ cách gán này" (`/inaset?keep=1`). Con cũ có lại thì tự trả về. Chưa bấm giữ thì không ghi flash.
- Yêu cầu thêm tối 02/01: "tụi anh đổi chân hết rồi nên bây giờ dòng mặc định sẽ là dòng âm - thêm mục tự xét dòng âm dương luôn thì tốt".
  Backup: `_backup/2027-01-02_truoc_chieu_dong/`. `config.h`: `INA_INV_DEFAULT 1` (mặc định đảo dấu cả 3 con); lựa chọn đảo dấu lưu từ bản cũ bị bỏ vì dây đã đấu lại.
  Web: cột "Chiều dòng" cho từng con: Tự động / Thuận / Đảo (`/inaset?a=&dir=auto|0|1`, flash `inadir`). Tự động: tấm pin và tải âm quá 0,1 A trong 3 giây thì tự đảo.
  Ắc quy có 2 chiều thật nên phải so với tấm pin và tải, chỉ tự đảo khi một bên áp đảo (hơn 5 W và hơn 4 lần bên kia) và số khớp nhau trong 10 giây. Mỗi con tự đảo tối đa 3 lần từ lúc bật nguồn.
