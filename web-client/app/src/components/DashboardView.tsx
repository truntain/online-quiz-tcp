"use client";

import React, { useState } from "react";
import {
  BookOpen,
  DoorOpen,
  LayoutList,
  Play,
  PlusCircle,
  Sparkles,
  Trophy,
} from "lucide-react";
import { useQuiz } from "@/context/QuizContext";
import { validateRoomName } from "@/lib/protocol";

export function DashboardView() {
  const { username, busy, startPractice, createRoom, joinRoom, fetchRooms } =
    useQuiz();

  // Practice form state
  const [practiceQ, setPracticeQ] = useState(5);
  const [practiceSec, setPracticeSec] = useState(30);

  // Create room form state
  const [roomName, setRoomName] = useState("");
  const [roomQ, setRoomQ] = useState(5);
  const [roomSec, setRoomSec] = useState(30);
  const [roomError, setRoomError] = useState<string | null>(null);

  // Join waiting room by ID form state
  const [joinRoomId, setJoinRoomId] = useState("");
  const [joinError, setJoinError] = useState<string | null>(null);

  const handlePractice = (e: React.FormEvent) => {
    e.preventDefault();
    const q = Math.max(1, Math.min(50, Number(practiceQ) || 5));
    const sec = Math.max(10, Math.min(3600, Number(practiceSec) || 30));
    startPractice(q, sec);
  };

  const handleCreateRoom = (e: React.FormEvent) => {
    e.preventDefault();
    setRoomError(null);
    const err = validateRoomName(roomName);
    if (err) {
      setRoomError(err);
      return;
    }
    const q = Math.max(1, Math.min(50, Number(roomQ) || 5));
    const sec = Math.max(10, Math.min(3600, Number(roomSec) || 30));
    createRoom(roomName.trim(), q, sec);
  };

  const handleJoinRoom = (e: React.FormEvent) => {
    e.preventDefault();
    setJoinError(null);
    const id = parseInt(joinRoomId.trim(), 10);
    if (Number.isNaN(id) || id <= 0) {
      setJoinError("Vui lòng nhập mã phòng hợp lệ (số nguyên dương).");
      return;
    }
    joinRoom(id);
  };

  return (
    <div className="mx-auto max-w-6xl px-4 py-6 sm:py-8">
      {/* Welcome Banner */}
      <div className="mb-6 flex flex-col justify-between gap-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-xs sm:flex-row sm:items-center sm:p-6">
        <div>
          <div className="inline-flex items-center gap-1.5 rounded-full bg-blue-50 px-2.5 py-0.5 text-xs font-semibold text-blue-700">
            <Sparkles className="h-3.5 w-3.5" />
            Ngân hàng 50 câu hỏi Lập trình mạng
          </div>
          <h1 className="mt-2 text-xl font-bold text-slate-900 sm:text-2xl">
            Xin chào, {username}!
          </h1>
          <p className="mt-1 text-sm text-slate-500">
            Chọn luyện tập cá nhân, tạo phòng thi mới hoặc nhập mã phòng để vào
            phòng chờ thi cùng mọi người.
          </p>
        </div>

        <button
          type="button"
          disabled={busy}
          onClick={() => fetchRooms(true)}
          className="inline-flex shrink-0 items-center justify-center gap-2 rounded-xl bg-slate-900 px-5 py-3 text-sm font-semibold text-white shadow-sm transition hover:bg-slate-800 disabled:opacity-50"
        >
          <LayoutList className="h-4 w-4" />
          Danh sách phòng & Bảng điểm
        </button>
      </div>

      {/* Three separate feature cards */}
      <div className="grid gap-6 md:grid-cols-3">
        {/* Card 1: Practice Mode */}
        <div className="flex flex-col rounded-2xl border border-slate-200 bg-white p-6 shadow-xs">
          <div className="mb-4 flex items-center gap-3">
            <div className="flex h-10 w-10 shrink-0 items-center justify-center rounded-xl bg-emerald-50 text-emerald-600">
              <BookOpen className="h-5 w-5" />
            </div>
            <div>
              <h2 className="text-base font-bold text-slate-900">
                Chế độ Luyện tập
              </h2>
              <p className="text-xs text-slate-500">
                Tự chọn số câu & thời gian — chấm ngay
              </p>
            </div>
          </div>

          <form
            onSubmit={handlePractice}
            className="mt-2 flex flex-1 flex-col gap-4"
          >
            <div className="grid grid-cols-2 gap-3">
              <div>
                <label className="mb-1 block text-xs font-semibold text-slate-700">
                  Số câu (1–50)
                </label>
                <input
                  type="number"
                  min={1}
                  max={50}
                  value={practiceQ}
                  onChange={(e) => setPracticeQ(Number(e.target.value))}
                  className="w-full rounded-xl border border-slate-300 px-3 py-2 text-sm text-slate-900 outline-none focus:border-emerald-500 focus:ring-2 focus:ring-emerald-100"
                />
              </div>
              <div>
                <label className="mb-1 block text-xs font-semibold text-slate-700">
                  Thời gian (giây)
                </label>
                <input
                  type="number"
                  min={10}
                  max={3600}
                  value={practiceSec}
                  onChange={(e) => setPracticeSec(Number(e.target.value))}
                  className="w-full rounded-xl border border-slate-300 px-3 py-2 text-sm text-slate-900 outline-none focus:border-emerald-500 focus:ring-2 focus:ring-emerald-100"
                />
              </div>
            </div>

            <div className="mt-auto pt-2">
              <button
                type="submit"
                disabled={busy}
                className="flex w-full items-center justify-center gap-2 rounded-xl bg-emerald-600 px-4 py-2.5 text-sm font-semibold text-white shadow-xs transition hover:bg-emerald-700 disabled:opacity-50"
              >
                <Play className="h-4 w-4" />
                Bắt đầu luyện tập
              </button>
            </div>
          </form>
        </div>

        {/* Card 2: Create Exam Room */}
        <div className="flex flex-col rounded-2xl border border-slate-200 bg-white p-6 shadow-xs">
          <div className="mb-4 flex items-center gap-3">
            <div className="flex h-10 w-10 shrink-0 items-center justify-center rounded-xl bg-indigo-50 text-indigo-600">
              <PlusCircle className="h-5 w-5" />
            </div>
            <div>
              <h2 className="text-base font-bold text-slate-900">
                Tạo phòng thi mới
              </h2>
              <p className="text-xs text-slate-500">
                Tạo phòng & làm chủ phòng (CREATE_ROOM)
              </p>
            </div>
          </div>

          <form
            onSubmit={handleCreateRoom}
            className="mt-2 flex flex-1 flex-col gap-4"
          >
            <div>
              <label className="mb-1 block text-xs font-semibold text-slate-700">
                Tên phòng thi
              </label>
              <input
                type="text"
                value={roomName}
                onChange={(e) => setRoomName(e.target.value)}
                placeholder="Ví dụ: Thi_Giua_Ky_LTM"
                className="w-full rounded-xl border border-slate-300 px-3 py-2 text-sm text-slate-900 outline-none focus:border-indigo-500 focus:ring-2 focus:ring-indigo-100"
              />
            </div>

            <div className="grid grid-cols-2 gap-3">
              <div>
                <label className="mb-1 block text-xs font-semibold text-slate-700">
                  Số câu (1–50)
                </label>
                <input
                  type="number"
                  min={1}
                  max={50}
                  value={roomQ}
                  onChange={(e) => setRoomQ(Number(e.target.value))}
                  className="w-full rounded-xl border border-slate-300 px-3 py-2 text-sm text-slate-900 outline-none focus:border-indigo-500 focus:ring-2 focus:ring-indigo-100"
                />
              </div>
              <div>
                <label className="mb-1 block text-xs font-semibold text-slate-700">
                  Thời gian (giây)
                </label>
                <input
                  type="number"
                  min={10}
                  max={3600}
                  value={roomSec}
                  onChange={(e) => setRoomSec(Number(e.target.value))}
                  className="w-full rounded-xl border border-slate-300 px-3 py-2 text-sm text-slate-900 outline-none focus:border-indigo-500 focus:ring-2 focus:ring-indigo-100"
                />
              </div>
            </div>

            {roomError && (
              <p className="text-xs font-medium text-rose-600">{roomError}</p>
            )}

            <div className="mt-auto pt-2">
              <button
                type="submit"
                disabled={busy}
                className="flex w-full items-center justify-center gap-2 rounded-xl bg-indigo-600 px-4 py-2.5 text-sm font-semibold text-white shadow-xs transition hover:bg-indigo-700 disabled:opacity-50"
              >
                <Trophy className="h-4 w-4" />
                Tạo phòng thi
              </button>
            </div>
          </form>
        </div>

        {/* Card 3: Join Waiting Room (Separate Feature) */}
        <div className="flex flex-col rounded-2xl border border-slate-200 bg-white p-6 shadow-xs">
          <div className="mb-4 flex items-center gap-3">
            <div className="flex h-10 w-10 shrink-0 items-center justify-center rounded-xl bg-blue-50 text-blue-600">
              <DoorOpen className="h-5 w-5" />
            </div>
            <div>
              <h2 className="text-base font-bold text-slate-900">
                Vào phòng chờ
              </h2>
              <p className="text-xs text-slate-500">
                Tham gia phòng chưa bắt đầu (JOIN_ROOM)
              </p>
            </div>
          </div>

          <form
            onSubmit={handleJoinRoom}
            className="mt-2 flex flex-1 flex-col gap-4"
          >
            <div>
              <label className="mb-1 block text-xs font-semibold text-slate-700">
                Mã phòng thi (#ID)
              </label>
              <input
                type="number"
                min={1}
                value={joinRoomId}
                onChange={(e) => {
                  setJoinRoomId(e.target.value);
                  setJoinError(null);
                }}
                placeholder="Ví dụ: 1"
                className="w-full rounded-xl border border-slate-300 px-3 py-2 text-sm text-slate-900 outline-none focus:border-blue-500 focus:ring-2 focus:ring-blue-100"
              />
              <p className="mt-1.5 text-[11px] text-slate-400">
                Chỉ vào được phòng ở trạng thái <strong>WAITING</strong> (Chưa
                bắt đầu).
              </p>
            </div>

            {joinError && (
              <p className="text-xs font-medium text-rose-600">{joinError}</p>
            )}

            <div className="mt-auto space-y-2 pt-2">
              <button
                type="submit"
                disabled={busy}
                className="flex w-full items-center justify-center gap-2 rounded-xl bg-blue-600 px-4 py-2.5 text-sm font-semibold text-white shadow-xs transition hover:bg-blue-700 disabled:opacity-50"
              >
                <DoorOpen className="h-4 w-4" />
                Vào phòng chờ
              </button>
              <button
                type="button"
                disabled={busy}
                onClick={() => fetchRooms(true)}
                className="w-full rounded-xl border border-slate-200 bg-white px-4 py-2 text-xs font-semibold text-slate-600 transition hover:bg-slate-50 disabled:opacity-50"
              >
                Hoặc chọn từ Danh sách phòng
              </button>
            </div>
          </form>
        </div>
      </div>
    </div>
  );
}
