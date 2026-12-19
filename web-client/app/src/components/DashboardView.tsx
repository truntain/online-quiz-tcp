"use client";

import React, { useState } from "react";
import {
  BookOpen,
  LayoutList,
  Play,
  PlusCircle,
  Sparkles,
  Trophy,
} from "lucide-react";
import { useQuiz } from "@/context/QuizContext";
import { validateRoomName } from "@/lib/protocol";

export function DashboardView() {
  const { username, busy, startPractice, createRoom, fetchRooms } = useQuiz();

  // Practice form state
  const [practiceQ, setPracticeQ] = useState(5);
  const [practiceSec, setPracticeSec] = useState(30);

  // Create room form state
  const [roomName, setRoomName] = useState("");
  const [roomQ, setRoomQ] = useState(5);
  const [roomSec, setRoomSec] = useState(30);
  const [roomError, setRoomError] = useState<string | null>(null);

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
            Chọn luyện tập cá nhân, tạo phòng thi mới hoặc tham gia phòng thi
            đang chờ cùng mọi người.
          </p>
        </div>

        <button
          type="button"
          disabled={busy}
          onClick={() => fetchRooms(true)}
          className="inline-flex shrink-0 items-center justify-center gap-2 rounded-xl bg-blue-600 px-5 py-3 text-sm font-semibold text-white shadow-sm transition hover:bg-blue-700 disabled:opacity-50"
        >
          <LayoutList className="h-4 w-4" />
          Danh sách phòng thi & Bảng điểm
        </button>
      </div>

      {/* Two main cards */}
      <div className="grid gap-6 md:grid-cols-2">
        {/* Card 1: Practice Mode */}
        <div className="flex flex-col rounded-2xl border border-slate-200 bg-white p-6 shadow-xs">
          <div className="mb-4 flex items-center gap-3">
            <div className="flex h-10 w-10 items-center justify-center rounded-xl bg-emerald-50 text-emerald-600">
              <BookOpen className="h-5 w-5" />
            </div>
            <div>
              <h2 className="text-base font-bold text-slate-900">
                Chế độ Luyện tập
              </h2>
              <p className="text-xs text-slate-500">
                Tự chọn số câu & thời gian — chấm điểm ngay khi nộp
              </p>
            </div>
          </div>

          <form onSubmit={handlePractice} className="mt-2 flex flex-1 flex-col gap-4">
            <div className="grid grid-cols-2 gap-3">
              <div>
                <label className="mb-1 block text-xs font-semibold text-slate-700">
                  Số lượng câu (1–50)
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
            <div className="flex h-10 w-10 items-center justify-center rounded-xl bg-indigo-50 text-indigo-600">
              <PlusCircle className="h-5 w-5" />
            </div>
            <div>
              <h2 className="text-base font-bold text-slate-900">
                Tạo phòng thi mới
              </h2>
              <p className="text-xs text-slate-500">
                Bạn làm chủ phòng, thi cùng thí sinh khác & xếp hạng
              </p>
            </div>
          </div>

          <form onSubmit={handleCreateRoom} className="mt-2 flex flex-1 flex-col gap-4">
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
                  Số lượng câu (1–50)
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
                  Thời gian thi (giây)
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
                Tạo phòng & Vào phòng chờ
              </button>
            </div>
          </form>
        </div>
      </div>
    </div>
  );
}
