"use client";

import React from "react";
import {
  Award,
  CheckCircle2,
  Clock,
  Home,
  LayoutList,
  Loader2,
  Trophy,
} from "lucide-react";
import { useQuiz } from "@/context/QuizContext";

export function ResultsView() {
  const {
    username,
    personalResult,
    roomResults,
    busy,
    viewRoomResults,
    fetchRooms,
    goHome,
  } = useQuiz();

  const percent =
    personalResult && personalResult.total > 0
      ? Math.round((personalResult.correct / personalResult.total) * 100)
      : 0;

  return (
    <div className="mx-auto max-w-3xl px-4 py-8">
      {/* Personal Score Card */}
      {personalResult && (
        <div className="mb-6 rounded-2xl border border-slate-200 bg-white p-6 text-center shadow-xs sm:p-8">
          <div className="mx-auto mb-3 flex h-14 w-14 items-center justify-center rounded-2xl bg-blue-50 text-blue-600">
            <Award className="h-8 w-8" />
          </div>

          <p className="text-xs font-bold uppercase tracking-wider text-blue-600">
            {personalResult.mode === "EXAM"
              ? `Kết quả phòng thi #${personalResult.sessionId}`
              : `Kết quả luyện tập #${personalResult.sessionId}`}
          </p>

          <div className="mt-2 text-4xl font-extrabold text-slate-900">
            {personalResult.correct}{" "}
            <span className="text-xl font-semibold text-slate-400">
              / {personalResult.total} câu đúng
            </span>
          </div>

          <div className="mt-2 inline-flex items-center gap-2">
            <span className="rounded-full bg-slate-100 px-3 py-1 text-xs font-semibold text-slate-700">
              Tỷ lệ chính xác: {percent}%
            </span>
            {personalResult.submitStatus === "EARLY" && (
              <span className="inline-flex items-center gap-1 rounded-full bg-emerald-50 px-3 py-1 text-xs font-semibold text-emerald-700">
                <CheckCircle2 className="h-3.5 w-3.5" />
                Nộp sớm (EARLY)
              </span>
            )}
            {personalResult.submitStatus === "TIMEOUT" && (
              <span className="inline-flex items-center gap-1 rounded-full bg-amber-50 px-3 py-1 text-xs font-semibold text-amber-700">
                <Clock className="h-3.5 w-3.5" />
                Hết giờ (TIMEOUT)
              </span>
            )}
          </div>

          {personalResult.mode === "EXAM" &&
            personalResult.waitingForRoomEnd && (
              <div className="mt-5 flex items-center justify-center gap-2 rounded-xl border border-blue-100 bg-blue-50 px-4 py-3 text-xs font-medium text-blue-800">
                <Loader2 className="h-4 w-4 animate-spin text-blue-600" />
                Bạn đã nộp bài sớm. Chờ phòng thi hết giờ để xem bảng xếp hạng
                chung của cả phòng...
              </div>
            )}

          {personalResult.mode === "EXAM" &&
            !personalResult.waitingForRoomEnd &&
            !roomResults && (
              <div className="mt-5">
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => viewRoomResults(personalResult.sessionId)}
                  className="inline-flex items-center gap-2 rounded-xl bg-blue-600 px-5 py-2.5 text-sm font-semibold text-white shadow-sm hover:bg-blue-700 disabled:opacity-50"
                >
                  <Trophy className="h-4 w-4" />
                  Xem bảng xếp hạng phòng #{personalResult.sessionId}
                </button>
              </div>
            )}
        </div>
      )}

      {/* Room Leaderboard Table */}
      {roomResults && (
        <div className="mb-6 overflow-hidden rounded-2xl border border-slate-200 bg-white shadow-xs">
          <div className="border-b border-slate-200 bg-slate-50 px-5 py-4">
            <div className="flex items-center gap-2">
              <Trophy className="h-5 w-5 text-amber-500" />
              <h2 className="text-base font-bold text-slate-900">
                Bảng xếp hạng — Phòng #{roomResults.roomId}:{" "}
                {roomResults.roomName}
              </h2>
            </div>
            <p className="mt-0.5 text-xs text-slate-500">
              Tổng số câu: {roomResults.numQuestions} • Dữ liệu lưu bền vững tại{" "}
              <code>data/rooms_history.txt</code>
            </p>
          </div>

          {roomResults.entries.length === 0 ? (
            <div className="px-5 py-8 text-center text-sm text-slate-500">
              Không có dữ liệu thí sinh trong phòng này.
            </div>
          ) : (
            <table className="w-full text-left text-sm">
              <thead className="border-b border-slate-200 bg-white text-xs font-semibold uppercase text-slate-500">
                <tr>
                  <th className="px-5 py-3">Hạng</th>
                  <th className="px-5 py-3">Thí sinh</th>
                  <th className="px-5 py-3">Số câu đúng</th>
                  <th className="px-5 py-3 text-right">Trạng thái nộp</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-slate-100">
                {roomResults.entries.map((entry, idx) => {
                  const isMe = entry.username === username;
                  const medal =
                    idx === 0 ? "🥇" : idx === 1 ? "🥈" : idx === 2 ? "🥉" : `#${idx + 1}`;
                  return (
                    <tr
                      key={`${entry.username}-${idx}`}
                      className={isMe ? "bg-blue-50/60" : ""}
                    >
                      <td className="px-5 py-3 font-bold text-slate-700">
                        {medal}
                      </td>
                      <td className="px-5 py-3 font-semibold text-slate-900">
                        {entry.username}
                        {isMe && (
                          <span className="ml-2 rounded bg-blue-100 px-1.5 py-0.5 text-[10px] font-bold text-blue-700">
                            Bạn
                          </span>
                        )}
                      </td>
                      <td className="px-5 py-3 font-mono font-bold text-slate-800">
                        {entry.score} / {roomResults.numQuestions}
                      </td>
                      <td className="px-5 py-3 text-right">
                        {entry.submitStatus === "EARLY" ? (
                          <span className="rounded-full bg-emerald-50 px-2.5 py-0.5 text-xs font-semibold text-emerald-700">
                            EARLY
                          </span>
                        ) : (
                          <span className="rounded-full bg-amber-50 px-2.5 py-0.5 text-xs font-semibold text-amber-700">
                            TIMEOUT
                          </span>
                        )}
                      </td>
                    </tr>
                  );
                })}
              </tbody>
            </table>
          )}
        </div>
      )}

      {/* Navigation buttons */}
      <div className="flex flex-wrap items-center justify-center gap-3">
        <button
          type="button"
          onClick={goHome}
          className="inline-flex items-center gap-2 rounded-xl bg-slate-900 px-5 py-2.5 text-sm font-semibold text-white hover:bg-slate-800"
        >
          <Home className="h-4 w-4" />
          Về trang chính
        </button>
        <button
          type="button"
          disabled={busy}
          onClick={() => fetchRooms(true)}
          className="inline-flex items-center gap-2 rounded-xl border border-slate-200 bg-white px-5 py-2.5 text-sm font-semibold text-slate-700 hover:bg-slate-50 disabled:opacity-50"
        >
          <LayoutList className="h-4 w-4" />
          Danh sách phòng thi
        </button>
      </div>
    </div>
  );
}
