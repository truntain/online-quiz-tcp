"use client";

import React, { useState } from "react";
import { QuizProvider, useQuiz } from "@/context/QuizContext";
import { Navbar } from "@/components/Navbar";
import { ToastContainer } from "@/components/Toast";
import { TcpLogDrawer } from "@/components/TcpLogDrawer";
import { AuthView } from "@/components/AuthView";
import { DashboardView } from "@/components/DashboardView";
import { RoomListView } from "@/components/RoomListView";
import { WaitingRoomView } from "@/components/WaitingRoomView";
import { ExamRunnerView } from "@/components/ExamRunnerView";
import { ResultsView } from "@/components/ResultsView";

function AppShell() {
  const { view } = useQuiz();
  const [logOpen, setLogOpen] = useState(false);
  const [logHeight, setLogHeight] = useState(220);

  return (
    <div
      className="min-h-screen bg-slate-50"
      style={{ paddingBottom: logOpen ? `${logHeight + 24}px` : "32px" }}
    >
      <Navbar logOpen={logOpen} onToggleLog={() => setLogOpen((o) => !o)} />
      <ToastContainer />

      <main>
        {view === "AUTH" && <AuthView />}
        {view === "DASHBOARD" && <DashboardView />}
        {view === "ROOM_LIST" && <RoomListView />}
        {view === "WAITING_ROOM" && <WaitingRoomView />}
        {view === "QUIZ_RUNNER" && <ExamRunnerView />}
        {view === "RESULTS" && <ResultsView />}
      </main>

      <TcpLogDrawer
        open={logOpen}
        height={logHeight}
        onHeightChange={setLogHeight}
        onClose={() => setLogOpen(false)}
      />
    </div>
  );
}

export default function Page() {
  return (
    <QuizProvider>
      <AppShell />
    </QuizProvider>
  );
}
