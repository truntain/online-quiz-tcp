# Ứng dụng Thi Trắc Nghiệm Trực Tuyến (TCP User-Defined Protocol)

Đề tài 10 — Học phần Thực hành Lập trình mạng (2026.1).
Xem chi tiết đặc tả giao thức, kiến trúc, danh sách Project Base và phân công tại [Overview.md](Overview.md).

## Thành viên nhóm & Điểm bắt đầu (TODO — Barem 6 / 7 / 7 = 20 điểm, tách module Phương án 1)
- **Trương Thế Thành** (Nhóm trưởng — **6.0đ**: #2, #3, #4): Core Server `select()` (`server/server.c`, `session.c`, `auth_handler.c`, phần `users.txt` trong `storage.c`), kết nối Client (`client/net_client.c`, `client/client.c`) và màn hình Đăng ký/Đăng nhập (`ui_auth_loop` trong `client/ui_menu.c`).
- **Nguyễn Sỹ Vinh** (**7.0đ**: #5, #7, #8, #9, #12): Tách module `server/room_manager.h/.c` cho phân quyền (`403`) và quản lý phòng thi (`CREATE_ROOM`, `LIST_ROOMS`, `JOIN_ROOM`, `LEAVE_ROOM`, `VIEW_RESULTS`, `room_on_disconnect_waiting()`), lưu/nạp lịch sử `rooms_history.txt` trong `server/storage.c`, và hoàn thiện `ui_main_loop()` + `ui_waiting_room_loop()` (`select()` realtime) trong `client/ui_menu.c`.
- **Nguyễn Phạm Anh Tuấn** (**7.0đ**: #1, #6, #10, #11, #13): Tiếp quản & kiểm thử `common/framing.c` (#1 - chống dính/phân mảnh gói đề thi lớn), mở rộng `data/questions.txt` (40–50 câu), tách module `server/question_bank.h/.c` (nạp & trộn đề), cài đặt chế độ luyện tập (`START_PRACTICE`/`SUBMIT_PRACTICE`), `START_EXAM` broadcast, `SAVE_ANS`/`SUBMIT_EXAM`/`exam_tick_check()` trong `server/exam_handler.c`, bộ làm bài đếm ngược `client/exam_runner.c`, và hoàn thiện log nghiệp vụ trong `server/logger.c`.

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
- `feat/room-manager`: Nhánh phát triển của Nguyễn Sỹ Vinh (`room_manager`, `storage` history, `ui_menu`).
- `feat/exam-engine`: Nhánh phát triển của Nguyễn Phạm Anh Tuấn (`question_bank`, `exam_handler`, `exam_runner`, `framing`, `logger`).
