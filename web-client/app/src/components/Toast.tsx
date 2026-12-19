"use client";

import React from "react";
import { AlertCircle, CheckCircle2, Info, X } from "lucide-react";
import { useQuiz } from "@/context/QuizContext";

export function ToastContainer() {
  const { toasts, dismissToast } = useQuiz();

  if (toasts.length === 0) return null;

  return (
    <div className="fixed right-4 top-16 z-50 flex w-full max-w-sm flex-col gap-2">
      {toasts.map((t) => {
        const styles =
          t.type === "success"
            ? "border-emerald-200 bg-emerald-50 text-emerald-900"
            : t.type === "error"
            ? "border-rose-200 bg-rose-50 text-rose-900"
            : "border-blue-200 bg-blue-50 text-blue-900";

        return (
          <div
            key={t.id}
            className={`flex items-start gap-2.5 rounded-xl border px-3.5 py-2.5 text-sm shadow-md ${styles}`}
          >
            {t.type === "success" ? (
              <CheckCircle2 className="mt-0.5 h-4 w-4 shrink-0 text-emerald-600" />
            ) : t.type === "error" ? (
              <AlertCircle className="mt-0.5 h-4 w-4 shrink-0 text-rose-600" />
            ) : (
              <Info className="mt-0.5 h-4 w-4 shrink-0 text-blue-600" />
            )}
            <p className="flex-1 text-xs font-medium leading-relaxed sm:text-sm">
              {t.text}
            </p>
            <button
              type="button"
              onClick={() => dismissToast(t.id)}
              className="rounded p-0.5 opacity-60 hover:opacity-100"
            >
              <X className="h-3.5 w-3.5" />
            </button>
          </div>
        );
      })}
    </div>
  );
}
