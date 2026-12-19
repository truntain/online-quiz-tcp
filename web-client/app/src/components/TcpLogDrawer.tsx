"use client";

import React, { useEffect, useRef } from "react";
import { Terminal, Trash2, X } from "lucide-react";
import { useQuiz } from "@/context/QuizContext";

interface TcpLogDrawerProps {
  open: boolean;
  onClose: () => void;
}

export function TcpLogDrawer({ open, onClose }: TcpLogDrawerProps) {
  const { tcpLogs, clearTcpLogs } = useQuiz();
  const bottomRef = useRef<HTMLDivElement | null>(null);

  useEffect(() => {
    if (open) {
      bottomRef.current?.scrollIntoView({ behavior: "smooth" });
    }
  }, [open, tcpLogs]);

  if (!open) return null;

  return (
    <div className="fixed inset-x-0 bottom-0 z-40 border-t border-slate-300 bg-slate-950 text-slate-100 shadow-2xl">
      <div className="mx-auto flex max-w-6xl items-center justify-between border-b border-slate-800 px-4 py-2">
        <div className="flex items-center gap-2 text-xs font-semibold text-slate-200">
          <Terminal className="h-4 w-4 text-blue-400" />
          <span>TCP Application Protocol Stream (WS ↔ Bridge ↔ C Server)</span>
          <span className="rounded bg-slate-800 px-1.5 py-0.5 text-[10px] text-slate-400">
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

      <div className="mx-auto max-h-48 max-w-6xl overflow-y-auto px-4 py-2 font-mono text-xs">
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
