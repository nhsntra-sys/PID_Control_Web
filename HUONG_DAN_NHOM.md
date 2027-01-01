# Hướng dẫn cho nhóm

Kho này giữ bản code mới nhất của ESP32. Thay đổi từng ngày ghi trong [LICH_SU_THAY_DOI.md](LICH_SU_THAY_DOI.md), cách dùng và nối dây trong [README.md](README.md), sơ đồ trong thư mục `docs/`. Ảnh giao diện trong `docs/anh_giao_dien_SO_LIEU_GIA_LAP/` dùng số liệu giả lập, không phải kết quả đo.

## Lấy code

- **Chỉ xem:** mở link kho này, không cần tài khoản. Bấm **Commits** để xem ai sửa gì, lúc nào.
- **Tải về, không cần cài Git:** bấm **Code → Download ZIP**, rồi giải nén. Có bản mới thì tải lại.
- **Dùng Git:** `git clone` một lần, sau đó mỗi khi cần bản mới chạy `git pull`.

## Nạp vào ESP32

1. Cài VS Code và extension **PlatformIO IDE** (máy nào nạp code mới cần).
2. Cắm cáp USB, bấm đúp `NAP_CODE.bat`.

## Lưu ý về mật khẩu nạp qua WiFi

- File `include/ota_secret.h` chứa mật khẩu nạp qua WiFi nên không có trên GitHub. Máy nào chưa có thì `NAP_CODE.bat` tự tạo một mật khẩu mới.
- Mỗi máy một mật khẩu, còn ESP32 chỉ nhớ mật khẩu của máy nạp gần nhất. Máy khác muốn nạp thì phải cắm cáp và chạy `NAP_CODE.bat usb` một lần.
- Nhiều máy cùng nạp qua WiFi thì chép tay cùng một file `ota_secret.h` cho nhau. Đừng đưa file này lên GitHub.
