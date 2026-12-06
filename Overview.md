# TỔNG QUAN & ĐẶC TẢ CHI TIẾT ĐỒ ÁN LẬP TRÌNH MẠNG

## 1. Thông tin chung & Mô tả đề tài

### 1.1. Thông tin hành chính
- **Học phần:** Thực hành Lập trình mạng (Học kỳ 2026.1)
- **Nhóm giao thức (Sheet):** `User-Defined Protocol` (Giao thức tầng ứng dụng tự định nghĩa trên nền TCP)
- **Mã số đề tài:** `10`
- **Tên đề tài:** **Xây dựng ứng dụng thi trắc nghiệm trực tuyến**
- **Số lượng sinh viên thực hiện:** 03 thành viên
- **Ghi chú đề tài:** Không có

### 1.2. Danh sách thành viên nhóm & Phân vai chính
| STT | Họ và tên | Vai trò | Mảng phụ trách chính |
| :-: | :--- | :--- | :--- |
| 1 | **Trương Thế Thành** | Nhóm trưởng | Core Server (`select()` I/O Multiplexing), TCP Stream Framing, Xác thực & Quản lý phiên (Auth/Session), Kiểm soát quyền cơ bản, Ghi log hoạt động (`server.log`) |
| 2 | **Nguyễn Sỹ Vinh** | Thành viên | Lưu trữ bền vững (File/DB Storage), Ngân hàng câu hỏi, Nghiệp vụ Luyện tập & Phòng thi, Thuật toán trộn đề, Chấm điểm & Bộ kiểm tra hết giờ trên Server |
| 3 | **Nguyễn Phạm Anh Tuấn** | Thành viên | Ứng dụng Client, Giao diện điều hướng CLI/TUI, Màn hình Phòng chờ thời gian thực, Giao diện làm bài tích hợp bộ đếm ngược (`select()` stdin + socket) & Tự động nộp bài |

### 1.3. Nguyên văn mô tả của giảng viên
> **Các chức năng cần cung cấp:**
> - Đăng ký tài khoản mới
> - Đăng nhập vào tài khoản để sử dụng
> - **Chế độ luyện tập:** Trong chế độ này, người dùng làm các bài thi luyện tập với số lượng câu hỏi và thời gian làm bài nhất định. Sau khi hoàn thành bài thi, ứng dụng thông báo số câu trả lời đúng
> - **Chế độ thi:**
>   - Người dùng có thể tạo phòng thi mới, thiết lập số câu hỏi và thời gian thi cho phòng thi. Người dùng có thể quyết định bắt đầu thi ở thời điểm bất kỳ cho phòng thi
>   - Xem danh sách các phòng thi và trạng thái của mỗi phòng (chưa bắt đầu, đang diễn ra, đã kết thúc).
>   - Tham gia vào một phòng thi khi phòng thi chưa bắt đầu
>   - Xem kết quả thi của các phòng thi đã kết thúc
>   - Khi bắt đầu thi, server sẽ gửi lại cho người dùng đề thi bao gồm các câu hỏi thi.
>   - Người dùng có thể nộp bài sớm trước khi thời gian thi kết thúc.
>   - Sau khi hết giờ thi, server thông báo số câu trả lời đúng cho người thi tương ứng.

---

## 2. Yêu cầu chi tiết & Barem tính điểm (Tổng: 20 điểm)

| STT | Nguyên văn yêu cầu của giảng viên | Điểm | Giải thích tiêu chí đạt điểm tối đa | Phụ trách chính |
| :-: | :--- | :-: | :--- | :--- |
| **1** | **Xử lý truyền dòng** | **1.0** | Xử lý triệt để hiện tượng phân mảnh (fragmentation) và dính gói tin TCP (sticky packets) bằng ký tự kết thúc dòng `\n` (hỗ trợ cả `\r\n`) kết hợp bộ đệm đọc riêng cho từng socket trên cả Client và Server. | Trương Thế Thành |
| **2** | **Cài đặt cơ chế vào/ra socket trên server** | **2.0** | Sử dụng cơ chế **I/O Multiplexing (`select()` / `poll()`)** phục vụ đồng thời nhiều Client trên 1 tiến trình/luồng duy nhất, không bị chặn (blocking) và không treo khi Client ngắt kết nối. | Trương Thế Thành |
| **3** | **Đăng ký và quản lý tài khoản** | **2.0** | Tạo tài khoản mới, kiểm tra hợp lệ cú pháp & chống trùng `username`, lưu trữ bền vững xuống file/DB (tắt bật lại Server không mất tài khoản). | Trương Thế Thành & Nguyễn Sỹ Vinh |
| **4** | **Đăng nhập và quản lý phiên** | **2.0** | Xác thực tài khoản/mật khẩu, gắn phiên (`session`) với `sockfd`, chặn đăng nhập trùng 1 tài khoản trên 2 Client cùng lúc, dọn dẹp phiên sạch sẽ khi `LOGOUT` hoặc đứt kết nối đột ngột (`Ctrl+C`). | Trương Thế Thành |
| **5** | **Kiểm soát quyền truy cập** | **1.0** | Chặn mọi lệnh nghiệp vụ nếu chưa đăng nhập (`401`); chỉ chủ phòng (người tạo phòng) mới được bắt đầu thi (`403`); không cho tham gia phòng đang diễn ra hoặc đã kết thúc (`403`). | Trương Thế Thành & Nguyễn Sỹ Vinh |
| **6** | **Tham gia chế độ luyện tập** | **1.0** | Người dùng chọn số lượng câu hỏi và thời gian làm bài, nhận đề ngẫu nhiên, làm bài, nộp bài (hoặc hết giờ tự nộp) và nhận ngay số câu trả lời đúng. | Nguyễn Sỹ Vinh & Nguyễn Phạm Anh Tuấn |
| **7** | **Tạo phòng thi** | **2.0** | Tạo phòng mới với tên phòng, số lượng câu hỏi, thời gian thi (giây); khởi tạo trạng thái mặc định là `WAITING` (*Chưa bắt đầu*) và gán người tạo làm chủ phòng (`host`). | Nguyễn Sỹ Vinh |
| **8** | **Xem danh sách phòng thi** | **1.0** | Liệt kê tất cả phòng thi kèm thông tin chi tiết (ID, tên phòng, chủ phòng, số câu, thời gian, số người tham gia) và trạng thái chính xác (*Chưa bắt đầu*, *Đang diễn ra*, *Đã kết thúc*). | Nguyễn Sỹ Vinh & Nguyễn Phạm Anh Tuấn |
| **9** | **Tham gia vào phòng thi** | **2.0** | Thí sinh chọn phòng ở trạng thái *Chưa bắt đầu* để vào phòng chờ; từ chối nếu phòng đang thi, đã kết thúc, hoặc thí sinh đang ở trong một phòng thi khác. | Nguyễn Sỹ Vinh & Nguyễn Phạm Anh Tuấn |
| **10** | **Bắt đầu bài thi** | **1.0** | Chủ phòng gửi lệnh bắt đầu $\rightarrow$ đổi trạng thái phòng sang `ONGOING` (*Đang diễn ra*), trộn ngẫu nhiên bộ câu hỏi không trùng lặp và gửi đồng loạt (broadcast) đề thi tới mọi thí sinh trong phòng. | Nguyễn Sỹ Vinh |
| **11** | **Nộp bài** | **3.0** | Hỗ trợ trọn vẹn cả 2 trường hợp: **(1)** Nộp bài sớm trước khi hết giờ và **(2)** Tự động thu/chốt bài khi hết giờ; Server chấm chính xác số câu đúng và thông báo kết quả cho từng thí sinh. | Nguyễn Sỹ Vinh & Nguyễn Phạm Anh Tuấn |
| **12** | **Xem kết quả thi của các phòng thi** | **1.0** | Cho phép truy vấn và hiển thị bảng điểm (danh sách thí sinh, số câu đúng/tổng số câu, trạng thái nộp) của các phòng có trạng thái `FINISHED` (*Đã kết thúc*), lưu bền vững trên đĩa. | Nguyễn Sỹ Vinh & Nguyễn Phạm Anh Tuấn |
| **13** | **Ghi log hoạt động** | **1.0** | Ghi đầy đủ lịch sử hoạt động theo thời gian thực (timestamp, IP:Port của Client, username, lệnh thực hiện, mã phản hồi & chi tiết) ra file `data/server.log`. | Trương Thế Thành |
| | **TỔNG CỘNG** | **20.0** | | |

---

## 3. Kiến trúc Hệ thống & Giải pháp Kỹ thuật

### 3.1. Mô hình tổng thể
Hệ thống được xây dựng bằng ngôn ngữ **C chuẩn POSIX** trên môi trường **Linux / WSL (Ubuntu)**, biên dịch bằng `gcc` qua `Makefile`, theo mô hình **Client – Server** sử dụng **TCP Socket** (`SOCK_STREAM`).

```mermaid
flowchart LR
    subgraph Clients["Nhiều Client đồng thời (CLI + select timer)"]
        C1["Client 1 (Chủ phòng)\nselect(stdin, sockfd)"]
        C2["Client 2 (Thí sinh)\nselect(stdin, sockfd)"]
        C3["Client 3 (Thí sinh)\nselect(stdin, sockfd)"]
    end

    subgraph Server["TCP Server (Single-thread I/O Multiplexing)"]
        MUX["Vòng lặp chính select()\ntimeout = 1 giây"]
        FRAMING["Stream Framing\nBộ đệm theo dòng (\\n)"]
        AUTH["Auth & Session Manager\nChống login trùng / Kiểm quyền"]
        EXAM["Exam & Room Engine\nPhòng thi, Luyện tập, Chấm điểm"]
        TIMER["Server Tick (1Hz)\nKiểm tra hết giờ các phòng"]
        LOG["Activity Logger"]
    end

    subgraph Data["Lưu trữ bền vững (data/)"]
        U[("users.txt")]
        Q[("questions.txt")]
        R[("rooms_history.txt")]
        L[("server.log")]
    end

    C1 <-->|"TCP Stream (COMMAND|...\\n)"| MUX
    C2 <-->|"TCP Stream (COMMAND|...\\n)"| MUX
    C3 <-->|"TCP Stream (COMMAND|...\\n)"| MUX

    MUX --> FRAMING
    MUX --> TIMER
    FRAMING --> AUTH
    AUTH --> EXAM
    TIMER --> EXAM
    AUTH --> LOG
    EXAM --> LOG

    AUTH <--> U
    EXAM <--> Q
    EXAM <--> R
    LOG --> L
```

### 3.2. Lý do chọn `select()` đơn luồng kết hợp `timeout = 1 giây` trên Server
1. **Không xảy ra Race Condition:** Toàn bộ danh sách phiên đăng nhập (`ClientSession`), danh sách phòng thi (`ExamRoom`), đáp án tạm và điểm số của thí sinh đều nằm trên cùng 1 luồng thực thi duy nhất, không cần khóa `mutex` phức tạp dễ gây `deadlock`.
2. **Quản lý thời gian thi chính xác trên Server:** Tham số `struct timeval tv = {1, 0}` truyền vào `select()` giúp vòng lặp thức dậy tối đa mỗi 1 giây (hoặc sớm hơn khi có gói tin). Sau mỗi nhịp lặp, Server đối chiếu `time(NULL)` hiện tại với `start_time + duration_sec` của các phòng `ONGOING`. Khi hết giờ, Server tự động chuyển phòng sang `FINISHED`, chấm điểm cho cả thí sinh chưa kịp bấm nộp và gửi thông báo kết quả đồng loạt.

### 3.3. Cơ chế chống phân mảnh & dính gói tin TCP (Stream Framing)
TCP là giao thức truyền dòng byte (byte-stream), không bảo toàn ranh giới bản tin:
- **Hiện tượng dính gói (Sticky packets):** Client gọi `send("CMD1\n")` và `send("CMD2\n")` liên tiếp $\rightarrow$ Server có thể đọc 1 lần `recv()` ra `"CMD1\nCMD2\n"`.
- **Hiện tượng phân mảnh (Fragmentation):** Server gửi đề thi dài 4KB $\rightarrow$ Client có thể phải gọi `recv()` 3–4 lần mới nhận đủ chuỗi kết thúc bằng `\n`.

**Giải pháp cài đặt trong `common/framing.c`:**
- Mỗi kết nối có một cấu trúc `LineBuffer`:
  ```c
  #define MAX_LINE_LEN 16384
  typedef struct {
      char buf[MAX_LINE_LEN];
      size_t len;
  } LineBuffer;
  ```
- Khi socket sẵn sàng đọc: gọi `recv()` nối dữ liệu mới vào `buf + len`.
- Dùng vòng lặp quét ký tự `\n` trong `buf`:
  - Mỗi khi gặp `\n`, cắt chuỗi từ đầu `buf` đến trước `\n` (nếu ký tự ngay trước `\n` là `\r` thì loại bỏ luôn `\r`), truyền bản tin hoàn chỉnh cho bộ phân tích lệnh (Command Dispatcher).
  - Dịch phần dữ liệu dư sau `\n` về đầu mảng bằng `memmove()` và tiếp tục quét cho đến khi hết ký tự `\n` trong `buf`.
- Khi gửi dữ liệu: dùng hàm `send_all(int sockfd, const char *msg, size_t len)` lặp `send()` cho tới khi đẩy hết đủ `len` byte ra kernel buffer.

### 3.4. Cấu trúc thư mục dự án (`Project/`)
```text
Project/
├── .gitignore                  # Loại trừ file build (*.o, binary) và log/runtime
├── Makefile                    # Biên dịch tự động server_app và client_app
├── Overview.md                 # Tài liệu tổng quan, đặc tả giao thức & phân công
├── README.md                   # Hướng dẫn cài đặt, biên dịch và chạy demo
├── common/
│   ├── protocol.h              # Hằng số mã phản hồi, tên lệnh, giới hạn kích thước
│   ├── types.h                 # Struct dùng chung (Question, RoomInfo...)
│   ├── framing.h               # Khai báo LineBuffer, send_line(), recv_lines()
│   └── framing.c               # Cài đặt xử lý truyền dòng TCP
├── server/
│   ├── server.c                # Hàm main(), khởi tạo socket, vòng lặp select() + timer 1s
│   ├── session.h / session.c   # Quản lý mảng ClientSession, ánh xạ sockfd <-> user
│   ├── auth_handler.h / .c     # Xử lý REGISTER, LOGIN, LOGOUT, kiểm quyền
│   ├── exam_handler.h / .c     # Xử lý Luyện tập, Phòng thi, Broadcast đề, Chấm điểm
│   ├── storage.h / storage.c   # Đọc/ghi users.txt, questions.txt, rooms_history.txt
│   └── logger.h / logger.c     # Ghi log định dạng chuẩn ra data/server.log
├── client/
│   ├── client.c                # Hàm main() phía Client, quản lý trạng thái phiên Client
│   ├── net_client.h / .c       # Kết nối TCP, gửi lệnh, đợi phản hồi / nhận sự kiện push
│   ├── ui_menu.h / ui_menu.c   # Giao diện Đăng nhập/Đăng ký, Menu chính, Phòng chờ, Bảng điểm
│   └── exam_runner.h / .c      # Giao diện làm bài + đồng hồ đếm ngược bằng select()
└── data/
    ├── users.txt               # Lưu tài khoản người dùng
    ├── questions.txt           # Ngân hàng 40-50 câu hỏi trắc nghiệm
    ├── rooms_history.txt       # Lưu thông tin & bảng điểm các phòng đã kết thúc
    └── server.log              # Nhật ký hoạt động của Server
```

---

## 4. Thiết kế Lưu trữ Dữ liệu (Data Storage Format)

Để gọn nhẹ, không phụ thuộc thư viện ngoài trên máy chấm thi, nhóm sử dụng hệ thống file văn bản UTF-8 phân tách có cấu trúc trong thư mục `data/`:

### 4.1. File tài khoản (`data/users.txt`)
Mỗi dòng biểu diễn 1 tài khoản:
```text
username|password|created_at
```
- Quy tắc `username`: Chỉ gồm chữ cái, chữ số và dấu gạch dưới (`A-Z`, `a-z`, `0-9`, `_`), độ dài `3..30` ký tự (không chứa `|`, khoảng trắng hay `\n`).
- Ví dụ:
  ```text
  thanh_tt|123456|1732900000
  vinh_ns|123456|1732900050
  tuan_npa|123456|1732900100
  ```

### 4.2. Ngân hàng câu hỏi (`data/questions.txt`)
Mỗi dòng biểu diễn 1 câu hỏi trắc nghiệm 4 lựa chọn:
```text
id|question_text|option_A|option_B|option_C|option_D|correct_answer
```
- `correct_answer` nhận một trong 4 ký tự: `A`, `B`, `C`, `D`.
- Không sử dụng ký tự `|`, `;`, `~` trong nội dung câu hỏi/đáp án để đảm bảo an toàn tuyệt đối khi đóng gói bản tin.
- Ví dụ:
  ```text
  1|Giao thuc nao hoat dong o tang Giao van (Transport Layer)?|IP|TCP|HTTP|ARP|B
  2|Ham nao dung de theo doi nhieu mo ta file cung luc trong C POSIX?|select()|fork()|bind()|atoi()|A
  ```

### 4.3. Lịch sử phòng thi & kết quả (`data/rooms_history.txt`)
Lưu bền vững các phòng thi đã kết thúc để khi khởi động lại Server vẫn xem được danh sách phòng cũ và kết quả thi:
- Dòng thông tin phòng (`ROOM`):
  ```text
  ROOM|room_id|room_name|host_username|num_questions|duration_sec|FINISHED|start_time|end_time
  ```
- Các dòng kết quả thí sinh thuộc phòng đó (`RESULT`):
  ```text
  RESULT|room_id|username|score|total_questions|submit_status
  ```
  *(trong đó `submit_status` là `EARLY` nếu nộp sớm hoặc `TIMEOUT` nếu hệ thống tự chốt khi hết giờ).*

### 4.4. Nhật ký hoạt động (`data/server.log`)
Mọi kết nối, ngắt kết nối và lệnh từ Client đều được ghi kèm `fflush()` ngay lập tức:
```text
[2026-11-30 08:30:12] [127.0.0.1:54322] [GUEST] CMD="LOGIN|thanh_tt|***" -> 200 (LOGIN_OK)
[2026-11-30 08:30:25] [127.0.0.1:54322] [thanh_tt] CMD="CREATE_ROOM|GiuaKyLTM|10|60" -> 200 (ROOM_ID=1)
[2026-11-30 08:31:40] [127.0.0.1:54328] [vinh_ns] DISCONNECTED (Cleaned up session & room state)
```

---

## 5. Đặc tả Giao thức Tầng Ứng dụng (Application Protocol Specification)

### 5.1. Quy tắc cú pháp chung
- **Định dạng khung tin:** `<COMMAND_OR_CODE>|<param_1>|<param_2>|...\n`
- **Phân tách trường chính:** Dấu gạch đứng `|`.
- **Phân tách phần tử danh sách (nhiều phòng / nhiều câu hỏi / nhiều kết quả):** Dấu chấm phẩy `;`.
- **Phân tách thuộc tính con trong 1 phần tử (chi tiết 1 phòng / 1 câu hỏi / 1 dòng điểm):** Dấu ngã `~`.
- **Phân tách cặp câu trả lời khi nộp bài:** Dấu phẩy `,` và dấu hai chấm `:` (dạng `q_id:ans`, ví dụ `5:A,12:C,3:D`; nếu câu bỏ trống gửi `8:N`).
- **Kết thúc bản tin:** Ký tự xuống dòng `\n`.

### 5.2. Bảng mã phản hồi chuẩn từ Server
| Mã | Ý nghĩa | Trường hợp sử dụng |
| :-: | :--- | :--- |
| `200` | **Thành công / Sự kiện hợp lệ** | Xử lý lệnh thành công hoặc bản tin chủ động từ Server (`EXAM_STARTED`, `EXAM_ENDED`, `HOST_LEFT`...) |
| `400` | **Lỗi cú pháp / Dữ liệu không hợp lệ** | Sai định dạng lệnh, thiếu tham số, trùng `username`, số câu hỏi $\le 0$ hoặc vượt quá ngân hàng câu hỏi, thời gian $\le 0$ |
| `401` | **Chưa xác thực / Sai thông tin đăng nhập** | Gọi lệnh nghiệp vụ khi chưa `LOGIN`, sai `username`/`password`, hoặc tài khoản đang đăng nhập ở nơi khác |
| `403` | **Không đủ quyền / Trạng thái không cho phép** | Không phải chủ phòng gọi `START_EXAM`, xin vào phòng đang thi/đã kết thúc, nộp bài khi phòng chưa thi hoặc đã nộp rồi, xem điểm phòng chưa kết thúc |
| `404` | **Không tìm thấy tài nguyên** | `room_id` hoặc `practice_id` không tồn tại |

### 5.3. Đặc tả chi tiết từng lệnh (Client $\leftrightarrow$ Server)

#### Nhóm A: Quản lý Tài khoản & Phiên
| STT | Chức năng | Bản tin Client gửi | Phản hồi thành công từ Server | Phản hồi lỗi tiêu biểu |
| :-: | :--- | :--- | :--- | :--- |
| 1 | Đăng ký | `REGISTER\|<user>\|<pass>\n` | `200\|REGISTER_OK\n` | `400\|USERNAME_EXISTS\n`<br>`400\|INVALID_FORMAT\n` |
| 2 | Đăng nhập | `LOGIN\|<user>\|<pass>\n` | `200\|LOGIN_OK\|<user>\n` | `401\|INVALID_CREDENTIALS\n`<br>`401\|ALREADY_LOGGED_IN\n` |
| 3 | Đăng xuất | `LOGOUT\n` | `200\|LOGOUT_OK\n` | `401\|NOT_LOGGED_IN\n` |

#### Nhóm B: Chế độ Luyện tập (Practice Mode)
| STT | Chức năng | Bản tin Client gửi | Phản hồi thành công từ Server | Phản hồi lỗi tiêu biểu |
| :-: | :--- | :--- | :--- | :--- |
| 4 | Bắt đầu luyện tập | `START_PRACTICE\|<num_q>\|<duration_sec>\n` | `200\|PRACTICE_STARTED\|<practice_id>\|<duration_sec>\|<num_q>\|<ds_cau_hoi>\n` | `401\|NOT_LOGGED_IN\n`<br>`400\|INVALID_QUESTION_COUNT\n` |
| 5 | Nộp bài luyện tập | `SUBMIT_PRACTICE\|<practice_id>\|<q1:A,q2:C,...>\n` | `200\|PRACTICE_RESULT\|<correct>\|<total>\n` | `401\|NOT_LOGGED_IN\n`<br>`404\|PRACTICE_NOT_FOUND\n` |

#### Nhóm C: Chế độ Phòng thi (Exam Room Mode)
| STT | Chức năng | Bản tin Client gửi | Phản hồi / Sự kiện từ Server | Phản hồi lỗi tiêu biểu |
| :-: | :--- | :--- | :--- | :--- |
| 6 | Tạo phòng thi | `CREATE_ROOM\|<room_name>\|<num_q>\|<duration_sec>\n` *(Người tạo tự động là chủ phòng và vào phòng chờ)* | `200\|ROOM_CREATED\|<room_id>\n` | `401\|NOT_LOGGED_IN\n`<br>`400\|INVALID_PARAMS\n`<br>`403\|ALREADY_IN_ROOM\n` |
| 7 | Xem DS phòng | `LIST_ROOMS\n` | `200\|ROOM_LIST\|<count>\|<r1>;<r2>;...\n`<br>Mỗi `<r>`: `id~name~host~num_q~duration~player_count~STATUS`<br>(`STATUS` $\in$ `{WAITING, ONGOING, FINISHED}`) | `401\|NOT_LOGGED_IN\n` |
| 8 | Vào phòng thi | `JOIN_ROOM\|<room_id>\n` | `200\|JOINED_ROOM\|<room_id>\|<room_name>\|<host>\|<num_q>\|<duration_sec>\n` | `404\|ROOM_NOT_FOUND\n`<br>`403\|ROOM_NOT_WAITING\n`<br>`403\|ALREADY_IN_ROOM\n` |
| 9 | Rời phòng chờ | `LEAVE_ROOM\|<room_id>\n` | `200\|LEFT_ROOM\|<room_id>\n`<br>*(Nếu chủ phòng rời khi `WAITING`: hủy phòng hoặc nhường quyền & báo cho các thành viên khác)* | `403\|CANNOT_LEAVE_ONGOING\n` |
| 10 | Bắt đầu thi | `START_EXAM\|<room_id>\n` *(Chỉ chủ phòng)* | **Broadcast tới mọi người trong phòng (gồm cả chủ phòng nếu cùng dự thi hoặc thí sinh):**<br>`200\|EXAM_STARTED\|<room_id>\|<duration_sec>\|<num_q>\|<ds_cau_hoi>\n` | `403\|NOT_ROOM_HOST\n`<br>`403\|ROOM_ALREADY_STARTED\n` |
| 11 | Cập nhật tạm / Nộp bài thi | - Lưu đáp án tạm (tùy chọn khi chọn từng câu): `SAVE_ANS\|<room_id>\|<q_id>:<ans>\n`<br>- Chốt nộp bài: `SUBMIT_EXAM\|<room_id>\|<q1:A,q2:C,...>\n` | - Khi nộp sớm: `200\|SUBMIT_ACK\|<room_id>\|<correct>\|<total>\n`<br>- Khi hết giờ phòng thi (Server tự chốt cho cả người chưa bấm nộp): Server gửi `200\|EXAM_ENDED\|<room_id>\|<correct>\|<total>\n` tới từng thí sinh tương ứng. | `403\|ROOM_NOT_ONGOING\n`<br>`403\|ALREADY_SUBMITTED\n` |
| 12 | Xem kết quả phòng đã kết thúc | `VIEW_RESULTS\|<room_id>\n` | `200\|ROOM_RESULTS\|<room_id>\|<room_name>\|<num_q>\|<u1~score1~status1>;<u2~score2~status2>;...\n` | `404\|ROOM_NOT_FOUND\n`<br>`403\|ROOM_NOT_FINISHED\n` |

> **Lưu ý thiết kế quan trọng cho Yêu cầu 11 (Nộp bài sớm & Hết giờ - 3 điểm):**
> 1. Mỗi khi thí sinh chọn đáp án trên giao diện hoặc khi đồng hồ Client đếm về `0`, Client gửi `SUBMIT_EXAM` (kèm `SAVE_ANS` nếu muốn an toàn khi rớt mạng giữa chừng).
> 2. Nếu thí sinh **nộp bài sớm**, Server chấm điểm ngay, đánh dấu `submitted = 1`, trả xác nhận kết quả sớm và cho phép thí sinh chờ hoặc quay về menu.
> 3. Đúng thời điểm `now >= start_time + duration_sec`, vòng lặp `select()` trên Server tự động quét phòng: thí sinh nào chưa gửi `SUBMIT_EXAM` sẽ được chấm dựa trên đáp án tạm đã ghi nhận (hoặc `0` điểm nếu chưa làm câu nào), chuyển trạng thái phòng sang `FINISHED`, lưu xuống `data/rooms_history.txt` và gửi thông báo `200|EXAM_ENDED|<room_id>|<correct>|<total>\n` về cho từng thí sinh đang kết nối. Nhờ vậy, kể cả khi Client bị đơ không tự gửi lệnh lúc hết giờ, Server vẫn chốt điểm chính xác 100%.

### 5.4. Quy ước đóng gói `<ds_cau_hoi>`
Mỗi câu hỏi gửi xuống Client **không bao giờ kèm đáp án đúng** (chống gian lận đọc gói tin bằng Wireshark):
```text
<q_id>~<noi_dung>~<dap_an_A>~<dap_an_B>~<dap_an_C>~<dap_an_D>
```
Các câu nối với nhau bằng `;`. Ví dụ đề 2 câu:
```text
200|EXAM_STARTED|1|60|2|5~Port mac dinh cua HTTP la gi?~21~22~80~443;9~Ham tao socket la gi?~socket()~open()~pipe()~dup()
```

---

## 6. Sơ đồ Luồng Hoạt động (Sequence Diagrams)

### 6.1. Luồng Đăng ký, Đăng nhập & Chặn đăng nhập trùng
```mermaid
sequenceDiagram
    actor C1 as Client 1
    actor C2 as Client 2
    participant S as Server (Auth & Session)
    participant DB as users.txt

    C1->>S: REGISTER|thanh_tt|123456\n
    S->>DB: Kiểm tra trùng & ghi thêm dòng mới
    S-->>C1: 200|REGISTER_OK\n

    C1->>S: LOGIN|thanh_tt|123456\n
    S->>S: Gắn session[fd1].user = "thanh_tt"
    S-->>C1: 200|LOGIN_OK|thanh_tt\n

    C2->>S: LOGIN|thanh_tt|123456\n
    S->>S: Phát hiện "thanh_tt" đang active ở fd1
    S-->>C2: 401|ALREADY_LOGGED_IN\n
```

### 6.2. Luồng Chế độ Thi (Tạo phòng $\rightarrow$ Phòng chờ $\rightarrow$ Thi $\rightarrow$ Nộp sớm & Hết giờ $\rightarrow$ Xem điểm)
```mermaid
sequenceDiagram
    actor Host as Chủ phòng (Client 1)
    actor P1 as Thí sinh A (Client 2)
    actor P2 as Thí sinh B (Client 3)
    participant S as Server (select + 1s timer)

    Host->>S: CREATE_ROOM|ThiGiuaKy|10|60\n
    S-->>Host: 200|ROOM_CREATED|1\n

    P1->>S: LIST_ROOMS\n
    S-->>P1: 200|ROOM_LIST|1|1~ThiGiuaKy~thanh_tt~10~60~1~WAITING\n

    P1->>S: JOIN_ROOM|1\n
    S-->>P1: 200|JOINED_ROOM|1|ThiGiuaKy|thanh_tt|10|60\n
    P2->>S: JOIN_ROOM|1\n
    S-->>P2: 200|JOINED_ROOM|1|ThiGiuaKy|thanh_tt|10|60\n

    Note over Host,P2: Cả phòng ở màn hình chờ (Client dùng select lắng nghe socket)

    Host->>S: START_EXAM|1\n
    S->>S: Đổi status = ONGOING, start_time = now, random 10 câu hỏi
    S-->>Host: 200|EXAM_STARTED|1|60|10|<ds_10_cau_hoi>\n
    S-->>P1: 200|EXAM_STARTED|1|60|10|<ds_10_cau_hoi>\n
    S-->>P2: 200|EXAM_STARTED|1|60|10|<ds_10_cau_hoi>\n

    Note over P1: Thí sinh A làm xong ở giây thứ 40 -> Nộp sớm
    P1->>S: SUBMIT_EXAM|1|1:A,4:C,7:B,...\n
    S->>S: Chấm điểm A (8/10), đánh dấu EARLY
    S-->>P1: 200|SUBMIT_ACK|1|8|10\n

    Note over P2,S: Thí sinh B chưa bấm nộp, đang lưu đáp án tạm / hết 60s
    S->>S: Vòng lặp 1s phát hiện now >= start_time + 60 -> Chốt phòng FINISHED, lưu file
    S-->>Host: 200|EXAM_ENDED|1|<score_host>|10\n
    S-->>P1: 200|EXAM_ENDED|1|8|10\n
    S-->>P2: 200|EXAM_ENDED|1|6|10\n

    P1->>S: VIEW_RESULTS|1\n
    S-->>P1: 200|ROOM_RESULTS|1|ThiGiuaKy|10|thanh_tt~9~EARLY;vinh_ns~8~EARLY;tuan_npa~6~TIMEOUT\n
```

---

## 7. Phân công Công việc Chi tiết & Lộ trình Thực hiện (14 ngày)

### 7.1. Phân chia Module cụ thể cho 3 thành viên

#### 1. Trương Thế Thành (Core Server + Framing + Auth/Session + Logger)
- **`common/protocol.h` & `common/types.h`:** Định nghĩa mã lệnh, mã lỗi, giới hạn hằng số dùng chung cho cả nhóm.
- **`common/framing.h/.c`:** Viết bộ đệm dòng `LineBuffer`, hàm `recv_next_line()` và `send_line()` xử lý triệt để dính/phân mảnh gói TCP (dùng chung cho cả Server và Client).
- **`server/server.c`:** Khởi tạo TCP listening socket (`SO_REUSEADDR`), vòng lặp `select()` với `timeout = 1s`, gọi bộ định tuyến lệnh (dispatcher) và gọi hàm `exam_tick_check()` mỗi giây.
- **`server/session.h/.c` & `server/auth_handler.h/.c`:** Quản lý mảng kết nối `ClientSession`, xử lý `REGISTER`, `LOGIN`, `LOGOUT`, chặn đăng nhập trùng tài khoản, tự động thu hồi phiên khi Client ngắt kết nối đột ngột (`recv() <= 0`), hàm middleware kiểm tra đã đăng nhập.
- **`server/logger.h/.c`:** Ghi nhật ký chuẩn hóa ra `data/server.log` (che mật khẩu khi log lệnh `LOGIN`/`REGISTER`).

#### 2. Nguyễn Sỹ Vinh (Storage + Ngân hàng câu hỏi + Nghiệp vụ Luyện tập & Phòng thi)
- **`data/questions.txt`:** Biên soạn bộ dữ liệu mẫu 40–50 câu hỏi trắc nghiệm chuẩn định dạng (về Lập trình mạng / Hệ điều hành / Ngôn ngữ C).
- **`server/storage.h/.c`:** Đọc `questions.txt` lên RAM khi khởi động Server; đọc/ghi bền vững `users.txt` và `rooms_history.txt`.
- **`server/exam_handler.h/.c`:**
  - Thuật toán trộn mảng Fisher–Yates chọn $K$ câu hỏi ngẫu nhiên không trùng lặp.
  - Xử lý `START_PRACTICE`, `SUBMIT_PRACTICE`.
  - Quản lý vòng đời phòng thi (`WAITING` $\rightarrow$ `ONGOING` $\rightarrow$ `FINISHED`): `CREATE_ROOM`, `LIST_ROOMS`, `JOIN_ROOM`, `LEAVE_ROOM`, `START_EXAM` (broadcast đề thi), `SAVE_ANS`, `SUBMIT_EXAM`, `VIEW_RESULTS`.
  - Xử lý trường hợp thí sinh hoặc chủ phòng bị rớt mạng giữa chừng (`on_client_disconnect_exam_cleanup`).
  - Hàm `exam_tick_check(time_t now)`: Kiểm tra các phòng đang thi quá thời gian để tự động thu bài, chấm điểm, gửi `EXAM_ENDED` và lưu kết quả xuống file.

#### 3. Nguyễn Phạm Anh Tuấn (Client Core + UI Menu + Phòng chờ & Bộ đếm ngược làm bài)
- **`client/client.c` & `client/net_client.h/.c`:** Kết nối tới Server qua IP/Port dòng lệnh (`./client 127.0.0.1 8888`), tích hợp `framing.c` để gửi/nhận dòng tin an toàn.
- **`client/ui_menu.h/.c`:**
  - Màn hình Chào mừng (Đăng nhập / Đăng ký / Thoát).
  - Menu Chính sau đăng nhập (Chế độ luyện tập, Tạo phòng thi, Xem danh sách phòng thi, Tham gia phòng thi, Xem kết quả các phòng đã kết thúc, Đăng xuất).
  - Màn hình Phòng chờ: Chủ phòng có lựa chọn bấm `START_EXAM` hoặc hủy phòng; Thí sinh dùng `select()` vừa chờ bản tin `EXAM_STARTED` từ Server vừa cho phép nhấn phím rời phòng chờ (`LEAVE_ROOM`).
- **`client/exam_runner.h/.c`:**
  - Phân tách chuỗi `<ds_cau_hoi>` và hiển thị từng câu hỏi rõ ràng, cho phép chọn/đổi đáp án `A/B/C/D`, xem lại danh sách câu đã làm và nộp bài sớm.
  - Sử dụng `select()` kết hợp `STDIN_FILENO` và `sockfd` với `timeout = 1s` để cập nhật thời gian còn lại, tự động gửi `SUBMIT_EXAM` ngay khi đồng hồ đếm ngược chạm `0` hoặc nhận ngay bản tin `EXAM_ENDED` từ Server.

---

### 7.2. Lộ trình thực hiện theo 3 giai đoạn

#### Giai đoạn 1: Khởi tạo & Chốt đặc tả (Ngày 1 – Ngày 2)
- [x] Khởi tạo cấu trúc thư mục (`common/`, `server/`, `client/`, `data/`), `.gitignore`, `README.md` và `Makefile` build cả `server_app` và `client_app`.
- [x] Chốt `common/protocol.h` + `common/types.h` (tên lệnh, ký tự phân tách `|`, `;`, `~`, mã lỗi, struct dùng chung).
- [x] Thành hoàn thành `common/framing.c` để cả Server và Client có sẵn hàm đọc/ghi dòng `\n`.
- [x] Thành dựng xong toàn bộ **Project Base** cho cả 3 thành viên (Server chạy được Auth/Session/Log + stub `TODO(Vinh)`, Client chạy được kết nối console realtime + stub `TODO(Tuan)`, và 10 câu hỏi mẫu trong `data/questions.txt`).
- [ ] Vinh mở rộng file dữ liệu mẫu `data/questions.txt` từ 10 câu lên tối thiểu 40–50 câu hỏi.
- [ ] Nghiệm thu build `make` trên WSL/Linux và push Project Base lên nhánh `main` để 3 thành viên tách nhánh.

#### Giai đoạn 2: Phát triển song song 3 nhánh (Ngày 3 – Ngày 10)
- [ ] **Ngày 3 – 5:**
  - Thành: Xong khung `server.c` (`select()`), `session.c`, `logger.c` và cụm lệnh `REGISTER`, `LOGIN`, `LOGOUT`.
  - Vinh: Xong `storage.c` và chế độ luyện tập (`START_PRACTICE`, `SUBMIT_PRACTICE`).
  - Tuấn: Xong khung `client.c`, màn hình Đăng ký/Đăng nhập và Menu chính.
- [ ] **Ngày 6 – 10:**
  - Thành: Tích hợp dispatcher với module của Vinh, kiểm tra xử lý ngắt kết nối đột ngột và kiểm quyền (`401`/`403`).
  - Vinh: Hoàn thiện toàn bộ nghiệp vụ phòng thi (`CREATE_ROOM`, `LIST_ROOMS`, `JOIN_ROOM`, `START_EXAM`, `SUBMIT_EXAM`, `VIEW_RESULTS`) và bộ đếm hết giờ `exam_tick_check()`.
  - Tuấn: Hoàn thiện màn hình Phòng chờ realtime, màn hình Làm bài có đếm ngược (`exam_runner.c`) và màn hình Bảng xếp hạng điểm.

#### Giai đoạn 3: Tích hợp, Kiểm thử ngoại lệ & Viết báo cáo (Ngày 11 – Ngày 14)
- [ ] **Ngày 11 – 12:** Ghép nối toàn hệ thống; chạy thử nghiệm 1 Server với 4–5 cửa sổ Terminal Client cùng lúc.
- [ ] **Ngày 13:** Chạy bộ kiểm thử Edge Cases (bảng mục 9 bên dưới), vá lỗi rò rỉ bộ nhớ (`valgrind`) và lỗi biên chuỗi C (`strncpy`/`snprintf`).
- [ ] **Ngày 14:** Hoàn thiện Báo cáo đồ án (Mô tả bài toán, Kiến trúc, Đặc tả giao thức, Sequence Diagrams, Ảnh chụp màn hình demo & Log thực tế) và chuẩn bị kịch bản demo vấn đáp cho 3 thành viên.

---

## 8. Danh sách Thành phần Project Base (Đã khởi tạo cho cả 3 thành viên)

Toàn bộ **Project Base** (khung thư mục, `Makefile`, giao ước `common/`, khung Server, khung Client và dữ liệu mẫu) đã được khởi tạo xong để cả 3 thành viên kéo từ nhánh `main` về và phát triển song song theo các điểm đánh dấu `TODO(Vinh)` và `TODO(Tuan)`.

### 8.1. Nhóm 1: Cấu hình Repository & Build
| File | Mục đích & Nội dung đã tạo | Trạng thái |
| :--- | :--- | :---: |
| `.gitignore` | Bỏ qua `build/`, `*.o`, `server_app`, `client_app`, và các file sinh lúc chạy (`data/server.log`, `data/users.txt`, `data/rooms_history.txt`). | **Đã tạo** |
| `Makefile` | Biên dịch chuẩn `gcc -Wall -Wextra -g -Icommon`, sinh 2 binary `server_app` và `client_app`, có sẵn `all`, `server`, `client`, `clean`, `run-server`, `run-client`. | **Đã tạo** |
| `README.md` | Hướng dẫn môi trường WSL/Linux, lệnh `make`, lệnh chạy Server/Client, danh sách `TODO` cho từng thành viên và quy ước nhánh Git. | **Đã tạo** |

### 8.2. Nhóm 2: Tầng giao ước dùng chung (`common/`) — *Thành phụ trách*
| File | Nội dung đã cài đặt | Trạng thái |
| :--- | :--- | :---: |
| `common/protocol.h` | Toàn bộ hằng số: `DEFAULT_PORT (8888)`, `MAX_LINE_LEN (16384)`, `MAX_CLIENTS (64)`, `MAX_ROOMS (50)`, `MAX_QUESTIONS (200)`, ký tự phân tách (`\|`, `;`, `~`, `,`, `:`), tên 13 lệnh và mã phản hồi (`200`, `400`, `401`, `403`, `404`). | **Hoàn chỉnh** |
| `common/types.h` | Các `enum` & `struct` dùng chung: `RoomStatus`, `SubmitStatus`, `Question`, `RoomSummary`, `ResultEntry`. | **Hoàn chỉnh** |
| `common/framing.h` & `common/framing.c` | Cấu trúc `LineBuffer` và các hàm `lb_init()`, `lb_recv_data()`, `lb_pop_line()`, `send_all()`, `send_line()` xử lý triệt để dính/phân mảnh gói TCP theo `\n` (hỗ trợ `\r\n`). | **Hoàn chỉnh** |

### 8.3. Nhóm 3: Khung Server (`server/`) — *Thành (Core/Auth/Log) & Vinh (Storage/Exam)*
| File | Nội dung đã cài đặt & Việc cần làm tiếp | Trạng thái |
| :--- | :--- | :---: |
| `server/server.c` | Khởi tạo socket (`SO_REUSEADDR`, bỏ qua `SIGPIPE`), vòng lặp `select()` với `timeout = 1s`, tách dòng bằng `framing.c`, kiểm quyền `401\|NOT_LOGGED_IN`, gọi `exam_tick_check()` mỗi giây và dọn phiên khi ngắt kết nối. | **Chạy được** |
| `server/session.h/.c` | Quản lý mảng `ClientSession`, tìm theo `sockfd` và `username`, dọn dẹp sạch khi ngắt kết nối. | **Hoàn chỉnh** |
| `server/logger.h/.c` | Ghi nhật ký chuẩn hóa ra `data/server.log` kèm `fflush()`, tự động che mật khẩu `***` với lệnh `LOGIN`/`REGISTER`. | **Hoàn chỉnh** |
| `server/auth_handler.h/.c` | Xử lý `REGISTER`, `LOGIN` (kiểm tra hợp lệ + chặn đăng nhập trùng 2 nơi), `LOGOUT`. | **Chạy được** |
| `server/storage.h/.c` | Đã cài đặt đọc/ghi `data/users.txt` để test Auth ngay; giữ stub `TODO(Vinh)` cho `storage_load_questions()`, `storage_append_room_history()`, `storage_load_room_history()`. | **Base + `TODO(Vinh)`** |
| `server/exam_handler.h/.c` | Chốt sẵn 4 chữ ký hàm `exam_init()`, `handle_exam_command()`, `exam_tick_check()`, `exam_on_disconnect()` (tạm trả `400\|NOT_IMPLEMENTED` để Vinh điền nghiệp vụ). | **Stub + `TODO(Vinh)`** |

### 8.4. Nhóm 4: Khung Client (`client/`) — *Tuấn phát triển tiếp*
| File | Nội dung đã cài đặt & Việc cần làm tiếp | Trạng thái |
| :--- | :--- | :---: |
| `client/net_client.h/.c` | Kết nối TCP `net_connect()`, gửi dòng `net_send_cmd()`, đọc dòng `net_recv_line()` dùng chung `common/framing.c`, ngắt kết nối `net_disconnect()`. | **Hoàn chỉnh** |
| `client/client.c` | Nhận `<server_ip> [port]`, kết nối Server và chạy console gửi lệnh raw dùng `select(STDIN_FILENO, sockfd)` làm mẫu realtime. `TODO(Tuan)`: thay `run_raw_console()` bằng `ui_auth_loop()` + `ui_main_loop()`. | **Chạy được (Console mẫu)** |
| `client/ui_menu.h/.c` | Chốt struct `ClientContext` và chữ ký `ui_auth_loop()`, `ui_main_loop()`, `ui_waiting_room_loop()`. | **Stub + `TODO(Tuan)`** |
| `client/exam_runner.h/.c` | Chốt chữ ký `run_practice_ui()`, `run_exam_ui()` nhận trực tiếp chuỗi `<ds_cau_hoi>` từ Server. | **Stub + `TODO(Tuan)`** |

### 8.5. Nhóm 5: Thư mục dữ liệu mẫu (`data/`)
| File | Nội dung đã khởi tạo | Trạng thái |
| :--- | :--- | :---: |
| `data/.gitkeep` | Giữ thư mục `data/` luôn tồn tại trong Git. | **Đã tạo** |
| `data/questions.txt` | Đã tạo sẵn 10 câu hỏi mẫu chuẩn định dạng `id\|question\|A\|B\|C\|D\|ans`. `TODO(Vinh)`: bổ sung lên 40–50 câu. | **Đã tạo (10 câu mẫu)** |
| `data/users.txt`, `data/rooms_history.txt`, `data/server.log` | Tự động tạo rỗng khi Server khởi động (`storage_init()` & `logger_init()`). | **Tự động sinh** |

### 8.6. Tiêu chí nghiệm thu Project Base trên WSL/Linux (Definition of Done)
- [ ] Chạy `make` thành công, sinh ra `server_app` và `client_app` với **0 lỗi, 0 cảnh báo** (`-Wall -Wextra`).
- [ ] Chạy `./server_app 8888` và mở ít nhất 2 cửa sổ `./client_app 127.0.0.1 8888` kết nối đồng thời không bị treo.
- [ ] Thử `REGISTER`, `LOGIN` trùng 2 cửa sổ, `LIST_ROOMS` khi chưa login (`401`) và kiểm tra `data/server.log` + `data/users.txt`.
- [ ] Đóng đột ngột 1 Client bằng `Ctrl+C` $\rightarrow$ Server ghi nhận ngắt kết nối, dọn `ClientSession` và không bị crash.
- [ ] Push toàn bộ Project Base lên nhánh `main` để 3 thành viên tạo nhánh riêng bắt đầu Giai đoạn 2.

---

## 9. Kịch bản Kiểm thử & Các ca ngoại lệ cần vượt qua khi Vấn đáp

| Mã TC | Tình huống kiểm thử (Test Case) | Cách thực hiện | Kết quả kỳ vọng (Ăn trọn điểm) |
| :-: | :--- | :--- | :--- |
| **TC01** | **Dính gói tin TCP (Sticky packets)** | Dùng script/netcat gửi 1 lần `send()` chuỗi `"LOGIN|thanh_tt|123456\nLIST_ROOMS\n"` | Server tách chính xác thành 2 lệnh độc lập, phản hồi lần lượt `200\|LOGIN_OK...` rồi `200\|ROOM_LIST...`. |
| **TC02** | **Phân mảnh gói tin TCP (Partial packet)** | Dùng `nc` gõ `"LOGIN|thanh_tt|"` (chưa xuống dòng), nghỉ 2 giây rồi gõ tiếp `"123456\n"` | Server không bị treo các Client khác; chỉ xử lý lệnh khi nhận đủ ký tự `\n`. |
| **TC03** | **Đăng nhập trùng 1 tài khoản ở 2 nơi** | Client 1 đăng nhập `thanh_tt`, mở Client 2 đăng nhập tiếp `thanh_tt` | Client 2 bị từ chối với mã `401\|ALREADY_LOGGED_IN\n`; phiên Client 1 không bị ảnh hưởng. |
| **TC04** | **Chưa đăng nhập gọi lệnh nghiệp vụ** | Dùng `nc` kết nối tới cổng Server và gõ thẳng `CREATE_ROOM|Test|5|30\n` | Server chặn ngay và trả `401\|NOT_LOGGED_IN\n`, ghi vào `server.log`. |
| **TC05** | **Client tắt đột ngột (`Ctrl+C`)** | Thí sinh đang đăng nhập / đang trong phòng thi bấm `Ctrl+C` tắt cửa sổ Client | Server không bị crash (bắt `SIGPIPE` hoặc bỏ qua `MSG_NOSIGNAL`), giải phóng `session`, cho phép tài khoản đó đăng nhập lại ngay. |
| **TC06** | **Giả mạo quyền chủ phòng** | Thí sinh thường (không phải người tạo phòng) gửi lệnh `START_EXAM\|1\n` | Server từ chối với `403\|NOT_ROOM_HOST\n`. |
| **TC07** | **Xin vào phòng đang thi / đã kết thúc** | Phòng 1 đã bấm `START_EXAM`, Client 3 gửi `JOIN_ROOM\|1\n` | Server từ chối với `403\|ROOM_NOT_WAITING\n`. |
| **TC08** | **Không bấm nộp bài – Ngồi chờ hết giờ** | Thí sinh làm được vài câu (hoặc để trống), để nguyên màn hình chờ đồng hồ đếm về `0` | Khi hết giờ, bài thi tự động được chốt, chấm đúng số câu đã chọn và hiển thị điểm; phòng chuyển sang `FINISHED`. |
| **TC09** | **Lưu trữ bền vững sau khi tắt Server** | Đăng ký tài khoản mới, thi xong 1 phòng, tắt Server (`Ctrl+C`) rồi bật lại Server | Tài khoản mới vẫn đăng nhập được; gọi `LIST_ROOMS` và `VIEW_RESULTS` vẫn thấy phòng đã kết thúc và bảng điểm cũ. |
