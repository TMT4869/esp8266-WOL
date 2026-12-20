# WakeLAN HTTP API

Web UI dùng các tệp trong `web/`, được PlatformIO nhúng vào firmware ở mỗi lần build. Giao diện và API cùng origin. Hook dành riêng `/api/` và chặn các method khác GET ngoài prefix này.

## Kết nối

- AP lần đầu dùng `http://192.168.4.1`. LAN dùng `http://wakelan.local` hoặc IP thật. Cổng 80 chỉ dùng trên LAN tin cậy.
- POST dùng `Content-Type: application/json`, JSON UTF-8 tối đa 1024 byte với Content-Length. Trình duyệt tự thêm độ dài khi gửi chuỗi JSON. Không dùng chunked. Gửi `{}` nếu không có tham số.
- Login trả về `{"session":"…"}`. Các lệnh khác cần header `Authorization: Bearer <session>`. Chỉ có một phiên, hết hạn sau 30 phút kể từ khi tạo, đăng nhập mới thay thế phiên cũ. Giữ token phiên trong bộ nhớ. Không đưa bí mật vào URL hay log. Tránh tự gửi lại lệnh wake khi lỗi kết nối.
- Web tự chọn EN mặc định hoặc VI và lưu lựa chọn trong trình duyệt. Trường language của API chỉ áp dụng cho Telegram. Hiển thị tên máy dưới dạng text thuần. Dùng mã result để dịch thông báo.
- ID là số nguyên không dấu 32 bit, không phải vị trí trong danh sách. Dùng chuỗi cho Telegram userId.

## Endpoints

Tất cả đường dẫn dưới đây bắt đầu bằng `/api/`.

| Method | Route | Body ví dụ | Thành công |
|---|---|---|---|
| POST | login | `{"password":"device-password"}` | 200 session |
| POST | logout | `{}` | 200 ok |
| GET | state | Không có | 200 trạng thái bên dưới |
| POST | wifi | `{"ssid":"Home","password":"wifi-password"}` | 202 checking |
| POST | hostname | `{"hostname":"office-pc"}` | 200 saved |
| POST | password | `{"password":"new-device-password"}` | 200 restarting |
| POST | telegram | `{"token":"<bot-token>","userId":"123456789","language":"en"}` | 200 saved |
| POST | device | `{"name":"Studio PC","ip":"192.168.1.24","mac":"02:4A:BC:82:66:01"}` | 200 `{"id":42}` |
| POST | device | `{"id":42,"name":"Work","ip":"192.168.1.25","mac":"02:4A:BC:82:66:01"}` | 200 `{"id":42}` |
| POST | delete | `{"id":42}` | 200 deleted |
| POST | wake | `{"id":42}` | 202 sent |
| POST | check | `{"id":42}` | 202 checking |

Ví dụ GET state sau khi đã kết nối. Dữ liệu mẫu, không chứa mật khẩu hoặc bot token.

```json
{
  "hostname": "wakelan", "ip": "192.168.1.8", "ssid": "Home",
  "wifi": "saved", "connected": true, "setup": false, "mdns": true,
  "telegramConfigured": true, "certReady": true,
  "userId": "123456789", "language": "en",
  "devices": [
    {"id":42,"name":"Studio PC","ip":"192.168.1.24","mac":"02:4A:BC:82:66:01","status":"waiting"}
  ]
}
```

## Quy ước giao diện

- Các phản hồi đơn giản có dạng `{"result":"saved"}`. GET state trả `wifi` là idle, checking, saved hoặc failed, mô tả lần thử trong phiên khởi động hiện tại. `connected` cho biết trạng thái kết nối Wi-Fi. `setup` là trạng thái AP. `telegramConfigured` và `certReady` không đảm bảo bot đang online.
- SSID 1–32 byte, khóa Wi-Fi 8–63 byte hoặc rỗng cho mạng mở. Thử trước khi lưu. Gửi cấu hình Telegram và máy trước khi chuyển Wi-Fi nếu muốn. Lúc đổi Wi-Fi, phiên HTTP có thể mất kết nối. Sau khi đổi mạng cần mở lại tại địa chỉ LAN.
- Hostname 1–32 ký tự ASCII a–z, 0–9 và dấu gạch ngang ở giữa. Nhập tên trần, hiển thị trước URL có đuôi .local cùng IP dự phòng. Firmware chuyển về chữ thường. Mật khẩu thiết bị 12–63 ký tự ASCII in được. Đổi mật khẩu khởi động lại bo và hủy phiên.
- Telegram dùng token từ BotFather và ID dạng chuỗi, language en hoặc vi. Gửi cả token và userId là chuỗi rỗng để tắt. Không dùng giá trị giữ chỗ thay cho token thật.
- Tối đa 10 máy. Tên 1–48 byte UTF-8. MAC unicast 6 cặp hex phân cách bởi dấu hai chấm. IP và MAC không trùng. Lệnh chỉ chạy khi IP đích cùng subnet với ESP.
- `icon` là số tùy chọn khi lưu máy. `0` là máy bàn, `1` là máy chủ và `2` là laptop. Nếu bỏ qua trường này, máy mới dùng icon máy bàn và máy đã có giữ icon hiện tại. GET state trả lại icon đã lưu.
- Sau 202, đọc lại state định kỳ 2–5 giây. `unknown` chưa kiểm tra, `waiting` đang chờ, `online` đã phản hồi ping, `no_reply` chưa xác nhận được. Đây là kết quả kiểm tra gần nhất. Cho phép gửi lại Wake sau no_reply. Wake gửi UDP rồi đợi ping tối đa khoảng 90 giây, Check chỉ ping khoảng 15 giây. Không gửi thêm khi đang chờ.
- HTTP 400 sai dữ liệu, 401 cần đăng nhập, 404 sai route hoặc máy đã bị xóa, 405 sai phương thức, 408 đọc quá hạn, 409 xung đột (busy, limit, duplicate, wifi_trial, busy_or_unavailable), 413 nội dung quá dài, 415 sai kiểu nội dung, 429 chờ 30 giây sau 5 lần sai, 431 header quá dài, 500 lỗi lưu, 503 thiếu RAM.

