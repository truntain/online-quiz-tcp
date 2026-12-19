# KẾ HOẠCH TRIỂN KHAI GIAO DIỆN WEB (NEXT.JS + TYPESCRIPT)

Tài liệu này mô tả kế hoạch chi tiết để xây dựng **Web Client (Frontend)** bằng **Next.js + TypeScript + Tailwind CSS** kết nối trực tiếp tới **C TCP Server (`./server_app`)** của đồ án `online-quiz-tcp`.

---

## 1. Mục tiêu & Nguyên tắc Thiết kế

1. **Giữ nguyên 100% Backend C:** Không sửa bất kỳ dòng code nào ở `server/` hay `common/`. C Server vẫn chạy giao thức TCP thuần (`COMMAND|param1|param2\n`) với `select()` như đặc tả trong `Overview.md`.
2. **Độc lập với bản nộp C CLI:** Toàn bộ code giao diện Web nằm gọn trong thư mục riêng `web-client/`, không làm ảnh hưởng `Makefile` hay `client_app`.
3. **Tương thích đa nền tảng (Cross-Client):** Tab trình duyệt Web và cửa sổ C CLI Client có thể **cùng tham gia một phòng thi**, nhận đề cùng lúc và xem chung bảng điểm.
4. **Duy trì 1 kết nối TCP bền bỉ cho mỗi phiên:** Thiết kế giao diện dạng SPA trên 1 trang gốc (`page.tsx`) chuyển đổi bằng State thay vì chuyển route URL, giúp kết nối WebSocket/TCP không bị ngắt khi chuyển từ *Phòng chờ* sang *Làm bài*.

---

## 2. Kiến trúc Hệ thống

Vì trình duyệt không cho phép mở raw TCP Socket, ta đặt một **Node.js Bridge (~50–60 dòng)** ở giữa để ánh xạ 1-1 giữa WebSocket và TCP Socket:

```mermaid
flowchart LR
    subgraph Browsers["Trình duyệt (Next.js + TS)"]
        T1["Tab 1 (Chủ phòng)"]
        T2["Tab 2 (Thí sinh A)"]
    end

    CLI["C Client CLI\n(./client_app)"]

    subgraph Bridge["Node.js WS-TCP Bridge (Port 8080)"]
        B["1 WS <-> 1 TCP Socket\nCắt dòng theo \\n"]
    end

    subgraph CServer["Backend C (WSL - Port 8888)"]
        S["./server_app\nselect() + 1s Timer + data/"]
    end

    T1 <-->|"WebSocket (Text Line)"| B
    T2 <-->|"WebSocket (Text Line)"| B
    B <-->|"Raw TCP Stream (\\n)"| S
    CLI <-->|"Raw TCP Stream (\\n)"| S
```

**Cơ chế ánh xạ 1-1 quan trọng:**
- Khi 1 tab trình duyệt mở kết nối WebSocket tới Bridge → Bridge mở ngay 1 `net.Socket` tới `127.0.0.1:8888`.
- Khi người dùng đóng tab trình duyệt (`ws.on('close')`) → Bridge gọi ngay `tcpSocket.destroy()` → C Server nhận `EOF` và tự động dọn `ClientSession` + trạng thái phòng hệt như khi Client C bấm `Ctrl+C`.
- Bridge thực hiện **Stream Framing** (gom buffer và cắt theo `\n`) cho chiều C Server → Browser để mỗi message WebSocket gửi lên Next.js luôn là **đúng 1 bản tin hoàn chỉnh**.

---

## 3. Cấu trúc Thư mục Đề xuất

```text
online-quiz-tcp/
├── common/                 # Giữ nguyên (C)
├── server/                 # Giữ nguyên (C Backend)
├── client/                 # Giữ nguyên (C CLI Client)
├── data/                   # Giữ nguyên (users.txt, questions.txt, rooms_history.txt, server.log)
├── docs/
│   └── WEB_UI_PLAN.md      # Tài liệu kế hoạch này
└── web-client/             # Thư mục mới cho giao diện Web
    ├── bridge/
    │   ├── package.json    # Chỉ cần dependency duy nhất: "ws"
    │   └── bridge.js       # Cầu nối WebSocket <-> TCP (~60 dòng)
    └── app/                # Next.js (App Router + TypeScript + Tailwind CSS)
        ├── package.json
        └── src/
            ├── app/
            │   ├── layout.tsx
            │   ├── globals.css
            │   └── page.tsx               # Điều phối 6 màn hình theo appView state
            ├── lib/
            │   ├── protocol.ts            # Hằng số lệnh, TypeScript types, parser (|, ;, ~, ,, :)
            │   └── socketClient.ts        # Wrapper WebSocket: connect, sendCmd, subscribe events
            ├── context/
            │   └── QuizContext.tsx        # State toàn cục & bộ xử lý bản tin từ Server
            └── components/
                ├── Navbar.tsx             # Thanh trên cùng: trạng thái kết nối, username, Logout
                ├── Toast.tsx              # Thông báo lỗi/thành công (400/401/403/404)
                ├── AuthView.tsx           # Màn hình 1: Đăng nhập & Đăng ký
                ├── DashboardView.tsx      # Màn hình 2: Menu chính, Form Tạo phòng & Luyện tập
                ├── RoomListView.tsx       # Màn hình 3: Danh sách phòng thi & lọc trạng thái
                ├── WaitingRoomView.tsx    # Màn hình 4: Phòng chờ realtime
                ├── ExamRunnerView.tsx     # Màn hình 5: Làm bài thi / Luyện tập + Đếm ngược
                └── ResultsView.tsx        # Màn hình 6: Điểm cá nhân & Bảng xếp hạng phòng
```

---

## 4. Đặc tả Kỹ thuật Từng Lớp

### 4.1. Tầng Bridge (`web-client/bridge/bridge.js`)
- **Cấu hình mặc định (qua env):**
  - `WS_PORT = 8080`
  - `TCP_HOST = 127.0.0.1` (WSL2 tự forward cổng `8888` sang localhost Windows)
  - `TCP_PORT = 8888`
- **Nhiệm vụ bắt buộc:**
  1. Tạo `WebSocketServer({ port: WS_PORT })`.
  2. Với mỗi `ws` mới kết nối, tạo `net.createConnection({ host: TCP_HOST, port: TCP_PORT })`.
  3. **Browser → C Server:** Nhận text từ `ws.on('message')`, nếu cuối chuỗi chưa có `\n` thì nối thêm `\n`, ghi vào `tcpSocket.write(...)`.
  4. **C Server → Browser:** Dùng biến `let buffer = ""` nối `chunk.toString('utf8')`, vòng lặp tìm `indexOf('\n')`, tách từng dòng (bỏ `\r` nếu có) rồi gọi `ws.send(line)`.
  5. **Xử lý lỗi & đóng kết nối 2 chiều:** Bắt `error` trên cả `ws` và `tcpSocket` để Bridge không bao giờ bị crash khi C Server restart hoặc tab bị đóng đột ngột.

### 4.2. Tầng Giao thức (`src/lib/protocol.ts`)
Ánh xạ chính xác giao thức trong `Overview.md`:

| Nhóm | Hành động UI | Lệnh gửi lên C Server | Phản hồi / Sự kiện từ C Server |
| :--- | :--- | :--- | :--- |
| **Auth** | Đăng ký | `REGISTER\|<user>\|<pass>` | `200\|REGISTER_OK` hoặc `400\|...` |
| **Auth** | Đăng nhập | `LOGIN\|<user>\|<pass>` | `200\|LOGIN_OK\|<user>` hoặc `401\|...` |
| **Auth** | Đăng xuất | `LOGOUT` | `200\|LOGOUT_OK` |
| **Practice** | Bắt đầu luyện tập | `START_PRACTICE\|<num_q>\|<sec>` | `200\|PRACTICE_STARTED\|<pid>\|<sec>\|<num_q>\|<ds_cau_hoi>` |
| **Practice** | Nộp bài luyện tập | `SUBMIT_PRACTICE\|<pid>\|<q1:A,...>` | `200\|PRACTICE_RESULT\|<correct>\|<total>` |
| **Room** | Tạo phòng | `CREATE_ROOM\|<name>\|<num_q>\|<sec>` | `200\|ROOM_CREATED\|<room_id>` |
| **Room** | Danh sách phòng | `LIST_ROOMS` | `200\|ROOM_LIST\|<count>\|<r1>;<r2>;...` |
| **Room** | Vào phòng | `JOIN_ROOM\|<room_id>` | `200\|JOINED_ROOM\|<id>\|<name>\|<host>\|<num_q>\|<sec>` |
| **Room** | Rời phòng chờ | `LEAVE_ROOM\|<room_id>` | `200\|LEFT_ROOM\|<room_id>` |
| **Exam** | Chủ phòng bắt đầu | `START_EXAM\|<room_id>` | *(Push)* `200\|EXAM_STARTED\|<id>\|<sec>\|<num_q>\|<ds_cau_hoi>` |
| **Exam** | Chọn đáp án (tự lưu) | `SAVE_ANS\|<room_id>\|<q_id>:<ans>` | *(Tùy chọn ACK hoặc lưu im lặng)* |
| **Exam** | Nộp bài sớm | `SUBMIT_EXAM\|<room_id>\|<q1:A,...>` | `200\|SUBMIT_ACK\|<id>\|<correct>\|<total>` |
| **Exam** | Hết giờ (Server chốt) | *(Server tự đẩy)* | *(Push)* `200\|EXAM_ENDED\|<id>\|<correct>\|<total>` |
| **Result** | Xem bảng điểm | `VIEW_RESULTS\|<room_id>` | `200\|ROOM_RESULTS\|<id>\|<name>\|<num_q>\|<u1~s1~st1>;...` |

**Các kiểu dữ liệu TypeScript chính:**
```ts
export type RoomStatus = 'WAITING' | 'ONGOING' | 'FINISHED';
export type SubmitStatus = 'EARLY' | 'TIMEOUT';

export interface Question {
  id: number;
  text: string;
  options: { A: string; B: string; C: string; D: string };
}

export interface RoomSummary {
  roomId: number;
  name: string;
  host: string;
  numQuestions: number;
  durationSec: number;
  playerCount: number;
  status: RoomStatus;
}

export interface ResultEntry {
  username: string;
  score: number;
  submitStatus: SubmitStatus;
}
```

**Lưu ý khi validate input phía FE:**
- Chặn không cho nhập ký tự phân tách `|`, `;`, `~` ở tên tài khoản, mật khẩu và tên phòng thi trước khi gửi lệnh.
- Chặn khoảng trắng trong `username` (khớp quy tắc `3..30` ký tự `A-Z, a-z, 0-9, _`).

---

## 5. Thiết kế 6 Màn hình & Luồng Chuyển Trạng thái

### 5.1. Sơ đồ trạng thái (`appView`)
```mermaid
stateDiagram-v2
    [*] --> AUTH
    AUTH --> DASHBOARD: LOGIN_OK
    DASHBOARD --> AUTH: LOGOUT_OK

    DASHBOARD --> PRACTICE_RUNNING: PRACTICE_STARTED
    PRACTICE_RUNNING --> RESULTS: PRACTICE_RESULT

    DASHBOARD --> ROOM_LIST: LIST_ROOMS
    ROOM_LIST --> DASHBOARD: Quay lại
    ROOM_LIST --> RESULTS: VIEW_RESULTS (FINISHED)

    DASHBOARD --> WAITING_ROOM: ROOM_CREATED (Host)
    ROOM_LIST --> WAITING_ROOM: JOINED_ROOM (Player)
    WAITING_ROOM --> DASHBOARD: LEFT_ROOM / HOST_LEFT

    WAITING_ROOM --> EXAM_RUNNING: EXAM_STARTED (Push)
    EXAM_RUNNING --> RESULTS: SUBMIT_ACK / EXAM_ENDED (Push)
    RESULTS --> DASHBOARD: Về trang chính
```

### 5.2. Chi tiết từng màn hình

1. **Màn hình 1 — Đăng nhập / Đăng ký (`AuthView.tsx`)**
   - 2 tab chuyển đổi nhanh: **Đăng nhập** và **Đăng ký**.
   - Hiển thị chấm tròn trạng thái kết nối tới Bridge (`Đã kết nối` xanh / `Mất kết nối` đỏ + nút Thử lại).
   - Hiển thị thông báo lỗi rõ ràng từ mã phản hồi (`USERNAME_EXISTS`, `INVALID_CREDENTIALS`, `ALREADY_LOGGED_IN`).

2. **Màn hình 2 — Trang chính (`DashboardView.tsx`)**
   - Chia làm 3 thẻ chức năng chính:
     - **Chế độ Luyện tập:** Ô nhập *Số câu hỏi* (mặc định 5), *Thời gian (giây)* (mặc định 30) → nút **Bắt đầu luyện tập**.
     - **Tạo phòng thi mới:** Ô nhập *Tên phòng*, *Số câu hỏi*, *Thời gian (giây)* → nút **Tạo phòng**.
     - **Tham gia / Xem phòng thi:** Nút **Mở danh sách phòng** (tự gửi `LIST_ROOMS`).

3. **Màn hình 3 — Danh sách phòng thi (`RoomListView.tsx`)**
   - Nút **Làm mới** (gửi lại `LIST_ROOMS`) + bộ lọc nhanh theo trạng thái (`Tất cả`, `WAITING`, `ONGOING`, `FINISHED`).
   - Bảng hiển thị các cột: `ID`, `Tên phòng`, `Chủ phòng`, `Số câu`, `Thời gian`, `Số người`, `Trạng thái` (Badge màu: Xanh lá / Vàng / Xám), `Hành động`.
   - Cột hành động thông minh:
     - Phòng `WAITING`: hiện nút **Tham gia** (`JOIN_ROOM`).
     - Phòng `ONGOING`: hiện nhãn *"Đang thi"* (disabled).
     - Phòng `FINISHED`: hiện nút **Xem điểm** (`VIEW_RESULTS`).

4. **Màn hình 4 — Phòng chờ Realtime (`WaitingRoomView.tsx`)**
   - Hiển thị thông tin phòng: Mã phòng `#ID`, Tên phòng, Chủ phòng, Số câu hỏi, Thời gian làm bài.
   - Hiệu ứng chờ nhẹ (*"Đang chờ chủ phòng bắt đầu bài thi..."*).
   - Nếu `currentUser === room.host`: hiển thị nút nổi bật **Bắt đầu thi ngay** (`START_EXAM`).
   - Nút **Rời phòng** (`LEAVE_ROOM`).
   - Ngay khi `QuizContext` nhận push event `200|EXAM_STARTED|...`, màn hình tự động chuyển sang `ExamRunnerView`.

5. **Màn hình 5 — Làm bài thi & Luyện tập (`ExamRunnerView.tsx`)**
   - **Header cố định:** Tên phòng (hoặc *"Luyện tập"*), thanh tiến độ số câu đã chọn (`3/5`), **Đồng hồ đếm ngược `MM:SS`** (tự chuyển sang màu đỏ + nhấp nháy nhẹ khi còn `<= 10 giây`).
   - **Khu vực chính (2 cột):**
     - *Cột trái (75%):* Nội dung câu hỏi hiện tại + 4 thẻ đáp án **A, B, C, D** bấm chọn được. Mỗi lần bấm đáp án ở chế độ phòng thi, gửi luôn `SAVE_ANS|<room_id>|<q_id>:<ans>` để đảm bảo hết giờ vẫn có điểm dù chưa bấm nộp.
     - *Cột phải (25%):* **Bảng điều hướng câu hỏi** (các ô vuông `1, 2, 3...`, câu đã chọn tô màu xanh, câu đang xem có viền đậm) + nút **Nộp bài sớm**.
   - **Xử lý nộp sớm & hết giờ:**
     - Khi người dùng bấm **Nộp bài sớm**: gửi `SUBMIT_EXAM` (hoặc `SUBMIT_PRACTICE`). Nếu nhận `SUBMIT_ACK` trong chế độ thi, hiển thị ngay điểm cá nhân và thông báo *"Đã nộp sớm — chờ hết giờ để xem bảng xếp hạng chung"* (hoặc cho phép quay về menu).
     - Khi đồng hồ về `0` ở chế độ **Luyện tập**: FE tự gửi `SUBMIT_PRACTICE` với các đáp án đã chọn.
     - Khi nhận push event `200|EXAM_ENDED|...` từ Server ở chế độ **Phòng thi**: khóa toàn bộ nút chọn, hiển thị điểm chốt chính thức và nút **Xem bảng xếp hạng phòng** (`VIEW_RESULTS`).

6. **Màn hình 6 — Kết quả & Bảng xếp hạng (`ResultsView.tsx`)**
   - **Chế độ kết quả cá nhân** (sau luyện tập hoặc vừa kết thúc thi): Thẻ tổng kết lớn hiển thị `correct / total`, tỷ lệ phần trăm, nút **Xem bảng xếp hạng phòng** (nếu là phòng thi) và **Về trang chính**.
   - **Chế độ bảng xếp hạng phòng (`VIEW_RESULTS`):** Bảng sắp xếp theo điểm giảm dần gồm: `Hạng`, `Thí sinh` (highlight dòng của bản thân), `Số câu đúng`, `Trạng thái nộp` (`EARLY` - Nộp sớm / `TIMEOUT` - Hết giờ).

---

## 6. Lộ trình Triển khai Chi tiết (5 Giai đoạn)

### Giai đoạn 0: Điều kiện tiên quyết (Chưa làm Web trước bước này)
- [ ] Hoàn thiện 100% **C Server** (`server_app`) và **C Client CLI** (`client_app`).
- [ ] Vượt qua toàn bộ 9 kịch bản kiểm thử (TC01–TC09) trong `Overview.md`.
- [ ] Chốt cứng format các bản tin (đặc biệt `EXAM_STARTED`, `SUBMIT_ACK`, `EXAM_ENDED`, `ROOM_RESULTS`).

### Giai đoạn 1: Dựng & Kiểm thử Node.js Bridge (~1 giờ)
- [ ] Tạo thư mục `web-client/bridge/`, chạy `npm init -y` và `npm install ws`.
- [ ] Viết `bridge.js` xử lý nối WS ↔ TCP, cắt dòng theo `\n`, log gọn các kết nối ra console để dễ debug.
- [ ] Test nhanh: chạy `./server_app 8888` trên WSL + `node bridge.js` trên Windows, dùng công cụ test WS (hoặc Console trình duyệt `new WebSocket('ws://localhost:8080')`) gửi `REGISTER` và `LOGIN` để xác nhận thông suốt 2 chiều.

### Giai đoạn 2: Khởi tạo Next.js & Lớp Mạng / State (~2 giờ)
- [ ] Tạo project trong `web-client/app/` bằng `npx create-next-app@latest . --typescript --tailwind --eslint --app --src-dir`.
- [ ] Viết `src/lib/protocol.ts`: đầy đủ hàm build lệnh và parse phản hồi (kèm unit test nhanh bằng dữ liệu mẫu trong `Overview.md`).
- [ ] Viết `src/lib/socketClient.ts`: quản lý kết nối WebSocket tới `ws://localhost:8080`, hỗ trợ tự động báo trạng thái `connected / disconnected`.
- [ ] Viết `src/context/QuizContext.tsx`: nhận mọi dòng từ `socketClient`, phân loại mã `200` (cập nhật state & chuyển view) vs `400/401/403/404` (bật Toast lỗi).

### Giai đoạn 3: Dựng 6 Màn hình UI (~4–5 giờ)
- [ ] **Bước 3.1:** `Navbar.tsx`, `Toast.tsx`, `AuthView.tsx` → test đăng ký, đăng nhập, chặn đăng nhập trùng trên 2 tab Chrome.
- [ ] **Bước 3.2:** `DashboardView.tsx`, `RoomListView.tsx` → test tạo phòng, xem danh sách phòng, phân quyền nút theo trạng thái.
- [ ] **Bước 3.3:** `WaitingRoomView.tsx` → test 2 tab vào phòng chờ, tab Chủ phòng có nút *Bắt đầu thi*, tab Thí sinh không có nút này, test rời phòng.
- [ ] **Bước 3.4:** `ExamRunnerView.tsx` → test cả 2 chế độ:
  - Luyện tập (chọn đáp án, nộp sớm, tự nộp khi hết giờ).
  - Phòng thi (tự động nhảy màn hình khi Host bấm Start, gửi `SAVE_ANS` khi chọn, nộp sớm `EARLY`, ngồi chờ hết giờ nhận `EXAM_ENDED` `TIMEOUT`).
- [ ] **Bước 3.5:** `ResultsView.tsx` → test xem bảng xếp hạng phòng `FINISHED`, tắt bật lại C Server rồi bấm xem lại bảng điểm cũ.

### Giai đoạn 4: Đánh bóng UX & Xử lý Ngoại lệ (~1–2 giờ)
- [ ] Chặn bấm đúp (disable button khi đang chờ phản hồi cho các lệnh `LOGIN`, `CREATE_ROOM`, `START_EXAM`, `SUBMIT_EXAM`).
- [ ] Xử lý trường hợp mất kết nối giữa chừng (C Server tắt đột ngột → hiện banner mất kết nối và đưa về màn hình đăng nhập khi mở lại).
- [ ] Kiểm tra hiển thị tiếng Việt UTF-8 và bố cục gọn đẹp khi chia đôi/chia ba màn hình Chrome để demo.

### Giai đoạn 5: Kiểm thử Tích hợp Đa nền tảng & Chuẩn bị Demo (~1 giờ)
- [ ] Chạy thử kịch bản **Demo chuẩn**:
  - 1 C Server (`./server_app 8888`) + `tail -f data/server.log`
  - 1 Node Bridge (`node web-client/bridge/bridge.js`)
  - 2 Tab Chrome (Next.js Web UI) + 1 Terminal C CLI (`./client_app 127.0.0.1 8888`)
- [ ] Xác nhận cả 2 Tab Web và 1 Terminal C CLI cùng vào 1 phòng thi, nhận đề cùng 1 thời điểm, người nộp sớm trên Web, người chờ hết giờ trên CLI, cuối cùng cả 3 cùng xem bảng điểm khớp nhau 100%.

---

## 7. Hướng dẫn Chạy Nhanh Khi Demo

Mở **3 cửa sổ Terminal**:

```bash
# Terminal 1 (WSL Ubuntu) — Chạy Backend C
cd /mnt/d/20261/"Thực hành lập trình mạng"/online-quiz-tcp
./server_app 8888
```

```powershell
# Terminal 2 (Windows PowerShell) — Chạy Cầu nối WS <-> TCP
cd "d:\20261\Thực hành lập trình mạng\online-quiz-tcp\web-client\bridge"
node bridge.js
```

```powershell
# Terminal 3 (Windows PowerShell) — Chạy Frontend Next.js
cd "d:\20261\Thực hành lập trình mạng\online-quiz-tcp\web-client\app"
npm run dev
```

Sau đó mở trình duyệt truy cập **`http://localhost:3000`** trên 2–3 tab (hoặc cửa sổ xếp cạnh nhau) để demo trực tiếp.
