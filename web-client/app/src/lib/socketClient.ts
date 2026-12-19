/**
 * WebSocket Client ket noi toi Node.js WS-TCP Bridge (mac dinh ws://localhost:8080)
 * Moi tab trinh duyet duy tri 1 ket noi WebSocket <-> 1 TCP Socket duy nhat.
 */

export type ConnectionState = "connecting" | "connected" | "disconnected";

type LineHandler = (line: string) => void;
type StateHandler = (state: ConnectionState) => void;

const DEFAULT_WS_URL =
  process.env.NEXT_PUBLIC_WS_URL || "ws://localhost:8080";

export class QuizSocketClient {
  private ws: WebSocket | null = null;
  private lineHandlers = new Set<LineHandler>();
  private stateHandlers = new Set<StateHandler>();
  private state: ConnectionState = "disconnected";

  public getState(): ConnectionState {
    return this.state;
  }

  private setState(next: ConnectionState) {
    this.state = next;
    this.stateHandlers.forEach((cb) => cb(next));
  }

  public connect(url: string = DEFAULT_WS_URL) {
    if (
      this.ws &&
      (this.ws.readyState === WebSocket.OPEN ||
        this.ws.readyState === WebSocket.CONNECTING)
    ) {
      return;
    }

    this.setState("connecting");
    const ws = new WebSocket(url);
    this.ws = ws;

    ws.onopen = () => {
      this.setState("connected");
    };

    ws.onmessage = (event) => {
      const text = typeof event.data === "string" ? event.data : "";
      if (!text) return;
      const lines = text.split(/\r?\n/).filter(Boolean);
      for (const line of lines) {
        this.lineHandlers.forEach((cb) => cb(line));
      }
    };

    ws.onclose = () => {
      if (this.ws === ws) {
        this.ws = null;
        this.setState("disconnected");
      }
    };

    ws.onerror = () => {
      // onclose se duoc goi ngay sau onerror
    };
  }

  public disconnect() {
    if (this.ws) {
      const ws = this.ws;
      this.ws = null;
      ws.close();
    }
    this.setState("disconnected");
  }

  public sendCommand(cmd: string): boolean {
    if (!this.ws || this.ws.readyState !== WebSocket.OPEN) {
      return false;
    }
    this.ws.send(cmd);
    return true;
  }

  public onLine(handler: LineHandler): () => void {
    this.lineHandlers.add(handler);
    return () => this.lineHandlers.delete(handler);
  }

  public onStateChange(handler: StateHandler): () => void {
    this.stateHandlers.add(handler);
    handler(this.state);
    return () => this.stateHandlers.delete(handler);
  }
}
