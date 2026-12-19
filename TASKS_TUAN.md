# CHECKLIST NHIỆM VỤ — NGUYỄN PHẠM ANH TUẤN

- **Đề tài:** Ứng dụng thi trắc nghiệm trực tuyến (TCP User-Defined Protocol)
- **Tỷ trọng điểm:** **7.0 / 20 điểm** (5/13 mục barem: `#1`, `#6`, `#10`, `#11`, `#13`)
- **Tài liệu gốc:** `Overview.md`

---

## 0. Chuẩn bị & Phối hợp nhóm (Trước khi code)

- [ ] Kéo Project Base mới nhất từ nhánh `main` và tạo nhánh làm việc riêng (ví dụ: `feat/tuan-exam-framing-log`).
- [ ] Build thử trên WSL/Linux bằng `make` và chạy thử `server_app` + `client_app` để nắm rõ luồng chạy hiện tại.
- [ ] Thống nhất với **Nguyễn Sỹ Vinh** về việc tách file để tránh xung đột Git (Merge Conflict) ở `server/exam_handler.c` và `server/storage.c`:
  - [ ] Cân nhắc tách phần nạp/trộn ngân hàng câu hỏi sang `server/question_bank.h/.c`.
  - [ ] Cập nhật `Makefile` nếu thêm file `.c` mới.
- [ ] Đọc kỹ `common/protocol.h`, `common/types.h` và định dạng gói tin (`|`, `;`, `~`, `,`, `:`).

---

## 1. Mục #1 — Xử lý truyền dòng TCP (1.0 điểm)
**File phụ trách:** `common/framing.h`, `common/framing.c` *(tiếp quản từ Project Base)*

- [x] Đọc hiểu kỹ cơ chế `LineBuffer` (`MAX_LINE_LEN = 16384`), `lb_init()`, `lb_recv_data()`, `lb_pop_line()`, `send_all()`, `send_line()`.
- [x] Kiểm tra xử lý ký tự kết thúc dòng `\n` và hỗ trợ cả `\r\n` (khi test bằng `nc` / Windows).
- [x] Kiểm tra cơ chế dịch bộ đệm dư bằng `memmove()` sau khi tách dòng (tránh mất dữ liệu khi dính gói).
- [x] Đảm bảo xử lý an toàn trường hợp gói đề thi kích thước lớn (4–16KB) ở `START_PRACTICE`, `START_EXAM`, `SUBMIT_EXAM` không bị tràn buffer hay cắt ngang bản tin.
- [x] Kiểm thử **TC01 (Dính gói tin - Sticky packets):** gửi 1 lần `"LOGIN|...\nLIST_ROOMS\n"` và xác nhận Server tách xử lý đủ 2 lệnh độc lập.
- [x] Kiểm thử **TC02 (Phân mảnh gói tin - Partial packet):** gửi nửa lệnh, chờ vài giây rồi gửi phần còn lại kèm `\n`, xác nhận Server không treo các Client khác và chỉ xử lý khi đủ `\n`.

---

## 2. Mục #6 — Ngân hàng câu hỏi & Chế độ Luyện tập (1.0 điểm)
**File phụ trách:** `data/questions.txt`, `server/storage.c`, `server/question_bank.h/.c`, `server/exam_handler.c`

### 2.1. Ngân hàng câu hỏi & Nạp dữ liệu
- [x] Mở rộng `data/questions.txt` từ 10 câu mẫu lên **40–50 câu hỏi** chuẩn định dạng:
  `id|question_text|option_A|option_B|option_C|option_D|correct_answer`
- [x] Kiểm tra toàn bộ câu hỏi trong `data/questions.txt` **không chứa** các ký tự phân tách `|`, `;`, `~` và đáp án đúng chỉ thuộc `{A, B, C, D}`.
- [x] Cài đặt hàm `storage_load_questions()` trong `server/storage.c` để đọc file câu hỏi lên RAM.
- [x] Gọi nạp ngân hàng câu hỏi trong `exam_init()` khi Server khởi động.

### 2.2. Xử lý lệnh Luyện tập trên Server
- [x] Cài đặt thuật toán trộn ngẫu nhiên **Fisher–Yates** để chọn $K$ câu hỏi không trùng lặp từ ngân hàng câu hỏi.
- [x] Cài đặt hàm đóng gói `<ds_cau_hoi>` theo đúng quy ước `<q_id>~<noi_dung>~<A>~<B>~<C>~<D>` nối bằng `;` (**tuyệt đối không gửi kèm đáp án đúng**).
- [x] Xử lý lệnh `START_PRACTICE|<num_q>|<duration_sec>`:
  - [x] Kiểm tra tham số hợp lệ (`num_q > 0`, `num_q <= tổng số câu`, `duration_sec > 0`), nếu sai trả `400|INVALID_QUESTION_COUNT` hoặc `400|INVALID_PARAMS`.
  - [x] Tạo phiên luyện tập với `practice_id`, lưu danh sách câu hỏi đã chọn.
  - [x] Trả về `200|PRACTICE_STARTED|<practice_id>|<duration_sec>|<num_q>|<ds_cau_hoi>\n`.
- [x] Xử lý lệnh `SUBMIT_PRACTICE|<practice_id>|<q1:A,q2:C,...>`:
  - [x] Kiểm tra tồn tại `practice_id` (nếu không thấy trả `404|PRACTICE_NOT_FOUND`).
  - [x] Phân tích cặp `q_id:ans` (hỗ trợ câu bỏ trống `q_id:N`), đối chiếu đáp án đúng và tính điểm.
  - [x] Trả về `200|PRACTICE_RESULT|<correct>|<total>\n` và dọn trạng thái phiên luyện tập.

---

## 3. Mục #10 — Bắt đầu bài thi & Broadcast đề (1.0 điểm)
**File phụ trách:** `server/exam_room.h`, `server/exam_handler.c`

- [x] Xử lý lệnh `START_EXAM|<room_id>`:
  - [x] Kiểm tra tồn tại phòng (`404|ROOM_NOT_FOUND`), đúng chủ phòng (`403|NOT_ROOM_HOST`), phòng đang ở trạng thái `WAITING` (`403|ROOM_ALREADY_STARTED`).
  - [x] Chuyển trạng thái phòng sang `ONGOING` và ghi nhận `start_time = time(NULL)`.
  - [x] Trộn ngẫu nhiên `num_q` câu hỏi không trùng lặp cho phòng thi và lưu bộ câu hỏi vào struct phòng.
  - [x] Khởi tạo trạng thái bài làm cho từng thí sinh trong phòng (`submitted = 0`, đáp án tạm rỗng, `score = 0`).
  - [x] **Broadcast** đồng loạt bản tin `200|EXAM_STARTED|<room_id>|<duration_sec>|<num_q>|<ds_cau_hoi>\n` tới toàn bộ thí sinh trong phòng (gồm cả chủ phòng nếu cùng dự thi).

---

## 4. Mục #11 — Nộp bài sớm, Hết giờ tự chốt & Giao diện làm bài (3.0 điểm)
**File phụ trách:** `server/exam_handler.c`, `client/exam_runner.h`, `client/exam_runner.c`

### 4.1. Phía Server (`server/exam_handler.c`)
- [x] Xử lý lệnh `SAVE_ANS|<room_id>|<q_id>:<ans>`:
  - [x] Kiểm tra phòng đang `ONGOING` và thí sinh thuộc phòng, chưa nộp bài.
  - [x] Lưu/cập nhật đáp án tạm của thí sinh cho câu `q_id`.
- [x] Xử lý lệnh `SUBMIT_EXAM|<room_id>|<q1:A,q2:C,...>` *(Nộp bài sớm)*:
  - [x] Kiểm tra phòng đang `ONGOING` (`403|ROOM_NOT_ONGOING`) và thí sinh chưa nộp (`403|ALREADY_SUBMITTED`).
  - [x] Chấm chính xác số câu đúng, lưu điểm, đánh dấu `submitted = 1` và trạng thái nộp `EARLY`.
  - [x] Trả về `200|SUBMIT_ACK|<room_id>|<correct>|<total>\n`.
- [x] Cài đặt hàm `exam_tick_check(time_t now)` *(chạy 1Hz từ vòng lặp `select()` trong `server.c`)*:
  - [x] Quét tất cả các phòng đang ở trạng thái `ONGOING`.
  - [x] Khi `now >= start_time + duration_sec`:
    - [x] Với mọi thí sinh chưa nộp (`submitted == 0`): chấm điểm dựa trên đáp án tạm đã lưu (hoặc `0` nếu chưa làm câu nào) và đánh dấu `TIMEOUT`.
    - [x] Đổi trạng thái phòng sang `FINISHED`, ghi `end_time = now`.
    - [x] Gọi hàm lưu lịch sử phòng & bảng điểm xuống `data/rooms_history.txt` (phối hợp với hàm của Vinh).
    - [x] Gửi bản tin `200|EXAM_ENDED|<room_id>|<correct>|<total>\n` tới từng thí sinh đang kết nối trong phòng.
    - [x] Ghi log sự kiện tự động chốt phòng hết giờ.

### 4.2. Phía Client (`client/exam_runner.h/.c`)
- [x] Viết hàm tách chuỗi `<ds_cau_hoi>` (theo `;` và `~`) thành mảng struct câu hỏi để hiển thị.
- [x] Cài đặt `run_practice_ui()`:
  - [x] Hiển thị câu hỏi, 4 đáp án A/B/C/D, đồng hồ đếm ngược thời gian làm bài.
  - [x] Dùng `select(STDIN_FILENO, sockfd)` với `timeout = 1s` để vừa nhận nhập liệu vừa cập nhật đếm ngược.
  - [x] Cho phép chọn/sửa đáp án, nộp bài sớm hoặc tự động gửi `SUBMIT_PRACTICE` khi đồng hồ về `0`.
  - [x] Nhận `200|PRACTICE_RESULT|<correct>|<total>` và hiển thị kết quả rõ ràng cho người dùng.
- [x] Cài đặt `run_exam_ui()`:
  - [x] Hiển thị câu hỏi + 4 đáp án và đồng hồ đếm ngược bằng `select(STDIN_FILENO, sockfd)` với `timeout = 1s`.
  - [x] Gửi `SAVE_ANS` mỗi khi thí sinh chọn đáp án (tăng độ an toàn khi rớt mạng hoặc hết giờ).
  - [x] Cho phép nộp bài sớm (`SUBMIT_EXAM`), hiển thị kết quả từ `200|SUBMIT_ACK|...`.
  - [x] Khi đồng hồ Client về `0`: tự gửi `SUBMIT_EXAM` (nếu chưa nộp).
  - [x] Lắng nghe bất đồng bộ bản tin `200|EXAM_ENDED|<room_id>|<correct>|<total>` từ Server đẩy xuống, kết thúc phiên làm bài ngay lập tức và hiển thị điểm chốt.

---

## 5. Mục #13 — Ghi log hoạt động (1.0 điểm)
**File phụ trách:** `server/logger.h`, `server/logger.c` *(tiếp quản từ Project Base)* + bổ sung lời gọi log

- [x] Đọc hiểu kỹ `server/logger.h/.c` (định dạng `[timestamp] [IP:Port] [username] CMD="..." -> code (detail)`, cơ chế `fflush()` và che mật khẩu `***`).
- [x] Đảm bảo ghi log đầy đủ ra `data/server.log` cho toàn bộ các sự kiện nghiệp vụ mới:
  - [x] Chế độ Luyện tập (`START_PRACTICE`, `SUBMIT_PRACTICE`).
  - [x] Quản lý phòng thi (đã sẵn sàng cơ chế `logger_log()`, sẽ tự động ghi đầy đủ khi ghép thêm lệnh phòng của Vinh).
  - [x] Bắt đầu thi (`START_EXAM`) và broadcast đề.
  - [x] Lưu đáp án / Nộp bài sớm (`SAVE_ANS`, `SUBMIT_EXAM`).
  - [x] Tự động chốt phòng & thu bài khi hết giờ (`EXAM_ENDED` trong `exam_tick_check()`).
- [x] Kiểm tra log không bị ghi nội dung đề thi quá dài gây vỡ định dạng log (chỉ ghi tóm tắt lệnh, mã phản hồi và chi tiết ngắn gọn; cắt gọn lệnh quá dài bằng `...` và lọc ký tự `"`/control).

---

## 6. Kiểm thử, Tích hợp & Chuẩn bị Vấn đáp

- [x] Biên dịch sạch với `make clean && make` (**0 lỗi, 0 cảnh báo** với `-Wall -Wextra`).
- [ ] Chạy thử nghiệm **1 Server + tối thiểu 3–4 Client** đồng thời (chế độ Luyện tập + Phòng thi nhiều người).
- [ ] Kiểm tra vượt qua các Test Case trọng tâm:
  - [x] **TC01:** Dính gói tin TCP (`framing.c`).
  - [x] **TC02:** Phân mảnh gói tin TCP (`framing.c`).
  - [ ] **TC08:** Không bấm nộp bài, ngồi chờ đồng hồ đếm về `0` $\rightarrow$ bài tự chốt, chấm đúng các câu đã chọn, phòng chuyển `FINISHED`.
  - [ ] **Nộp bài sớm:** Thí sinh A nộp sớm nhận `SUBMIT_ACK`, thí sinh B làm tiếp tới hết giờ nhận `EXAM_ENDED`, không bị nộp đúp (`403|ALREADY_SUBMITTED`).
- [ ] Kiểm tra rò rỉ bộ nhớ (`valgrind`) và kiểm tra an toàn chuỗi (`strncpy`/`snprintf`, tránh buffer overflow khi đề dài).
- [ ] Ôn kỹ cơ chế `framing.c`, `logger.c`, Fisher–Yates, `exam_tick_check()` 1Hz và `select(STDIN_FILENO, sockfd)` trên Client để tự tin trả lời vấn đáp.

