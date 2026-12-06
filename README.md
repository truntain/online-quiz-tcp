# Ứng dụng Thi Trắc Nghiệm Trực Tuyến (TCP User-Defined Protocol)

Đề tài 10 — Học phần Thực hành Lập trình mạng (2026.1).
Xem chi tiết đặc tả giao thức, kiến trúc, danh sách Project Base và phân công tại [Overview.md](Overview.md).

## Thành viên nhóm & Điểm bắt đầu (TODO)
- **Trương Thế Thành** (Nhóm trưởng): Core Server, TCP Stream Framing, Auth/Session, Logger *(Base đã chạy được: `common/`, `server/server.c`, `session.c`, `auth_handler.c`, `logger.c`)*.
- **Nguyễn Sỹ Vinh**: Mở rộng `data/questions.txt` (40–50 câu), điền các `TODO(Vinh)` trong `server/storage.c` và `server/exam_handler.c`.
- **Nguyễn Phạm Anh Tuấn**: Điền các `TODO(Tuan)` trong `client/ui_menu.c`, `client/exam_runner.c` và thay `run_raw_console()` trong `client/client.c` bằng `ui_auth_loop()` + `ui_main_loop()`.

## Yêu cầu môi trường
- Linux hoặc Windows Subsystem for Linux (WSL Ubuntu)
- `gcc`, `make`

## Biên dịch & Chạy Base (Server + Client)
```bash
make
```
- **Terminal 1 (Chạy Server):**
  ```bash
  ./server_app 8888
  ```
- **Terminal 2 & 3 (Chạy nhiều Client đồng thời):**
  ```bash
  ./client_app 127.0.0.1 8888
  ```

## Kiểm thử nhanh luồng Base
Trong cửa sổ `client_app`, nhập các lệnh mẫu:
```text
LIST_ROOMS
REGISTER|thanh_tt|123456
LOGIN|thanh_tt|123456
LOGOUT
```
Kiểm tra file log sinh tự động tại `data/server.log` và danh sách tài khoản lưu bền vững tại `data/users.txt`.

## Quy ước nhánh Git
- `main`: Chứa Project Base ổn định và các bản tích hợp đã kiểm thử.
- `feat/core-server`: Nhánh phát triển của Trương Thế Thành.
- `feat/exam-engine`: Nhánh phát triển của Nguyễn Sỹ Vinh.
- `feat/client-ui`: Nhánh phát triển của Nguyễn Phạm Anh Tuấn.
