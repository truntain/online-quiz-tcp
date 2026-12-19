"use client";

import React from "react";
import {
  Clock,
  Crown,
  FileQuestion,
  Loader2,
  LogOut,
  Play,
  Radio,
} from "lucide-react";
import { useQuiz } from "@/context/QuizContext";

export function WaitingRoomView() {
  const { waitingRoom, username, busy, startExam, leaveWaitingRoom } =
    useQuiz();

  if (!waitingRoom) return null;

  const isHost = waitingRoom.host === username;

  return (
    <div className="mx-auto flex min-h-[calc(100vh-5rem)] max-w-2xl flex-col justify-center px-4 py-8">
      <div className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm sm:p-8">
        {/* Top pill */}
        <div className="mb-4 flex items-center justify-between">
          <span className="inline-flex items-center gap-1.5 rounded-full border border-emerald-200 bg-emerald-50 px-3 py-1 text-xs font-semibold text-emerald-700">
            <Radio className="h-3.5 w-3.5 animate-pulse" />
            Phòng chờ Realtime • #{waitingRoom.roomId}
          </span>
          {isHost && (
            <span className="inline-flex items-center gap-1 rounded-full bg-amber-50 px-2.5 py-1 text-xs font-semibold text-amber-700">
              <Crown className="h-3.5 w-3.5" />
              Bạn là Chủ phòng
            </span>
          )}
        </div>

        <h1 className="text-2xl font-bold text-slate-900">
          {waitingRoom.name}
        </h1>
        <p className="mt-1 text-sm text-slate-500">
          Chủ phòng:{" "}
          <span className="font-semibold text-slate-800">
            {waitingRoom.host}
          </span>
        </p>

        {/* Info Grid */}
        <div className="my-6 grid grid-cols-2 gap-3">
          <div className="rounded-xl border border-slate-200 bg-slate-50 p-4">
            <div className="flex items-center gap-1.5 text-xs font-medium text-slate-500">
              <FileQuestion className="h-4 w-4 text-blue-600" />
              Số lượng câu hỏi
            </div>
            <div className="mt-1 text-xl font-bold text-slate-900">
              {waitingRoom.numQuestions} câu
            </div>
          </div>
          <div className="rounded-xl border border-slate-200 bg-slate-50 p-4">
            <div className="flex items-center gap-1.5 text-xs font-medium text-slate-500">
              <Clock className="h-4 w-4 text-blue-600" />
              Thời gian làm bài
            </div>
            <div className="mt-1 text-xl font-bold text-slate-900">
              {waitingRoom.durationSec} giây
            </div>
          </div>
        </div>

        {/* Status box */}
        <div className="mb-6 flex items-center gap-3 rounded-xl border border-blue-100 bg-blue-50/70 px-4 py-3 text-xs text-blue-800 sm:text-sm">
          <Loader2 className="h-4 w-4 shrink-0 animate-spin text-blue-600" />
          {isHost ? (
            <span>
              Các thí sinh khác có thể tham gia phòng{" "}
              <strong>#{waitingRoom.roomId}</strong> ngay lúc này. Khi đã đủ
              người, bấm <strong>Bắt đầu thi ngay</strong> để Server trộn đề và
              gửi đồng loạt tới cả phòng.
            </span>
          ) : (
            <span>
              Đang chờ chủ phòng <strong>{waitingRoom.host}</strong> bấm bắt
              đầu. Màn hình sẽ tự động chuyển sang bài thi ngay khi nhận bản tin{" "}
              <code>EXAM_STARTED</code> từ Server.
            </span>
          )}
        </div>

        {/* Actions */}
        <div className="flex flex-col gap-3 sm:flex-row">
          {isHost && (
            <button
              type="button"
              disabled={busy}
              onClick={startExam}
              className="flex flex-1 items-center justify-center gap-2 rounded-xl bg-blue-600 px-5 py-3 text-sm font-semibold text-white shadow-sm transition hover:bg-blue-700 disabled:opacity-50"
            >
              <Play className="h-4 w-4" />
              Bắt đầu thi ngay (START_EXAM)
            </button>
          )}
          <button
            type="button"
            disabled={busy}
            onClick={leaveWaitingRoom}
            className="flex items-center justify-center gap-2 rounded-xl border border-slate-200 bg-white px-5 py-3 text-sm font-semibold text-slate-700 transition hover:border-rose-200 hover:bg-rose-50 hover:text-rose-700 disabled:opacity-50"
          >
            <LogOut className="h-4 w-4" />
            Rời phòng chờ
          </button>
        </div>
      </div>
    </div>
  );
}
