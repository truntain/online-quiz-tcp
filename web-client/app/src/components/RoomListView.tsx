"use client";

import React, { useState } from "react";
import {
  ArrowLeft,
  Clock,
  Eye,
  FileQuestion,
  LogIn,
  RefreshCw,
  Users,
} from "lucide-react";
import { useQuiz } from "@/context/QuizContext";
import { RoomStatus } from "@/lib/protocol";

export function RoomListView() {
  const { rooms, busy, fetchRooms, joinRoom, viewRoomResults, goHome } =
    useQuiz();
  const [filter, setFilter] = useState<"ALL" | RoomStatus>("ALL");

  const filtered =
    filter === "ALL" ? rooms : rooms.filter((r) => r.status === filter);

  const renderStatusBadge = (status: RoomStatus) => {
    if (status === "WAITING") {
      return (
        <span className="inline-flex items-center gap-1.5 rounded-full border border-emerald-200 bg-emerald-50 px-2.5 py-0.5 text-xs font-semibold text-emerald-700">
          <span className="h-1.5 w-1.5 rounded-full bg-emerald-500" />
          Chưa bắt đầu
        </span>
      );
    }
    if (status === "ONGOING") {
      return (
        <span className="inline-flex items-center gap-1.5 rounded-full border border-amber-200 bg-amber-50 px-2.5 py-0.5 text-xs font-semibold text-amber-700">
          <span className="h-1.5 w-1.5 animate-pulse rounded-full bg-amber-500" />
          Đang diễn ra
        </span>
      );
    }
    return (
      <span className="inline-flex items-center gap-1.5 rounded-full border border-slate-200 bg-slate-100 px-2.5 py-0.5 text-xs font-semibold text-slate-600">
        Đã kết thúc
      </span>
    );
  };

  return (
    <div className="mx-auto max-w-6xl px-4 py-6 sm:py-8">
      {/* Header */}
      <div className="mb-5 flex flex-wrap items-center justify-between gap-3">
        <div className="flex items-center gap-3">
          <button
            type="button"
            onClick={goHome}
            className="inline-flex items-center gap-1.5 rounded-xl border border-slate-200 bg-white px-3 py-2 text-xs font-semibold text-slate-700 hover:bg-slate-50"
          >
            <ArrowLeft className="h-4 w-4" />
            Trang chính
          </button>
          <div>
            <h1 className="text-lg font-bold text-slate-900 sm:text-xl">
              Danh sách phòng thi ({rooms.length})
            </h1>
            <p className="text-xs text-slate-500">
              Tham gia phòng đang chờ hoặc xem bảng điểm các phòng đã kết thúc
            </p>
          </div>
        </div>

        <button
          type="button"
          disabled={busy}
          onClick={() => fetchRooms(false)}
          className="inline-flex items-center gap-1.5 rounded-xl border border-slate-200 bg-white px-3.5 py-2 text-xs font-semibold text-slate-700 shadow-2xs hover:bg-slate-50 disabled:opacity-50"
        >
          <RefreshCw className={`h-3.5 w-3.5 ${busy ? "animate-spin" : ""}`} />
          Làm mới
        </button>
      </div>

      {/* Filter pills */}
      <div className="mb-4 flex flex-wrap gap-2">
        {(
          [
            { key: "ALL", label: "Tất cả" },
            { key: "WAITING", label: "Chưa bắt đầu" },
            { key: "ONGOING", label: "Đang diễn ra" },
            { key: "FINISHED", label: "Đã kết thúc" },
          ] as const
        ).map((tab) => (
          <button
            key={tab.key}
            type="button"
            onClick={() => setFilter(tab.key)}
            className={`rounded-lg px-3 py-1.5 text-xs font-semibold transition ${
              filter === tab.key
                ? "bg-blue-600 text-white shadow-2xs"
                : "border border-slate-200 bg-white text-slate-600 hover:bg-slate-50"
            }`}
          >
            {tab.label}
          </button>
        ))}
      </div>

      {/* Table card */}
      <div className="overflow-hidden rounded-2xl border border-slate-200 bg-white shadow-xs">
        {filtered.length === 0 ? (
          <div className="px-6 py-12 text-center">
            <p className="text-sm font-medium text-slate-600">
              Không có phòng thi nào trong mục này.
            </p>
            <p className="mt-1 text-xs text-slate-400">
              Quay về trang chính để tạo phòng mới hoặc bấm Làm mới.
            </p>
          </div>
        ) : (
          <div className="overflow-x-auto">
            <table className="w-full text-left text-sm">
              <thead className="border-b border-slate-200 bg-slate-50 text-xs font-semibold uppercase tracking-wide text-slate-500">
                <tr>
                  <th className="px-4 py-3">ID</th>
                  <th className="px-4 py-3">Tên phòng</th>
                  <th className="px-4 py-3">Chủ phòng</th>
                  <th className="px-4 py-3">Cấu trúc</th>
                  <th className="px-4 py-3">Thí sinh</th>
                  <th className="px-4 py-3">Trạng thái</th>
                  <th className="px-4 py-3 text-right">Hành động</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-slate-100">
                {filtered.map((room) => (
                  <tr
                    key={room.roomId}
                    className="transition hover:bg-slate-50/80"
                  >
                    <td className="px-4 py-3 font-mono text-xs font-bold text-slate-500">
                      #{room.roomId}
                    </td>
                    <td className="px-4 py-3 font-semibold text-slate-900">
                      {room.name}
                    </td>
                    <td className="px-4 py-3 text-xs font-medium text-slate-600">
                      {room.host}
                    </td>
                    <td className="px-4 py-3 text-xs text-slate-600">
                      <span className="inline-flex items-center gap-1">
                        <FileQuestion className="h-3.5 w-3.5 text-slate-400" />
                        {room.numQuestions} câu
                      </span>
                      <span className="mx-1.5 text-slate-300">•</span>
                      <span className="inline-flex items-center gap-1">
                        <Clock className="h-3.5 w-3.5 text-slate-400" />
                        {room.durationSec}s
                      </span>
                    </td>
                    <td className="px-4 py-3 text-xs font-medium text-slate-600">
                      <span className="inline-flex items-center gap-1">
                        <Users className="h-3.5 w-3.5 text-slate-400" />
                        {room.playerCount}
                      </span>
                    </td>
                    <td className="px-4 py-3">
                      {renderStatusBadge(room.status)}
                    </td>
                    <td className="px-4 py-3 text-right">
                      {room.status === "WAITING" && (
                        <button
                          type="button"
                          disabled={busy}
                          onClick={() => joinRoom(room.roomId)}
                          className="inline-flex items-center gap-1.5 rounded-lg bg-blue-600 px-3 py-1.5 text-xs font-semibold text-white hover:bg-blue-700 disabled:opacity-50"
                        >
                          <LogIn className="h-3.5 w-3.5" />
                          Tham gia
                        </button>
                      )}
                      {room.status === "ONGOING" && (
                        <span className="text-xs font-medium text-slate-400">
                          Đang thi...
                        </span>
                      )}
                      {room.status === "FINISHED" && (
                        <button
                          type="button"
                          disabled={busy}
                          onClick={() => viewRoomResults(room.roomId)}
                          className="inline-flex items-center gap-1.5 rounded-lg border border-slate-200 bg-white px-3 py-1.5 text-xs font-semibold text-slate-700 hover:bg-slate-50 disabled:opacity-50"
                        >
                          <Eye className="h-3.5 w-3.5" />
                          Xem điểm
                        </button>
                      )}
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}
      </div>
    </div>
  );
}
