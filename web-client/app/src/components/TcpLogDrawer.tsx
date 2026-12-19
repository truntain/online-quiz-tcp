"use client";

import React, { useEffect, useRef, useState } from "react";
import { Terminal, Trash2, X } from "lucide-react";
import { useQuiz } from "@/context/QuizContext";

interface TcpLogDrawerProps {
  open: boolean;
  height: number;
  onHeightChange: (nextHeight: number) => void;
  onClose: () => void;
}

const MIN_HEIGHT = 120;

export function TcpLogDrawer({
  open,
  height,
  onHeightChange,
  onClose,
}: TcpLogDrawerProps) {
  const { tcpLogs, clearTcpLogs } = useQuiz();
  const bottomRef = useRef<HTMLDivElement | null>(null);
  const [dragging, setDragging] = useState(false);

  useEffect(() => {
    if (open) {
      bottomRef.current?.scrollIntoView({ behavior: "smooth" });
    }
  }, [open, tcpLogs]);

  useEffect(() => {
    if (!dragging) return;

    const clampHeight = (clientY: number) => {
      const maxHeight = Math.max(
        MIN_HEIGHT + 80,
        Math.floor(window.innerHeight * 0.8)
      );
      const next = window.innerHeight - clientY;
      return Math.min(maxHeight, Math.max(MIN_HEIGHT, next));
    };

    const handleMouseMove = (e: MouseEvent) => {
      onHeightChange(clampHeight(e.clientY));
    };

    const handleTouchMove = (e: TouchEvent) => {
      if (e.touches.length > 0) {
        onHeightChange(clampHeight(e.touches[0].clientY));
      }
    };

    const stopDragging = () => setDragging(false);

    document.body.style.userSelect = "none";
    document.body.style.cursor = "ns-resize";

    window.addEventListener("mousemove", handleMouseMove);
    window.addEventListener("mouseup", stopDragging);
    window.addEventListener("touchmove", handleTouchMove);
    window.addEventListener("touchend", stopDragging);

    return () => {
      document.body.style.userSelect = "";
      document.body.style.cursor = "";
      window.removeEventListener("mousemove", handleMouseMove);
      window.removeEventListener("mouseup", stopDragging);
      window.removeEventListener("touchmove", handleTouchMove);
      window.removeEventListener("touchend", stopDragging);
    };
  }, [dragging, onHeightChange]);

  if (!open) return null;

  return (
    <div
      style={{ height: `${height}px` }}
      className="fixed inset-x-0 bottom-0 z-40 flex flex-col border-t border-slate-700 bg-slate-950 text-slate-100 shadow-2xl"
    >
      {/* Top Resize Handle */}
      <div
        onMouseDown={() => setDragging(true)}
        onTouchStart={() => setDragging(true)}
        title="Kéo lên / xuống để thay đổi chiều cao khung TCP Log"
        className={`group flex h-3 w-full shrink-0 cursor-ns-resize items-center justify-center transition ${
          dragging ? "bg-blue-500/30" : "hover:bg-blue-500/20"
        }`}
      >
        <div
          className={`h-1 w-12 rounded-full transition ${
            dragging
              ? "bg-blue-400"
              : "bg-slate-600 group-hover:bg-blue-400"
          }`}
        />
      </div>

      {/* Header */}
      <div className="mx-auto flex w-full max-w-6xl shrink-0 items-center justify-between border-b border-slate-800 px-4 py-1.5">
        <div className="flex items-center gap-2 text-xs font-semibold text-slate-200">
          <Terminal className="h-4 w-4 text-blue-400" />
          <span>TCP Application Protocol Stream (WS ↔ Bridge ↔ C Server)</span>
          <span className="hidden rounded bg-slate-800 px-1.5 py-0.5 text-[10px] text-slate-400 sm:inline">
            Delimiter: | ; ~ \n
          </span>
        </div>
        <div className="flex items-center gap-2">
          <button
            type="button"
            onClick={clearTcpLogs}
            className="inline-flex items-center gap-1 rounded px-2 py-1 text-xs text-slate-400 hover:bg-slate-800 hover:text-slate-200"
          >
            <Trash2 className="h-3.5 w-3.5" />
            Xóa
          </button>
          <button
            type="button"
            onClick={onClose}
            className="rounded p-1 text-slate-400 hover:bg-slate-800 hover:text-slate-200"
          >
            <X className="h-4 w-4" />
          </button>
        </div>
      </div>

      {/* Scrollable Log Body */}
      <div className="mx-auto w-full max-w-6xl flex-1 overflow-y-auto px-4 py-2 font-mono text-xs">
        {tcpLogs.length === 0 ? (
          <div className="py-4 text-center text-slate-500">
            Chưa có bản tin nào được truyền qua TCP...
          </div>
        ) : (
          <div className="space-y-1">
            {tcpLogs.map((log) => (
              <div key={log.id} className="flex items-start gap-2 leading-5">
                <span className="shrink-0 text-slate-500">
                  [{log.timestamp}]
                </span>
                <span
                  className={`shrink-0 rounded px-1.5 text-[10px] font-bold ${
                    log.direction === "TX"
                      ? "bg-blue-900/70 text-blue-300"
                      : log.direction === "RX"
                      ? "bg-emerald-900/70 text-emerald-300"
                      : "bg-slate-800 text-amber-300"
                  }`}
                >
                  {log.direction}
                </span>
                <span className="break-all text-slate-200">{log.message}</span>
              </div>
            ))}
            <div ref={bottomRef} />
          </div>
        )}
      </div>
    </div>
  );
}
