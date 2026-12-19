# Ứng dụng Thi Trắc Nghiệm Trực Tuyến (TCP User-Defined Protocol)

Đề tài 10 — Học phần **Thực hành Lập trình mạng (2026.1)**.
Hệ thống Client–Server viết bằng **C chuẩn POSIX** sử dụng **TCP Socket** và **I/O Multiplexing (`select()`)**.

- Đặc tả chi tiết giao thức, kiến trúc, phân công & kiểm thử: [Overview.md](Overview.md)
- Kế hoạch mở rộng giao diện Web (Next.js + WS↔TCP Bridge): [docs/WEB_UI_PLAN.md](docs/WEB_UI_PLAN.md)

---

## Thành viên nhóm & Phân công đã hoàn thành (Barem 6 / 7 / 7 = 20 điểm)
- **Trương Thế Thành** (Nhóm trưởng — **6.0đ**: #2, #3, #4): Core TCP Server `select()` + timer 1s (`server/server.c`, `session.c`, `auth_handler.c`, phần `users.txt` trong `storage.c`), kết nối Client (`client/net_client.c`, `client/client.c`) và màn hình Đăng ký/Đăng nhập (`ui_auth_loop` trong `client/ui_menu.c`).
- **Nguyễn Sỹ Vinh** (**7.0đ**: #5, #7, #8, #9, #12): Module `server/room_manager.h/.c` kiểm quyền (`403`) và quản lý phòng thi (`CREATE_ROOM`, `LIST_ROOMS`, `JOIN_ROOM`, `LEAVE_ROOM`, `VIEW_RESULTS`, `room_on_disconnect_waiting()`), lưu/nạp lịch sử `rooms_history.txt` trong `server/storage.c`, và giao diện `ui_main_loop()` + phòng chờ realtime `ui_waiting_room_loop()` (`select()`) trong `client/ui_menu.c`.
- **Nguyễn Phạm Anh Tuấn** (**7.0đ**: #1, #6, #10, #11, #13): Xử lý truyền dòng TCP `common/framing.c` (#1), ngân hàng 50 câu hỏi `data/questions.txt` & `server/question_bank.h/.c`, chế độ luyện tập (`START_PRACTICE`/`SUBMIT_PRACTICE`), `START_EXAM` broadcast, `SAVE_ANS`/`SUBMIT_EXAM`/`exam_tick_check()` trong `server/exam_handler.c`, bộ làm bài đếm ngược `client/exam_runner.c`, và nhật ký hoạt động `server/logger.c`.

---

## Yêu cầu môi trường
- Linux hoặc Windows Subsystem for Linux (**WSL Ubuntu**)
- `gcc`, `make` *(nếu chưa có `make`, cài bằng `sudo apt update && sudo apt install -y make`)*

---

## Biên dịch & Khởi chạy

### 1. Biên dịch
```bash
make clean && make
```
*(Hoặc biên dịch thẳng bằng `gcc` nếu chưa cài `make`:)*
```bash
gcc -Wall -Wextra -g -Icommon -o server_app \
  common/framing.c server/server.c server/session.c server/logger.c \
  server/auth_handler.c server/storage.c server/room_manager.c \
  server/question_bank.c server/exam_handler.c

gcc -Wall -Wextra -g -Icommon -o client_app \
  common/framing.c client/client.c client/net_client.c \
  client/ui_menu.c client/exam_runner.c
```

### 2. Chạy Server, nhiều Client & Xem Log
- **Terminal 1 — Chạy Server:**
  ```bash
  ./server_app 8888
  ```
- **Terminal 2, 3, 4 — Chạy nhiều Client đồng thời:**
  ```bash
  ./client_app 127.0.0.1 8888
  ```
- **Terminal 5 (tùy chọn) — Theo dõi log realtime:**
  ```bash
  tail -F data/server.log
  ```

---

## Kiểm thử nhanh
- **Luồng đầy đủ qua giao diện CLI:**
  1. Đăng ký & Đăng nhập 2–3 tài khoản khác nhau (thử đăng nhập trùng 1 nick trên 2 cửa sổ để kiểm tra chặn `401`).
  2. Thử **Chế độ Luyện tập** (Menu `1`), chọn đáp án `A/B/C/D`, di chuyển `n`/`p`/`1-N`, bấm `s` nộp sớm hoặc chờ hết giờ.
  3. **Chế độ Phòng thi:** Client 1 tạo phòng (Menu `3`), Client 2 & 3 xem danh sách (Menu `2`) và tham gia (Menu `4`), Chủ phòng gõ `start` để broadcast đề đồng loạt; 1 thí sinh bấm `s` nộp sớm (`EARLY`), 1 thí sinh chờ hết giờ (`TIMEOUT`); sau khi kết thúc chọn Menu `5` xem bảng điểm.
- **Chế độ `--raw` (test trực tiếp giao thức & mã lỗi `401`/`403`):**
  ```bash
  ./client_app 127.0.0.1 8888 --raw
  ```
- **Test dính gói TCP (Sticky packets):**
  ```bash
  printf "LOGIN|thanh_tt|123456\nLIST_ROOMS\nLOGOUT\n" | nc -q 1 127.0.0.1 8888
  ```

Dữ liệu bền vững được lưu tự động tại `data/users.txt`, `data/rooms_history.txt` và nhật ký tại `data/server.log`.

---

## Quy ước nhánh Git
- `main`: Nhánh tích hợp chính đã hợp nhất đầy đủ mã nguồn của cả 3 thành viên.
- `vinh`: Nhánh phát triển của Nguyễn Sỹ Vinh (`room_manager`, `storage` history, `ui_menu`).
- `Tuan`: Nhánh phát triển của Nguyễn Phạm Anh Tuấn (`question_bank`, `exam_handler`, `exam_runner`, `framing`, `logger`).
