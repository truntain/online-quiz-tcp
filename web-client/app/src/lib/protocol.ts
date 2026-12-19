/**
 * Giao thuc Tang Ung dung (User-Defined Application Protocol over TCP)
 * Khop 100% voi common/protocol.h, common/types.h va Overview.md
 */

export type RoomStatus = "WAITING" | "ONGOING" | "FINISHED";
export type SubmitStatus = "EARLY" | "TIMEOUT" | "NONE";
export type AnswerChoice = "A" | "B" | "C" | "D" | "N";

export interface Question {
  id: number;
  text: string;
  options: {
    A: string;
    B: string;
    C: string;
    D: string;
  };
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

export interface WaitingRoomInfo {
  roomId: number;
  name: string;
  host: string;
  numQuestions: number;
  durationSec: number;
}

export interface ActiveQuizSession {
  mode: "PRACTICE" | "EXAM";
  sessionId: number; // practice_id or room_id
  roomName: string;
  durationSec: number;
  numQuestions: number;
  questions: Question[];
  startedAtMs: number;
}

export interface ResultEntry {
  username: string;
  score: number;
  submitStatus: SubmitStatus;
}

export interface RoomResultsData {
  roomId: number;
  roomName: string;
  numQuestions: number;
  entries: ResultEntry[];
}

export interface PersonalScoreResult {
  mode: "PRACTICE" | "EXAM";
  sessionId: number;
  correct: number;
  total: number;
  submitStatus?: SubmitStatus;
  waitingForRoomEnd?: boolean;
}

export interface TcpLogEntry {
  id: number;
  timestamp: string;
  direction: "TX" | "RX" | "SYS";
  message: string;
}

export const CMD = {
  REGISTER: "REGISTER",
  LOGIN: "LOGIN",
  LOGOUT: "LOGOUT",
  START_PRACTICE: "START_PRACTICE",
  SUBMIT_PRACTICE: "SUBMIT_PRACTICE",
  CREATE_ROOM: "CREATE_ROOM",
  LIST_ROOMS: "LIST_ROOMS",
  JOIN_ROOM: "JOIN_ROOM",
  LEAVE_ROOM: "LEAVE_ROOM",
  START_EXAM: "START_EXAM",
  SAVE_ANS: "SAVE_ANS",
  SUBMIT_EXAM: "SUBMIT_EXAM",
  VIEW_RESULTS: "VIEW_RESULTS",
} as const;

export function maskSensitiveCommand(raw: string): string {
  if (raw.startsWith("LOGIN|") || raw.startsWith("REGISTER|")) {
    const parts = raw.split("|");
    if (parts.length >= 3) {
      return `${parts[0]}|${parts[1]}|***`;
    }
  }
  return raw;
}

export function validateUsername(username: string): string | null {
  if (username.length < 3 || username.length > 29) {
    return "Tên đăng nhập phải từ 3 đến 29 ký tự.";
  }
  if (!/^[A-Za-z0-9_]+$/.test(username)) {
    return "Tên đăng nhập chỉ được gồm chữ cái, chữ số và dấu gạch dưới (_).";
  }
  return null;
}

export function validatePassword(password: string): string | null {
  if (password.length < 3 || password.length > 60) {
    return "Mật khẩu phải từ 3 đến 60 ký tự.";
  }
  if (/[\s|;~]/.test(password)) {
    return "Mật khẩu không được chứa khoảng trắng hoặc ký tự | ; ~.";
  }
  return null;
}

export function validateRoomName(name: string): string | null {
  const trimmed = name.trim();
  if (trimmed.length === 0 || trimmed.length > 48) {
    return "Tên phòng thi phải từ 1 đến 48 ký tự.";
  }
  if (/[|;~\r\n]/.test(trimmed)) {
    return "Tên phòng thi không được chứa ký tự đặc biệt | ; ~.";
  }
  return null;
}

/**
 * Parse `<ds_cau_hoi>` tu Server:
 *   q_id~text~optA~optB~optC~optD;...
 */
export function parseQuestionsPayload(payload: string): Question[] {
  if (!payload) return [];
  const items = payload.split(";").filter(Boolean);
  const result: Question[] = [];

  for (const item of items) {
    const fields = item.split("~");
    if (fields.length < 6) continue;
    const id = parseInt(fields[0], 10);
    if (Number.isNaN(id)) continue;

    result.push({
      id,
      text: fields[1],
      options: {
        A: fields[2],
        B: fields[3],
        C: fields[4],
        D: fields[5],
      },
    });
  }
  return result;
}

/**
 * Parse danh sach phong tu `200|ROOM_LIST|<count>|<r1>;<r2>;...`
 * Moi `<r>`: id~name~host~num_q~duration~player_count~STATUS
 */
export function parseRoomListPayload(payload: string): RoomSummary[] {
  if (!payload) return [];
  const items = payload.split(";").filter(Boolean);
  const rooms: RoomSummary[] = [];

  for (const item of items) {
    const cols = item.split("~");
    if (cols.length < 7) continue;
    const statusRaw = cols[6] as RoomStatus;
    const status: RoomStatus =
      statusRaw === "WAITING" || statusRaw === "ONGOING" || statusRaw === "FINISHED"
        ? statusRaw
        : "FINISHED";

    rooms.push({
      roomId: parseInt(cols[0], 10) || 0,
      name: cols[1],
      host: cols[2],
      numQuestions: parseInt(cols[3], 10) || 0,
      durationSec: parseInt(cols[4], 10) || 0,
      playerCount: parseInt(cols[5], 10) || 0,
      status,
    });
  }
  return rooms;
}

/**
 * Parse bang diem phong tu `200|ROOM_RESULTS|<id>|<name>|<num_q>|<u1~s1~st1>;...`
 */
export function parseRoomResultsPayload(payload: string): ResultEntry[] {
  if (!payload) return [];
  const items = payload.split(";").filter(Boolean);
  const entries: ResultEntry[] = [];

  for (const item of items) {
    const cols = item.split("~");
    if (cols.length < 3) continue;
    const stRaw = cols[2] as SubmitStatus;
    const submitStatus: SubmitStatus =
      stRaw === "EARLY" || stRaw === "TIMEOUT" ? stRaw : "NONE";

    entries.push({
      username: cols[0],
      score: parseInt(cols[1], 10) || 0,
      submitStatus,
    });
  }

  return entries.sort((a, b) => b.score - a.score);
}

/**
 * Format dap an thanh chuoi `q1:A,q2:C,q3:N` de gui len SUBMIT_EXAM / SUBMIT_PRACTICE
 */
export function formatAnswersList(
  questions: Question[],
  answers: Record<number, AnswerChoice>
): string {
  return questions
    .map((q) => `${q.id}:${answers[q.id] || "N"}`)
    .join(",");
}

export function translateServerError(code: string, reason: string): string {
  const map: Record<string, string> = {
    USERNAME_EXISTS: "Tên đăng nhập đã tồn tại, vui lòng chọn tên khác.",
    INVALID_FORMAT: "Định dạng tên đăng nhập hoặc mật khẩu không hợp lệ.",
    INVALID_CREDENTIALS: "Sai tên đăng nhập hoặc mật khẩu.",
    ALREADY_LOGGED_IN: "Tài khoản này đang đăng nhập trên thiết bị/tab khác.",
    NOT_LOGGED_IN: "Bạn chưa đăng nhập (401).",
    NOT_ROOM_HOST: "Chỉ chủ phòng mới có quyền bắt đầu bài thi (403).",
    ROOM_ALREADY_STARTED: "Phòng thi đã bắt đầu hoặc đã kết thúc (403).",
    ROOM_NOT_WAITING: "Không thể tham gia vì phòng đang thi hoặc đã kết thúc (403).",
    ALREADY_IN_ROOM: "Bạn đang ở trong một phòng thi khác (403).",
    ROOM_FULL: "Phòng thi đã đầy thí sinh (403).",
    ROOM_NOT_FOUND: "Không tìm thấy phòng thi (404).",
    ROOM_NOT_FINISHED: "Phòng thi chưa kết thúc, chưa thể xem bảng điểm (403).",
    ROOM_NOT_ONGOING: "Phòng thi không còn ở trạng thái đang diễn ra (403).",
    ALREADY_SUBMITTED: "Bạn đã nộp bài trước đó rồi (403).",
    CANNOT_LEAVE_ONGOING: "Không thể rời phòng khi bài thi đang diễn ra (403).",
    INVALID_QUESTION_COUNT: "Số lượng câu hỏi không hợp lệ (tối đa 50 câu).",
    INVALID_PARAMS: "Tham số gửi lên không hợp lệ (400).",
    PRACTICE_NOT_FOUND: "Phiên luyện tập không tồn tại hoặc đã kết thúc (404).",
    BRIDGE_TCP_ERROR: "Không thể kết nối tới C Server (kiểm tra ./server_app 8888 đang chạy trên WSL).",
  };
  return map[reason] || `[${code}] ${reason}`;
}
