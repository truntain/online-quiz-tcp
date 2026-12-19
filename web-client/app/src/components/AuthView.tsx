"use client";

import React, { useState } from "react";
import { KeyRound, LogIn, ShieldCheck, UserPlus } from "lucide-react";
import { useQuiz } from "@/context/QuizContext";
import { validatePassword, validateUsername } from "@/lib/protocol";

export function AuthView() {
  const { connectionState, reconnect, login, register, busy } = useQuiz();
  const [mode, setMode] = useState<"login" | "register">("login");
  const [user, setUser] = useState("");
  const [pass, setPass] = useState("");
  const [localError, setLocalError] = useState<string | null>(null);

  const handleSubmit = (e: React.FormEvent) => {
    e.preventDefault();
    setLocalError(null);

    const u = user.trim();
    const p = pass.trim();

    const uErr = validateUsername(u);
    if (uErr) {
      setLocalError(uErr);
      return;
    }
    const pErr = validatePassword(p);
    if (pErr) {
      setLocalError(pErr);
      return;
    }

    if (mode === "login") {
      login(u, p);
    } else {
      register(u, p);
    }
  };

  return (
    <div className="mx-auto flex min-h-[calc(100vh-4rem)] max-w-md flex-col justify-center px-4 py-10">
      <div className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm sm:p-8">
        <div className="mb-6 text-center">
          <div className="mx-auto mb-3 flex h-12 w-12 items-center justify-center rounded-xl bg-blue-50 text-blue-600">
            <ShieldCheck className="h-6 w-6" />
          </div>
          <h1 className="text-xl font-bold text-slate-900">
            Hệ thống Thi Trắc Nghiệm TCP
          </h1>
          <p className="mt-1 text-xs text-slate-500">
            Kết nối trực tiếp tới C Server qua giao thức tầng ứng dụng
          </p>
        </div>

        {/* Tabs */}
        <div className="mb-6 grid grid-cols-2 rounded-xl bg-slate-100 p-1">
          <button
            type="button"
            onClick={() => {
              setMode("login");
              setLocalError(null);
            }}
            className={`flex items-center justify-center gap-1.5 rounded-lg py-2 text-sm font-semibold transition ${
              mode === "login"
                ? "bg-white text-blue-600 shadow-xs"
                : "text-slate-600 hover:text-slate-900"
            }`}
          >
            <LogIn className="h-4 w-4" />
            Đăng nhập
          </button>
          <button
            type="button"
            onClick={() => {
              setMode("register");
              setLocalError(null);
            }}
            className={`flex items-center justify-center gap-1.5 rounded-lg py-2 text-sm font-semibold transition ${
              mode === "register"
                ? "bg-white text-blue-600 shadow-xs"
                : "text-slate-600 hover:text-slate-900"
            }`}
          >
            <UserPlus className="h-4 w-4" />
            Đăng ký
          </button>
        </div>

        {connectionState !== "connected" && (
          <div className="mb-4 rounded-xl border border-amber-200 bg-amber-50 p-3 text-xs text-amber-800">
            <p className="font-semibold">Chưa kết nối tới WS–TCP Bridge</p>
            <p className="mt-0.5 text-amber-700">
              Hãy đảm bảo <code>./server_app 8888</code> (WSL) và{" "}
              <code>node bridge.js</code> đang chạy.
            </p>
            <button
              type="button"
              onClick={reconnect}
              className="mt-2 rounded-lg bg-amber-600 px-3 py-1 font-semibold text-white hover:bg-amber-700"
            >
              Thử kết nối lại
            </button>
          </div>
        )}

        <form onSubmit={handleSubmit} className="space-y-4">
          <div>
            <label className="mb-1.5 block text-xs font-semibold text-slate-700">
              Tên đăng nhập (Username)
            </label>
            <input
              type="text"
              value={user}
              onChange={(e) => setUser(e.target.value)}
              placeholder="Ví dụ: thanh_tt"
              autoComplete="username"
              className="w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 outline-none transition focus:border-blue-500 focus:ring-2 focus:ring-blue-100"
            />
            <p className="mt-1 text-[11px] text-slate-400">
              3–29 ký tự gồm chữ, số và dấu gạch dưới (_)
            </p>
          </div>

          <div>
            <label className="mb-1.5 block text-xs font-semibold text-slate-700">
              Mật khẩu (Password)
            </label>
            <input
              type="password"
              value={pass}
              onChange={(e) => setPass(e.target.value)}
              placeholder="Tối thiểu 3 ký tự"
              autoComplete={
                mode === "login" ? "current-password" : "new-password"
              }
              className="w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 outline-none transition focus:border-blue-500 focus:ring-2 focus:ring-blue-100"
            />
          </div>

          {localError && (
            <div className="rounded-xl border border-rose-200 bg-rose-50 px-3 py-2 text-xs font-medium text-rose-700">
              {localError}
            </div>
          )}

          <button
            type="submit"
            disabled={busy || connectionState !== "connected"}
            className="flex w-full items-center justify-center gap-2 rounded-xl bg-blue-600 px-4 py-2.5 text-sm font-semibold text-white shadow-sm transition hover:bg-blue-700 disabled:cursor-not-allowed disabled:opacity-50"
          >
            <KeyRound className="h-4 w-4" />
            {busy
              ? "Đang gửi lệnh..."
              : mode === "login"
              ? "Đăng nhập vào hệ thống"
              : "Tạo tài khoản mới"}
          </button>
        </form>
      </div>

      <p className="mt-4 text-center text-xs text-slate-400">
        Đề tài 10 — Thực hành Lập trình mạng (2026.1) • C POSIX TCP Server
      </p>
    </div>
  );
}
