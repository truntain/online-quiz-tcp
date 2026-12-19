"use client";

import React, {
  createContext,
  useCallback,
  useContext,
  useEffect,
  useRef,
  useState,
} from "react";
import {
  ActiveQuizSession,
  AnswerChoice,
  CMD,
  PersonalScoreResult,
  RoomResultsData,
  RoomSummary,
  TcpLogEntry,
  WaitingRoomInfo,
  formatAnswersList,
  maskSensitiveCommand,
  parseQuestionsPayload,
  parseRoomListPayload,
  parseRoomResultsPayload,
  translateServerError,
} from "@/lib/protocol";
import { ConnectionState, QuizSocketClient } from "@/lib/socketClient";

export type AppView =
  | "AUTH"
  | "DASHBOARD"
  | "ROOM_LIST"
  | "WAITING_ROOM"
  | "QUIZ_RUNNER"
  | "RESULTS";

export interface ToastMessage {
  id: number;
  type: "success" | "error" | "info";
  text: string;
}

interface QuizContextValue {
  connectionState: ConnectionState;
  reconnect: () => void;
  view: AppView;
  setView: (v: AppView) => void;
  username: string | null;
  busy: boolean;
  rooms: RoomSummary[];
  waitingRoom: WaitingRoomInfo | null;
  activeQuiz: ActiveQuizSession | null;
  personalResult: PersonalScoreResult | null;
  roomResults: RoomResultsData | null;
  toasts: ToastMessage[];
  dismissToast: (id: number) => void;
  tcpLogs: TcpLogEntry[];
  clearTcpLogs: () => void;
  // Protocol actions
  login: (user: string, pass: string) => void;
  register: (user: string, pass: string) => void;
  logout: () => void;
  startPractice: (numQuestions: number, durationSec: number) => void;
  createRoom: (name: string, numQuestions: number, durationSec: number) => void;
  fetchRooms: (navigateToList?: boolean) => void;
  joinRoom: (roomId: number) => void;
  leaveWaitingRoom: () => void;
  startExam: () => void;
  saveExamAnswer: (roomId: number, questionId: number, ans: AnswerChoice) => void;
  submitActiveQuiz: (answers: Record<number, AnswerChoice>) => void;
  viewRoomResults: (roomId: number) => void;
  goHome: () => void;
}

const QuizContext = createContext<QuizContextValue | null>(null);

function nowTimeStr(): string {
  const d = new Date();
  return d.toTimeString().slice(0, 8);
}

export function QuizProvider({ children }: { children: React.ReactNode }) {
  const clientRef = useRef<QuizSocketClient | null>(null);
  if (!clientRef.current) {
    clientRef.current = new QuizSocketClient();
  }

  const [connectionState, setConnectionState] =
    useState<ConnectionState>("disconnected");
  const [view, setView] = useState<AppView>("AUTH");
  const [username, setUsername] = useState<string | null>(null);
  const [busy, setBusy] = useState(false);

  const [rooms, setRooms] = useState<RoomSummary[]>([]);
  const [waitingRoom, setWaitingRoom] = useState<WaitingRoomInfo | null>(null);
  const [activeQuiz, setActiveQuiz] = useState<ActiveQuizSession | null>(null);
  const [personalResult, setPersonalResult] =
    useState<PersonalScoreResult | null>(null);
  const [roomResults, setRoomResults] = useState<RoomResultsData | null>(null);

  const [toasts, setToasts] = useState<ToastMessage[]>([]);
  const [tcpLogs, setTcpLogs] = useState<TcpLogEntry[]>([]);

  const toastIdRef = useRef(1);
  const logIdRef = useRef(1);
  const pendingRoomDraftRef = useRef<{
    name: string;
    numQuestions: number;
    durationSec: number;
  } | null>(null);
  const navigateAfterListRef = useRef(false);
  const usernameRef = useRef<string | null>(null);
  const waitingRoomRef = useRef<WaitingRoomInfo | null>(null);

  useEffect(() => {
    usernameRef.current = username;
  }, [username]);

  useEffect(() => {
    waitingRoomRef.current = waitingRoom;
  }, [waitingRoom]);

  const pushToast = useCallback(
    (type: ToastMessage["type"], text: string) => {
      const id = toastIdRef.current++;
      setToasts((prev) => [...prev.slice(-3), { id, type, text }]);
      setTimeout(() => {
        setToasts((prev) => prev.filter((t) => t.id !== id));
      }, 4500);
    },
    []
  );

  const dismissToast = useCallback((id: number) => {
    setToasts((prev) => prev.filter((t) => t.id !== id));
  }, []);

  const appendLog = useCallback(
    (direction: TcpLogEntry["direction"], message: string) => {
      const id = logIdRef.current++;
      const display =
        message.length > 180 ? `${message.slice(0, 180)}...` : message;
      setTcpLogs((prev) => [
        ...prev.slice(-99),
        { id, timestamp: nowTimeStr(), direction, message: display },
      ]);
    },
    []
  );

  const clearTcpLogs = useCallback(() => setTcpLogs([]), []);

  const sendCmd = useCallback(
    (rawCmd: string, lockUi = true): boolean => {
      const ok = clientRef.current?.sendCommand(rawCmd) ?? false;
      if (!ok) {
        pushToast(
          "error",
          "Chưa kết nối tới Bridge/C Server. Vui lòng bấm Kết nối lại."
        );
        return false;
      }
      appendLog("TX", maskSensitiveCommand(rawCmd));
      if (lockUi) setBusy(true);
      return true;
    },
    [appendLog, pushToast]
  );

  const handleServerLine = useCallback(
    (line: string) => {
      appendLog("RX", line);
      setBusy(false);

      const parts = line.split("|");
      const code = parts[0];
      const tag = parts[1] || "";

      if (code === "503" && tag === "BRIDGE_TCP_ERROR") {
        pushToast("error", translateServerError(code, tag));
        return;
      }

      if (code !== "200") {
        pushToast("error", translateServerError(code, tag));
        return;
      }

      switch (tag) {
        case "REGISTER_OK": {
          pushToast(
            "success",
            "Đăng ký tài khoản thành công! Bạn có thể đăng nhập ngay."
          );
          break;
        }
        case "LOGIN_OK": {
          const user = parts[2] || "";
          setUsername(user);
          setView("DASHBOARD");
          pushToast("success", `Đăng nhập thành công! Xin chào ${user}.`);
          break;
        }
        case "LOGOUT_OK": {
          setUsername(null);
          setWaitingRoom(null);
          setActiveQuiz(null);
          setPersonalResult(null);
          setRoomResults(null);
          setView("AUTH");
          pushToast("info", "Đã đăng xuất.");
          break;
        }
        case "PRACTICE_STARTED": {
          // 200|PRACTICE_STARTED|<pid>|<dur>|<num_q>|<ds_cau_hoi>
          const practiceId = parseInt(parts[2] || "0", 10);
          const durationSec = parseInt(parts[3] || "30", 10);
          const numQuestions = parseInt(parts[4] || "0", 10);
          const payload = parts.slice(5).join("|");
          const questions = parseQuestionsPayload(payload);

          setPersonalResult(null);
          setRoomResults(null);
          setActiveQuiz({
            mode: "PRACTICE",
            sessionId: practiceId,
            roomName: `Luyện tập #${practiceId}`,
            durationSec,
            numQuestions: questions.length || numQuestions,
            questions,
            startedAtMs: Date.now(),
          });
          setView("QUIZ_RUNNER");
          break;
        }
        case "PRACTICE_RESULT": {
          const correct = parseInt(parts[2] || "0", 10);
          const total = parseInt(parts[3] || "0", 10);
          setActiveQuiz((prev) => {
            setPersonalResult({
              mode: "PRACTICE",
              sessionId: prev?.sessionId || 0,
              correct,
              total,
            });
            return null;
          });
          setRoomResults(null);
          setView("RESULTS");
          break;
        }
        case "ROOM_CREATED": {
          const roomId = parseInt(parts[2] || "0", 10);
          const draft = pendingRoomDraftRef.current;
          setWaitingRoom({
            roomId,
            name: draft?.name || `Phòng #${roomId}`,
            host: usernameRef.current || "",
            numQuestions: draft?.numQuestions || 5,
            durationSec: draft?.durationSec || 30,
          });
          pendingRoomDraftRef.current = null;
          setView("WAITING_ROOM");
          pushToast("success", `Tạo phòng thi #${roomId} thành công!`);
          break;
        }
        case "ROOM_LIST": {
          // 200|ROOM_LIST|<count>|<r1>;<r2>;...
          const payload = parts.slice(3).join("|");
          setRooms(parseRoomListPayload(payload));
          if (navigateAfterListRef.current) {
            navigateAfterListRef.current = false;
            setView("ROOM_LIST");
          }
          break;
        }
        case "JOINED_ROOM": {
          // 200|JOINED_ROOM|<id>|<name>|<host>|<num_q>|<dur>
          const roomId = parseInt(parts[2] || "0", 10);
          setWaitingRoom({
            roomId,
            name: parts[3] || `Phòng #${roomId}`,
            host: parts[4] || "",
            numQuestions: parseInt(parts[5] || "0", 10),
            durationSec: parseInt(parts[6] || "0", 10),
          });
          setView("WAITING_ROOM");
          pushToast("success", `Đã vào phòng chờ #${roomId}.`);
          break;
        }
        case "LEFT_ROOM": {
          setWaitingRoom(null);
          setView("DASHBOARD");
          pushToast("info", `Bạn đã rời phòng chờ #${parts[2] || ""}.`);
          break;
        }
        case "HOST_LEFT": {
          setWaitingRoom(null);
          setView("DASHBOARD");
          pushToast(
            "info",
            `Chủ phòng đã hủy phòng chờ #${parts[2] || ""}. Đã quay về trang chính.`
          );
          break;
        }
        case "HOST_CHANGED": {
          const newHost = parts[3] || "";
          setWaitingRoom((prev) => (prev ? { ...prev, host: newHost } : null));
          if (newHost === usernameRef.current) {
            pushToast(
              "success",
              "Chủ phòng cũ đã rời đi — bạn hiện là CHỦ PHÒNG!"
            );
          } else {
            pushToast("info", `Chủ phòng mới là: ${newHost}`);
          }
          break;
        }
        case "EXAM_STARTED": {
          // 200|EXAM_STARTED|<room_id>|<dur>|<num_q>|<ds_cau_hoi>
          const roomId = parseInt(parts[2] || "0", 10);
          const durationSec = parseInt(parts[3] || "30", 10);
          const numQuestions = parseInt(parts[4] || "0", 10);
          const payload = parts.slice(5).join("|");
          const questions = parseQuestionsPayload(payload);
          const roomName = waitingRoomRef.current?.name || `Phòng thi #${roomId}`;

          setWaitingRoom(null);
          setPersonalResult(null);
          setRoomResults(null);
          setActiveQuiz({
            mode: "EXAM",
            sessionId: roomId,
            roomName,
            durationSec,
            numQuestions: questions.length || numQuestions,
            questions,
            startedAtMs: Date.now(),
          });
          setView("QUIZ_RUNNER");
          pushToast("success", `Bài thi phòng #${roomId} đã bắt đầu!`);
          break;
        }
        case "SAVE_ANS_OK": {
          // Silent ACK cho autosave tung cau trong Exam Mode
          break;
        }
        case "SUBMIT_ACK": {
          // 200|SUBMIT_ACK|<room_id>|<correct>|<total>
          const roomId = parseInt(parts[2] || "0", 10);
          const correct = parseInt(parts[3] || "0", 10);
          const total = parseInt(parts[4] || "0", 10);
          setActiveQuiz(null);
          setPersonalResult({
            mode: "EXAM",
            sessionId: roomId,
            correct,
            total,
            submitStatus: "EARLY",
            waitingForRoomEnd: true,
          });
          setView("RESULTS");
          pushToast(
            "success",
            `Nộp bài sớm thành công (${correct}/${total} câu đúng)!`
          );
          break;
        }
        case "EXAM_ENDED": {
          // 200|EXAM_ENDED|<room_id>|<correct>|<total>
          const roomId = parseInt(parts[2] || "0", 10);
          const correct = parseInt(parts[3] || "0", 10);
          const total = parseInt(parts[4] || "0", 10);
          setActiveQuiz(null);
          setPersonalResult((prev) => ({
            mode: "EXAM",
            sessionId: roomId,
            correct,
            total,
            submitStatus:
              prev && prev.sessionId === roomId && prev.submitStatus === "EARLY"
                ? "EARLY"
                : "TIMEOUT",
            waitingForRoomEnd: false,
          }));
          setView((curView) =>
            curView === "QUIZ_RUNNER" || curView === "RESULTS"
              ? "RESULTS"
              : curView
          );
          pushToast(
            "info",
            `Phòng thi #${roomId} đã kết thúc! Kết quả chốt: ${correct}/${total} câu đúng.`
          );
          break;
        }
        case "ROOM_RESULTS": {
          // 200|ROOM_RESULTS|<id>|<name>|<num_q>|<entries>
          const roomId = parseInt(parts[2] || "0", 10);
          const roomName = parts[3] || `Phòng #${roomId}`;
          const numQuestions = parseInt(parts[4] || "0", 10);
          const payload = parts.slice(5).join("|");
          setRoomResults({
            roomId,
            roomName,
            numQuestions,
            entries: parseRoomResultsPayload(payload),
          });
          setView("RESULTS");
          break;
        }
        default: {
          pushToast("info", line);
        }
      }
    },
    [appendLog, pushToast]
  );

  useEffect(() => {
    const client = clientRef.current!;
    const unsubState = client.onStateChange((st) => {
      setConnectionState(st);
      if (st === "connected") {
        appendLog("SYS", "Connected to WS-TCP Bridge (ws://localhost:8080)");
      } else if (st === "disconnected") {
        appendLog("SYS", "Disconnected from Bridge / C Server");
        setBusy(false);
        setUsername(null);
        setWaitingRoom(null);
        setActiveQuiz(null);
        setView("AUTH");
      }
    });
    const unsubLine = client.onLine(handleServerLine);
    client.connect();

    return () => {
      unsubState();
      unsubLine();
      client.disconnect();
    };
  }, [appendLog, handleServerLine]);

  const reconnect = useCallback(() => {
    clientRef.current?.disconnect();
    clientRef.current?.connect();
  }, []);

  const login = useCallback(
    (user: string, pass: string) => {
      sendCmd(`${CMD.LOGIN}|${user}|${pass}`);
    },
    [sendCmd]
  );

  const register = useCallback(
    (user: string, pass: string) => {
      sendCmd(`${CMD.REGISTER}|${user}|${pass}`);
    },
    [sendCmd]
  );

  const logout = useCallback(() => {
    sendCmd(CMD.LOGOUT);
  }, [sendCmd]);

  const startPractice = useCallback(
    (numQuestions: number, durationSec: number) => {
      sendCmd(`${CMD.START_PRACTICE}|${numQuestions}|${durationSec}`);
    },
    [sendCmd]
  );

  const createRoom = useCallback(
    (name: string, numQuestions: number, durationSec: number) => {
      pendingRoomDraftRef.current = { name, numQuestions, durationSec };
      sendCmd(`${CMD.CREATE_ROOM}|${name}|${numQuestions}|${durationSec}`);
    },
    [sendCmd]
  );

  const fetchRooms = useCallback(
    (navigateToList = true) => {
      navigateAfterListRef.current = navigateToList;
      sendCmd(CMD.LIST_ROOMS);
    },
    [sendCmd]
  );

  const joinRoom = useCallback(
    (roomId: number) => {
      sendCmd(`${CMD.JOIN_ROOM}|${roomId}`);
    },
    [sendCmd]
  );

  const leaveWaitingRoom = useCallback(() => {
    if (!waitingRoom) return;
    sendCmd(`${CMD.LEAVE_ROOM}|${waitingRoom.roomId}`);
  }, [sendCmd, waitingRoom]);

  const startExam = useCallback(() => {
    if (!waitingRoom) return;
    sendCmd(`${CMD.START_EXAM}|${waitingRoom.roomId}`);
  }, [sendCmd, waitingRoom]);

  const saveExamAnswer = useCallback(
    (roomId: number, questionId: number, ans: AnswerChoice) => {
      sendCmd(`${CMD.SAVE_ANS}|${roomId}|${questionId}:${ans}`, false);
    },
    [sendCmd]
  );

  const submitActiveQuiz = useCallback(
    (answers: Record<number, AnswerChoice>) => {
      if (!activeQuiz) return;
      const ansStr = formatAnswersList(activeQuiz.questions, answers);
      if (activeQuiz.mode === "EXAM") {
        sendCmd(`${CMD.SUBMIT_EXAM}|${activeQuiz.sessionId}|${ansStr}`);
      } else {
        sendCmd(`${CMD.SUBMIT_PRACTICE}|${activeQuiz.sessionId}|${ansStr}`);
      }
    },
    [activeQuiz, sendCmd]
  );

  const viewRoomResults = useCallback(
    (roomId: number) => {
      sendCmd(`${CMD.VIEW_RESULTS}|${roomId}`);
    },
    [sendCmd]
  );

  const goHome = useCallback(() => {
    setPersonalResult(null);
    setRoomResults(null);
    setView("DASHBOARD");
  }, []);

  return (
    <QuizContext.Provider
      value={{
        connectionState,
        reconnect,
        view,
        setView,
        username,
        busy,
        rooms,
        waitingRoom,
        activeQuiz,
        personalResult,
        roomResults,
        toasts,
        dismissToast,
        tcpLogs,
        clearTcpLogs,
        login,
        register,
        logout,
        startPractice,
        createRoom,
        fetchRooms,
        joinRoom,
        leaveWaitingRoom,
        startExam,
        saveExamAnswer,
        submitActiveQuiz,
        viewRoomResults,
        goHome,
      }}
    >
      {children}
    </QuizContext.Provider>
  );
}

export function useQuiz(): QuizContextValue {
  const ctx = useContext(QuizContext);
  if (!ctx) {
    throw new Error("useQuiz must be used within QuizProvider");
  }
  return ctx;
}
