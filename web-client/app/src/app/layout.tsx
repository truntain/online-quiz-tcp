import type { Metadata } from "next";
import "./globals.css";

export const metadata: Metadata = {
  title: "QuizTCP — Thi Trắc Nghiệm Trực Tuyến",
  description: "Hệ thống thi trắc nghiệm trực tuyến trên nền giao thức TCP tự định nghĩa",
};

export default function RootLayout({
  children,
}: Readonly<{
  children: React.ReactNode;
}>) {
  return (
    <html lang="vi">
      <body className="min-h-screen antialiased selection:bg-blue-100 selection:text-blue-900">
        {children}
      </body>
    </html>
  );
}
