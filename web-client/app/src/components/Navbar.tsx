"use client";

import React from "react";
import {
  GraduationCap,
  LogOut,
  RefreshCw,
  Terminal,
  User,
  Wifi,
  WifiOff,
} from "lucide-react";
import { useQuiz } from "@/context/QuizContext";

interface NavbarProps {
  logOpen: boolean;
  onToggleLog: () => void;
}

export function Navbar({ logOpen, onToggleLog }: NavbarProps) {
  const {
    connectionState,
    reconnect,
    username,
    view,
    logout,
    goHome,
    tcpLogs,
    busy,
  } = useQuiz();

  const canGoHome =
    username && view !== "QUIZ_RUNNER" && view !== "WAITING_ROOM";

  return (
    <header className="sticky top-0 z-30 border-b border-slate-200 bg-white/95 backdrop-blur">
      <div className="mx-auto flex h-14 max-w-6xl items-center justify-between px-4">
        {/* Brand */}
        <button
          type="button"
          onClick={() => canGoHome && goHome()}
          className={`flex items-center gap-2.5 text-left ${
            canGoHome ? "cursor-pointer" : "cursor-default"
          }`}
        >
          <div className="flex h-9 w-9 items-center justify-center rounded-lg bg-blue-600 text-white shadow-sm">
            <GraduationCap className="h-5 w-5" />
          </div>
          <div>
            <div className="text-sm font-bold tracking-tight text-slate-900">
              QuizTCP
            </div>
            <div className="text-[11px] font-medium text-slate-500">
              Thi trắc nghiệm trực tuyến (TCP)
            </div>
          </div>
        </button>

        {/* Right controls */}
        <div className="flex items-center gap-2 sm:gap-3">
          {/* Connection pill */}
          {connectionState === "connected" ? (
            <span className="inline-flex items-center gap-1.5 rounded-full border border-emerald-200 bg-emerald-50 px-2.5 py-1 text-xs font-medium text-emerald-700">
              <Wifi className="h-3.5 w-3.5" />
              <span className="hidden sm:inline">TCP Connected</span>
            </span>
          ) : connectionState === "connecting" ? (
            <span className="inline-flex items-center gap-1.5 rounded-full border border-amber-200 bg-amber-50 px-2.5 py-1 text-xs font-medium text-amber-700">
              <RefreshCw className="h-3.5 w-3.5 animate-spin" />
              <span className="hidden sm:inline">Đang kết nối...</span>
            </span>
          ) : (
            <button
              type="button"
              onClick={reconnect}
              className="inline-flex items-center gap-1.5 rounded-full border border-rose-200 bg-rose-50 px-2.5 py-1 text-xs font-medium text-rose-700 hover:bg-rose-100"
            >
              <WifiOff className="h-3.5 w-3.5" />
              <span>Kết nối lại</span>
            </button>
          )}

          {/* TCP Protocol Log toggle (for lecturer defense) */}
          <button
            type="button"
            onClick={onToggleLog}
            className={`inline-flex items-center gap-1.5 rounded-lg border px-2.5 py-1.5 text-xs font-medium transition ${
              logOpen
                ? "border-blue-600 bg-blue-50 text-blue-700"
                : "border-slate-200 bg-white text-slate-600 hover:bg-slate-50"
            }`}
            title="Xem luồng bản tin TCP thời gian thực"
          >
            <Terminal className="h-3.5 w-3.5" />
            <span className="hidden sm:inline">TCP Log</span>
            <span className="rounded bg-slate-100 px-1.5 py-0.5 text-[10px] font-semibold text-slate-600">
              {tcpLogs.length}
            </span>
          </button>

          {/* User info & Logout */}
          {username && (
            <div className="flex items-center gap-2 border-l border-slate-200 pl-2 sm:pl-3">
              <span className="inline-flex items-center gap-1.5 rounded-lg bg-slate-100 px-2.5 py-1.5 text-xs font-semibold text-slate-800">
                <User className="h-3.5 w-3.5 text-blue-600" />
                {username}
              </span>
              {view !== "QUIZ_RUNNER" && view !== "WAITING_ROOM" && (
                <button
                  type="button"
                  disabled={busy}
                  onClick={logout}
                  className="inline-flex items-center gap-1 rounded-lg border border-slate-200 bg-white px-2.5 py-1.5 text-xs font-medium text-slate-600 hover:border-rose-200 hover:bg-rose-50 hover:text-rose-700 disabled:opacity-50"
                  title="Đăng xuất"
                >
                  <LogOut className="h-3.5 w-3.5" />
                  <span className="hidden md:inline">Đăng xuất</span>
                </button>
              )}
            </div>
          )}
        </div>
      </div>
    </header>
  );
}
