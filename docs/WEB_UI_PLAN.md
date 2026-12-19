# TÀI LIỆU KIẾN TRÚC & HƯỚNG DẪN BẢO VỆ GIAO DIỆN WEB (NEXT.JS + WS↔TCP BRIDGE)

> **Hướng dẫn đọc tài liệu cho nhóm:**
> - **PHẦN I (Mục 1 → 6):** **Bắt buộc cả nhóm đọc hiểu kỹ** để trả lời vấn đáp với giảng viên (kiến trúc, cơ chế mạng, luồng dữ liệu End-to-End, bộ câu hỏi phản biện & cách chạy demo).
> - **PHẦN II (Phụ lục A → C):** Chi tiết tổ chức code Frontend (TypeScript, React components, state UI) — **chỉ mang tính tham khảo**, không bắt buộc thuộc lòng khi bảo vệ môn Lập trình mạng.

---

# PHẦN I — TRỌNG TÂM CẦN ĐỌC HIỂU ĐỂ BẢO VỆ VẤN ĐÁP

## 1. Mục tiêu & Kiến trúc Tổng thể (Ý tưởng Cầu nối Bridge)

### 1.1. Tại sao cần `bridge.js`?
- **C Server (`./server_app`)** của đồ án dùng **Raw TCP Socket (`SOCK_STREAM`)** với giao thức văn bản tự định nghĩa kết thúc bằng `\n` (`COMMAND|param1|param2\n`).
- **Trình duyệt web (Chrome/Edge)** vì lý do bảo mật **không cho phép JavaScript mở kết nối TCP thuần** trực tiếp (trình duyệt chỉ nói chuyện được qua HTTP hoặc **WebSocket**).
- **Giải pháp:** Đặt một **Node.js Bridge siêu mỏng (`web-client/bridge/bridge.js`, ~120 dòng)** ở giữa làm ống dẫn trong suốt:
  - **Bridge làm gì?** Nhận text từ WebSocket → ghi thẳng sang TCP Socket (kèm `\n`); đọc byte-stream từ TCP Socket → cắt dòng theo `\n` → đẩy thẳng về WebSocket.
  - **Bridge KHÔNG làm gì?** Không lưu tài khoản, không lưu phòng thi, không chấm điểm, không sinh câu hỏi. **100% logic nghiệp vụ và lưu trữ vẫn nằm nguyên trên C Server**, không sửa một dòng code nào của `server/`.

### 1.2. Sơ đồ Kiến trúc (Chạy song song Web Client & C CLI Client)

```mermaid
flowchart LR
    subgraph Browsers["Trình duyệt (Next.js + TS — Port 3000)"]
        T1["Tab 1 (Chủ phòng)\n1 WebSocket"]
        T2["Tab 2 (Thí sinh A)\n1 WebSocket"]
    end

    CLI["C Client CLI\n(./client_app)"]

    subgraph Bridge["Node.js WS-TCP Bridge (Port 8080)"]
        B["Ánh xạ 1-1: 1 WS <-> 1 net.Socket\nStream Framing cắt dòng \\n"]
    end

    subgraph CServer["Backend C (WSL Ubuntu — Port 8888)"]
        S["./server_app\nselect() + 1s Timer + data/"]
    end

    T1 <-->|"WebSocket (Text)"| B
    T2 <-->|"WebSocket (Text)"| B
    B <-->|"Raw TCP Stream (\\n)"| S
    CLI <-->|"Raw TCP Stream (\\n)"| S
```

---

## 2. Toàn bộ Luồng Hoạt động End-to-End (Browser ↔ Bridge ↔ C Server)

Sơ đồ dưới đây mô tả trọn vẹn đường đi của một phiên thi từ lúc mở tab đến lúc đóng tab:

```mermaid
sequenceDiagram
    actor U as Người dùng (Tab Web)
    participant FE as Next.js (QuizContext)
    participant BR as Node Bridge (Port 8080)
    participant CS as C Server (Port 8888)

    Note over FE,CS: 1. Thiết lập kết nối 1-1
    FE->>BR: Mở WebSocket (ws://localhost:8080)
    BR->>CS: net.createConnection(127.0.0.1:8888) -> sinh sockfd mới

    Note over U,CS: 2. Đăng nhập & Tạo/Vào phòng (Request - Response)
    U->>FE: Bấm Đăng nhập (thanh_tt / 123456)
    FE->>BR: WS send: "LOGIN|thanh_tt|123456"
    BR->>CS: TCP write: "LOGIN|thanh_tt|123456\n"
    CS-->>BR: TCP send: "200|LOGIN_OK|thanh_tt\n"
    BR-->>FE: Cắt theo \n -> WS send: "200|LOGIN_OK|thanh_tt"
    FE->>U: Chuyển màn hình sang Dashboard

    Note over U,CS: 3. Bắt đầu thi & Broadcast đề bất đồng bộ (Server Push)
    U->>FE: Chủ phòng bấm "Bắt đầu thi"
    FE->>BR: "START_EXAM|1"
    BR->>CS: "START_EXAM|1\n"
    CS-->>BR: Broadcast "200|EXAM_STARTED|1|30|5|<ds_5_cau_hoi>\n" tới MỌI sockfd trong phòng
    BR-->>FE: Gom đủ TCP stream đến \n -> WS send toàn bộ gói đề
    FE->>U: Tự động chuyển cả phòng sang màn hình Làm bài + đếm ngược

    Note over U,CS: 4. Làm bài (SAVE_ANS) & Hết giờ tự chốt (EXAM_ENDED)
    U->>FE: Bấm chọn đáp án A câu 13
    FE->>BR: "SAVE_ANS|1|13:A"
    BR->>CS: "SAVE_ANS|1|13:A\n"
    CS-->>BR: "200|SAVE_ANS_OK|1|13|A\n" (ACK im lặng)

    Note over CS: Hết 30s -> vòng lặp select() 1Hz phát hiện timeout
    CS-->>BR: Push "200|EXAM_ENDED|1|4|5\n" (và lưu data/rooms_history.txt)
    BR-->>FE: WS send: "200|EXAM_ENDED|1|4|5"
    FE->>U: Khóa bài thi -> Hiện điểm chốt & nút Xem bảng xếp hạng

    Note over U,CS: 5. Đóng tab đột ngột (Tương đương Ctrl+C)
    U-xFE: Tắt tab Chrome
    FE-xBR: Sự kiện ws.on('close')
    BR-xCS: tcpSocket.destroy() -> gửi FIN/EOF
    CS->>CS: recv() == 0 -> Dọn ClientSession & trạng thái phòng
```

---

## 3. Bốn Cơ chế Lập trình mạng Cốt lõi Cần Nắm Vững

Đây là 4 điểm kỹ thuật gắn trực tiếp với môn học mà giảng viên thường hỏi sâu nhất:

1. **Ánh xạ 1-1 (`1 Tab WebSocket ↔ 1 TCP Socket`):**
   - C Server quản lý phiên đăng nhập (`ClientSession`) gắn chặt với từng file descriptor (`sockfd`).
   - Do đó Bridge **bắt buộc** mở 1 `net.Socket` riêng cho mỗi tab trình duyệt (không dùng chung 1 TCP Socket). Nhờ vậy mở 3 tab Chrome = C Server nhìn thấy đúng 3 Client TCP độc lập, vẫn chặn đăng nhập trùng `401|ALREADY_LOGGED_IN` chuẩn 100%.

2. **Chống dính gói & phân mảnh TCP (Stream Framing `\n`) tại Bridge:**
   - Khi C Server broadcast gói `200|EXAM_STARTED|...` dài 4–16KB (50 câu hỏi), TCP có thể chia nhỏ thành nhiều `chunk` (fragmentation) hoặc gộp 2 dòng `200|SAVE_ANS_OK\n200|EXAM_ENDED\n` vào 1 lần đọc (sticky packets).
   - `bridge.js` duy trì biến `tcpBuffer` riêng cho từng kết nối: nối từng `chunk` vào buffer, dùng vòng lặp `while ((nlIndex = tcpBuffer.indexOf('\n')) !== -1)` tách đúng từng dòng hoàn chỉnh (loại `\r` nếu có) rồi mới gửi sang WebSocket — **cơ chế giống hệt `LineBuffer` trong `common/framing.c`**.

3. **Duy trì 1 kết nối TCP bền bỉ bằng SPA (Single Page Application):**
   - Toàn bộ 6 màn hình đều nằm trên 1 trang gốc `src/app/page.tsx` và chuyển đổi bằng React state (`view`).
   - **Lý do:** Nếu tách thành nhiều trang `/login`, `/room`, `/exam` gây reload trình duyệt, kết nối WebSocket sẽ bị ngắt → Bridge hủy `tcpSocket` → C Server nhận `EOF` và đăng xuất mất phiên làm việc.

4. **Đồng bộ thời gian & Tránh Race Condition khi hết giờ phòng thi:**
   - Ở **Chế độ Phòng thi (`EXAM`)**: Mỗi khi người dùng bấm chọn A/B/C/D, FE gửi ngay `SAVE_ANS|<room_id>|<q_id>:<ans>` lên C Server. Khi đồng hồ đếm về `0`, FE **chỉ khóa nút và chờ bản tin `200|EXAM_ENDED|...` từ C Server** (không tự gửi đè `SUBMIT_EXAM` lúc hết giờ) để tránh tranh chấp với vòng lặp `exam_tick_check()` 1Hz của Server gây lệch pha bản tin `403|ROOM_NOT_ONGOING`.
   - Ở **Chế độ Luyện tập (`PRACTICE`)**: C Server không chạy timer phòng, nên khi đồng hồ về `0`, FE tự động gửi `SUBMIT_PRACTICE` để chốt điểm.

---

## 4. Bảng Ánh xạ 13 Lệnh Giao thức (UI ↔ C Server)

Khớp 100% với đặc tả trong `Overview.md`:

| Nhóm | Hành động trên Web | Bản tin gửi lên C Server (`TX`) | Phản hồi / Push từ C Server (`RX`) |
| :--- | :--- | :--- | :--- |
| **Auth** | Đăng ký | `REGISTER\|<user>\|<pass>` | `200\|REGISTER_OK` hoặc `400\|...` |
| **Auth** | Đăng nhập | `LOGIN\|<user>\|<pass>` | `200\|LOGIN_OK\|<user>` hoặc `401\|...` |
| **Auth** | Đăng xuất | `LOGOUT` | `200\|LOGOUT_OK` |
| **Practice** | Bắt đầu luyện tập | `START_PRACTICE\|<num_q>\|<sec>` | `200\|PRACTICE_STARTED\|<pid>\|<sec>\|<num_q>\|<ds_cau_hoi>` |
| **Practice** | Nộp bài luyện tập | `SUBMIT_PRACTICE\|<pid>\|<q1:A,...>` | `200\|PRACTICE_RESULT\|<correct>\|<total>` |
| **Room** | Tạo phòng | `CREATE_ROOM\|<name>\|<num_q>\|<sec>` | `200\|ROOM_CREATED\|<room_id>` |
| **Room** | Xem DS phòng | `LIST_ROOMS` | `200\|ROOM_LIST\|<count>\|<r1>;<r2>;...` |
| **Room** | Vào phòng chờ | `JOIN_ROOM\|<room_id>` | `200\|JOINED_ROOM\|<id>\|<name>\|<host>\|<num_q>\|<sec>` |
| **Room** | Rời phòng chờ | `LEAVE_ROOM\|<room_id>` | `200\|LEFT_ROOM\|<id>` *(Push: `HOST_LEFT` / `HOST_CHANGED`)* |
| **Exam** | Chủ phòng bắt đầu | `START_EXAM\|<room_id>` | *(Push cả phòng)* `200\|EXAM_STARTED\|<id>\|<sec>\|<num_q>\|<ds_cau_hoi>` |
| **Exam** | Chọn đáp án A/B/C/D | `SAVE_ANS\|<room_id>\|<q_id>:<ans>` | `200\|SAVE_ANS_OK\|<id>\|<q_id>\|<ans>` |
| **Exam** | Bấm Nộp bài sớm | `SUBMIT_EXAM\|<room_id>\|<q1:A,...>` | `200\|SUBMIT_ACK\|<id>\|<correct>\|<total>` |
| **Exam** | Hết giờ thi | *(C Server tự chốt 1Hz)* | *(Push từng người)* `200\|EXAM_ENDED\|<id>\|<correct>\|<total>` |
| **Result** | Xem bảng xếp hạng | `VIEW_RESULTS\|<room_id>` | `200\|ROOM_RESULTS\|<id>\|<name>\|<num_q>\|<u1~s1~st1>;...` |

---

## 5. Bộ Câu hỏi Vấn đáp Thường gặp & Gợi ý Trả lời Chuẩn

| STT | Câu hỏi giảng viên có thể hỏi | Cách trả lời ngắn gọn, trúng ý Lập trình mạng |
| :---: | :--- | :--- |
| **1** | *Em làm Web bằng Next.js thì có phải đổi Backend sang HTTP/REST không?* | **Không ạ.** Backend vẫn là 100% C Server dùng Raw TCP Socket và `select()` (không sửa dòng nào). Vì trình duyệt không mở được TCP thuần nên nhóm đặt 1 cầu nối `bridge.js` chuyển tiếp 1-1 giữa WebSocket và TCP Socket. |
| **2** | *Mở 3 tab Chrome thì C Server thấy 1 kết nối hay 3 kết nối?* | **3 kết nối TCP độc lập (`3 sockfd`)** trong tập `readfds` của `select()`. Bridge tạo 1 `net.Socket` mới cho mỗi tab WebSocket nên C Server quản lý phiên, chặn login trùng và broadcast giống hệt 3 Client C CLI. |
| **3** | *Nếu người dùng tắt ngang tab trình duyệt khi đang login thì sao?* | Bridge bắt sự kiện `ws.on('close')` và gọi ngay `tcpSocket.destroy()`. C Server nhận `recv() == 0` (EOF), tự giải phóng `ClientSession` và dọn trạng thái phòng y hệt khi Client CLI bấm `Ctrl+C`. |
| **4** | *Đề thi 50 câu dài vài KB bị phân mảnh TCP thì Web có bị lỗi hiển thị không?* | **Không ạ.** Ở `bridge.js` có bộ đệm `tcpBuffer` gom dữ liệu và chỉ tách đẩy lên Web khi gặp đủ ký tự `\n` (tương tự `common/framing.c`), đảm bảo Web luôn nhận trọn vẹn 1 bản tin. |
| **5** | *Khi hết giờ phòng thi, trình duyệt hay C Server quyết định kết thúc?* | **C Server quyết định (authoritative).** Vòng lặp `select()` với `timeout = 1s` gọi `exam_tick_check()` kiểm tra `now >= start_time + duration_sec`, tự chấm các đáp án đã `SAVE_ANS`, lưu `rooms_history.txt` và đẩy `200\|EXAM_ENDED` về. Trình duyệt chỉ hiển thị đồng hồ hỗ trợ và chờ bản tin chốt từ Server. |
| **6** | *Web Client và C CLI Client có thi chung 1 phòng được không?* | **Được 100%** vì cả hai nói chung một giao thức TCP `COMMAND\|...\n` với cùng C Server. Nhóm có thể demo mở 2 tab Chrome + 1 cửa sổ `./client_app` vào chung 1 phòng thi ngay tại chỗ. |
| **7** | *Làm sao chứng minh Web đang gọi đúng giao thức TCP tự định nghĩa?* | Bấm nút **`TCP Log`** trên góc phải giao diện (có thể kéo lên/xuống) để xem trực tiếp từng dòng `TX`/`RX` (như `START_EXAM\|1`, `SAVE_ANS\|1\|13:A`, `200\|EXAM_ENDED\|...`) khớp từng giây với `tail -F data/server.log` của C Server. |

---

## 6. Hướng dẫn Chạy Nhanh Khi Demo (3 Terminal)

```bash
# Terminal 1 (WSL Ubuntu) — Chạy Backend C thuần
cd "/mnt/d/20261/Thực hành lập trình mạng/online-quiz-tcp"
./server_app 8888
```

```powershell
# Terminal 2 (Windows PowerShell) — Chạy Cầu nối WS <-> TCP (Port 8080 -> 8888)
cd "d:\20261\Thực hành lập trình mạng\online-quiz-tcp\web-client\bridge"
node bridge.js
```

```powershell
# Terminal 3 (Windows PowerShell) — Chạy Giao diện Next.js (Port 3000)
cd "d:\20261\Thực hành lập trình mạng\online-quiz-tcp\web-client\app"
npm run dev
```

Truy cập **`http://localhost:3000`** trên 2–3 cửa sổ trình duyệt xếp cạnh nhau (có thể chạy thêm `./client_app 127.0.0.1 8888` trên WSL để demo đa nền tảng).

---
---

# PHẦN II — PHỤ LỤC THAM KHẢO KỸ THUẬT FRONTEND *(Không bắt buộc đọc kỹ code khi vấn đáp)*

## Phụ lục A: Cấu trúc Thư mục `web-client/`

```text
online-quiz-tcp/
├── common/ ... server/ ... client/ ... data/   # Giữ nguyên 100% (C thuần POSIX)
├── docs/
│   └── WEB_UI_PLAN.md                          # Tài liệu này
└── web-client/                                 # Tách riêng hoàn toàn (nhánh feat/web-ui)
    ├── bridge/
    │   ├── package.json                        # Dependency duy nhất: "ws"
    │   └── bridge.js                           # Cầu nối 1-1 WebSocket <-> TCP + Framing \n
    └── app/                                    # Next.js 15 + TypeScript + Tailwind CSS v4
        ├── package.json
        └── src/
            ├── app/
            │   ├── layout.tsx / globals.css
            │   └── page.tsx                    # Điều phối 6 màn hình SPA + độ cao TCP Log
            ├── lib/
            │   ├── protocol.ts                 # Hằng số lệnh, types, parser (|, ;, ~, ,, :), dịch lỗi
            │   └── socketClient.ts             # Wrapper WebSocket (connect, sendCommand, subscribe)
            ├── context/
            │   └── QuizContext.tsx             # State toàn cục & bộ xử lý mọi bản tin từ C Server
            └── components/
                ├── Navbar.tsx                  # Thanh tiêu đề, trạng thái TCP, nút bật/tắt TCP Log, Logout
                ├── Toast.tsx                   # Thông báo lỗi/thành công (400/401/403/404)
                ├── TcpLogDrawer.tsx            # Khung log TX/RX kéo giãn lên xuống được
                ├── AuthView.tsx                # Màn hình 1: Đăng nhập & Đăng ký
                ├── DashboardView.tsx           # Màn hình 2: Luyện tập, Tạo phòng & Danh sách phòng
                ├── RoomListView.tsx            # Màn hình 3: Bảng phòng thi + lọc trạng thái
                ├── WaitingRoomView.tsx         # Màn hình 4: Phòng chờ realtime
                ├── ExamRunnerView.tsx          # Màn hình 5: Làm bài 2 cột kiểu Azota + đếm ngược
                └── ResultsView.tsx             # Màn hình 6: Điểm cá nhân & Bảng xếp hạng phòng
```

## Phụ lục B: Sơ đồ Chuyển Trạng thái Giao diện (`AppView`)

```mermaid
stateDiagram-v2
    [*] --> AUTH
    AUTH --> DASHBOARD: 200|LOGIN_OK
    DASHBOARD --> AUTH: 200|LOGOUT_OK

    DASHBOARD --> QUIZ_RUNNER: 200|PRACTICE_STARTED
    QUIZ_RUNNER --> RESULTS: 200|PRACTICE_RESULT

    DASHBOARD --> ROOM_LIST: 200|ROOM_LIST
    ROOM_LIST --> DASHBOARD: Về trang chính
    ROOM_LIST --> RESULTS: 200|ROOM_RESULTS

    DASHBOARD --> WAITING_ROOM: 200|ROOM_CREATED (Host)
    ROOM_LIST --> WAITING_ROOM: 200|JOINED_ROOM (Player)
    WAITING_ROOM --> DASHBOARD: LEFT_ROOM / HOST_LEFT

    WAITING_ROOM --> QUIZ_RUNNER: 200|EXAM_STARTED (Push)
    QUIZ_RUNNER --> RESULTS: 200|SUBMIT_ACK / 200|EXAM_ENDED (Push)
    RESULTS --> DASHBOARD: Về trang chính
```

## Phụ lục C: Trạng thái Triển khai
- [x] **Giai đoạn 0:** C Server + C Client CLI hoàn thiện và hợp nhất trên `main`.
- [x] **Giai đoạn 1:** Hoàn thiện `web-client/bridge/bridge.js` (`ws` + `net`, cắt dòng `\n`, dọn kết nối 2 chiều).
- [x] **Giai đoạn 2:** Hoàn thiện `protocol.ts`, `socketClient.ts`, `QuizContext.tsx`.
- [x] **Giai đoạn 3 & 4:** Hoàn thiện 6 màn hình phong cách Azota Light Mode + `TcpLogDrawer` kéo giãn chiều cao lên xuống.
- [x] **Kiểm tra biên dịch:** `next build` & `tsc --noEmit` đạt **0 lỗi**, đã đẩy lên nhánh **`feat/web-ui`**.
