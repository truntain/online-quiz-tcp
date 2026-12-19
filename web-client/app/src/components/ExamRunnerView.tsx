"use client";

import React, { useEffect, useMemo, useRef, useState } from "react";
import {
  CheckCircle2,
  ChevronLeft,
  ChevronRight,
  Clock,
  Send,
} from "lucide-react";
import { useQuiz } from "@/context/QuizContext";
import { AnswerChoice } from "@/lib/protocol";

const OPTION_KEYS = ["A", "B", "C", "D"] as const;

export function ExamRunnerView() {
  const { activeQuiz, busy, saveExamAnswer, submitActiveQuiz } = useQuiz();

  const [curIdx, setCurIdx] = useState(0);
  const [answers, setAnswers] = useState<Record<number, AnswerChoice>>({});
  const [remainingSec, setRemainingSec] = useState(0);
  const [timeoutTriggered, setTimeoutTriggered] = useState(false);

  const answersRef = useRef(answers);
  answersRef.current = answers;

  // Reset state whenever a new quiz session begins
  useEffect(() => {
    if (!activeQuiz) return;
    setCurIdx(0);
    setAnswers({});
    setTimeoutTriggered(false);
    setRemainingSec(activeQuiz.durationSec);
  }, [activeQuiz]);

  // 1Hz local countdown timer synced to startedAtMs
  useEffect(() => {
    if (!activeQuiz) return;

    const deadlineMs = activeQuiz.startedAtMs + activeQuiz.durationSec * 1000;
    const tick = () => {
      const rem = Math.max(0, Math.ceil((deadlineMs - Date.now()) / 1000));
      setRemainingSec(rem);

      if (rem <= 0 && !timeoutTriggered) {
        setTimeoutTriggered(true);
        if (activeQuiz.mode === "PRACTICE") {
          // Practice mode: Client tu nop bai khi het gio
          submitActiveQuiz(answersRef.current);
        }
        // Exam mode: Khong gui SUBMIT_EXAM tranh race condition -> cho Server day 200|EXAM_ENDED
      }
    };

    tick();
    const timer = setInterval(tick, 500);
    return () => clearInterval(timer);
  }, [activeQuiz, submitActiveQuiz, timeoutTriggered]);

  const answeredCount = useMemo(() => {
    if (!activeQuiz) return 0;
    return activeQuiz.questions.filter((q) => {
      const a = answers[q.id];
      return a === "A" || a === "B" || a === "C" || a === "D";
    }).length;
  }, [activeQuiz, answers]);

  if (!activeQuiz || activeQuiz.questions.length === 0) return null;

  const total = activeQuiz.questions.length;
  const currentQ = activeQuiz.questions[curIdx] || activeQuiz.questions[0];
  const selectedAns = answers[currentQ.id];
  const isDangerTime = remainingSec <= 10;

  const minutes = String(Math.floor(remainingSec / 60)).padStart(2, "0");
  const seconds = String(remainingSec % 60).padStart(2, "0");

  const handleSelectOption = (opt: "A" | "B" | "C" | "D") => {
    if (timeoutTriggered || busy) return;
    setAnswers((prev) => ({ ...prev, [currentQ.id]: opt }));
    if (activeQuiz.mode === "EXAM") {
      saveExamAnswer(activeQuiz.sessionId, currentQ.id, opt);
    }
  };

  const handleEarlySubmit = () => {
    if (timeoutTriggered || busy) return;
    submitActiveQuiz(answers);
  };

  return (
    <div className="mx-auto max-w-6xl px-4 py-5 sm:py-6">
      {/* Top Info Bar */}
      <div className="mb-5 flex flex-wrap items-center justify-between gap-3 rounded-2xl border border-slate-200 bg-white px-5 py-3.5 shadow-xs">
        <div>
          <span
            className={`inline-block rounded-md px-2 py-0.5 text-[11px] font-bold uppercase ${
              activeQuiz.mode === "EXAM"
                ? "bg-indigo-50 text-indigo-700"
                : "bg-emerald-50 text-emerald-700"
            }`}
          >
            {activeQuiz.mode === "EXAM" ? "Phòng thi" : "Luyện tập"}
          </span>
          <h1 className="mt-0.5 text-base font-bold text-slate-900 sm:text-lg">
            {activeQuiz.roomName}
          </h1>
        </div>

        <div className="flex items-center gap-4">
          <div className="text-right">
            <div className="text-[11px] font-medium text-slate-500">
              Tiến độ
            </div>
            <div className="text-sm font-bold text-slate-900">
              {answeredCount} / {total} câu
            </div>
          </div>

          <div
            className={`flex items-center gap-2 rounded-xl border px-3.5 py-2 font-mono text-lg font-bold tabular-nums transition ${
              isDangerTime
                ? "animate-pulse border-rose-300 bg-rose-50 text-rose-600"
                : "border-blue-200 bg-blue-50 text-blue-700"
            }`}
          >
            <Clock className="h-5 w-5" />
            {minutes}:{seconds}
          </div>
        </div>
      </div>

      {timeoutTriggered && (
        <div className="mb-4 rounded-xl border border-amber-200 bg-amber-50 px-4 py-3 text-center text-sm font-semibold text-amber-800">
          {activeQuiz.mode === "EXAM"
            ? "Đã hết giờ làm bài! Đang chờ Server chốt điểm và trả kết quả (EXAM_ENDED)..."
            : "Đã hết giờ! Đang tự động nộp bài luyện tập lên Server..."}
        </div>
      )}

      {/* Azota 2-Column Layout */}
      <div className="grid gap-5 lg:grid-cols-12">
        {/* Left: Question & 4 Options (8 cols) */}
        <div className="lg:col-span-8">
          <div className="rounded-2xl border border-slate-200 bg-white p-5 shadow-xs sm:p-6">
            <div className="mb-3 flex items-center justify-between">
              <span className="rounded-lg bg-slate-100 px-2.5 py-1 text-xs font-bold text-slate-700">
                Câu {curIdx + 1} / {total}
              </span>
              <span className="font-mono text-xs text-slate-400">
                ID #{currentQ.id}
              </span>
            </div>

            <h2 className="mb-6 text-base font-semibold leading-relaxed text-slate-900 sm:text-lg">
              {currentQ.text}
            </h2>

            <div className="space-y-3">
              {OPTION_KEYS.map((key) => {
                const isSelected = selectedAns === key;
                return (
                  <button
                    key={key}
                    type="button"
                    disabled={timeoutTriggered || busy}
                    onClick={() => handleSelectOption(key)}
                    className={`flex w-full items-center gap-3.5 rounded-xl border p-3.5 text-left transition ${
                      isSelected
                        ? "border-blue-600 bg-blue-50/80 ring-1 ring-blue-600"
                        : "border-slate-200 bg-white hover:border-blue-300 hover:bg-slate-50"
                    } disabled:cursor-not-allowed disabled:opacity-60`}
                  >
                    <span
                      className={`flex h-8 w-8 shrink-0 items-center justify-center rounded-lg text-sm font-bold ${
                        isSelected
                          ? "bg-blue-600 text-white"
                          : "bg-slate-100 text-slate-700"
                      }`}
                    >
                      {key}
                    </span>
                    <span className="flex-1 text-sm font-medium text-slate-800">
                      {currentQ.options[key]}
                    </span>
                    {isSelected && (
                      <CheckCircle2 className="h-5 w-5 shrink-0 text-blue-600" />
                    )}
                  </button>
                );
              })}
            </div>

            {/* Prev / Next Navigation */}
            <div className="mt-6 flex items-center justify-between border-t border-slate-100 pt-4">
              <button
                type="button"
                disabled={curIdx === 0}
                onClick={() => setCurIdx((i) => Math.max(0, i - 1))}
                className="inline-flex items-center gap-1.5 rounded-xl border border-slate-200 bg-white px-4 py-2 text-xs font-semibold text-slate-700 hover:bg-slate-50 disabled:opacity-40"
              >
                <ChevronLeft className="h-4 w-4" />
                Câu trước
              </button>
              <button
                type="button"
                disabled={curIdx >= total - 1}
                onClick={() => setCurIdx((i) => Math.min(total - 1, i + 1))}
                className="inline-flex items-center gap-1.5 rounded-xl border border-slate-200 bg-white px-4 py-2 text-xs font-semibold text-slate-700 hover:bg-slate-50 disabled:opacity-40"
              >
                Câu sau
                <ChevronRight className="h-4 w-4" />
              </button>
            </div>
          </div>
        </div>

        {/* Right: Question Navigator & Submit (4 cols) */}
        <div className="lg:col-span-4">
          <div className="sticky top-20 rounded-2xl border border-slate-200 bg-white p-5 shadow-xs">
            <h3 className="mb-3 text-xs font-bold uppercase tracking-wide text-slate-500">
              Danh sách câu hỏi
            </h3>

            <div className="grid grid-cols-5 gap-2">
              {activeQuiz.questions.map((q, idx) => {
                const isDone =
                  answers[q.id] === "A" ||
                  answers[q.id] === "B" ||
                  answers[q.id] === "C" ||
                  answers[q.id] === "D";
                const isCurrent = idx === curIdx;

                return (
                  <button
                    key={q.id}
                    type="button"
                    onClick={() => setCurIdx(idx)}
                    className={`flex h-10 flex-col items-center justify-center rounded-lg border text-xs font-bold transition ${
                      isCurrent
                        ? "border-blue-600 bg-blue-600 text-white shadow-xs"
                        : isDone
                        ? "border-emerald-300 bg-emerald-50 text-emerald-800 hover:bg-emerald-100"
                        : "border-slate-200 bg-white text-slate-600 hover:bg-slate-50"
                    }`}
                  >
                    <span>{idx + 1}</span>
                    {isDone && !isCurrent && (
                      <span className="text-[9px] font-semibold leading-none">
                        {answers[q.id]}
                      </span>
                    )}
                  </button>
                );
              })}
            </div>

            <div className="mt-4 flex items-center gap-4 text-[11px] text-slate-500">
              <span className="inline-flex items-center gap-1">
                <span className="h-2.5 w-2.5 rounded bg-emerald-200" />
                Đã chọn
              </span>
              <span className="inline-flex items-center gap-1">
                <span className="h-2.5 w-2.5 rounded bg-blue-600" />
                Đang xem
              </span>
            </div>

            <div className="mt-5 border-t border-slate-100 pt-4">
              <button
                type="button"
                disabled={timeoutTriggered || busy}
                onClick={handleEarlySubmit}
                className="flex w-full items-center justify-center gap-2 rounded-xl bg-blue-600 px-4 py-3 text-sm font-semibold text-white shadow-sm transition hover:bg-blue-700 disabled:opacity-50"
              >
                <Send className="h-4 w-4" />
                Nộp bài sớm
              </button>
              {activeQuiz.mode === "EXAM" && (
                <p className="mt-2 text-center text-[11px] text-slate-400">
                  Mỗi đáp án chọn đều được tự động lưu (<code>SAVE_ANS</code>)
                  lên Server.
                </p>
              )}
            </div>
          </div>
        </div>
      </div>
    </div>
  );
}
