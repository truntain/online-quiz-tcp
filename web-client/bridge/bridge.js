/**
 * WebSocket <-> Raw TCP Socket Bridge (1-to-1 Mapping)
 * ----------------------------------------------------
 * - Moi ket noi WebSocket tu 1 tab trinh duyet se mo dung 1 ket noi TCP (net.Socket)
 *   toi C Server (./server_app) o cong TCP_PORT (mac dinh 8888).
 * - Khong sua doi noi dung giao thuc: chuyen nguyen ven ban tin dang COMMAND|...\n.
 * - Thuc hien Stream Framing (cat dong theo '\n', bo '\r') o chieu C Server -> Browser
 *   de chong dinh goi (sticky packets) va phan manh goi (fragmentation) tuong duong
 *   voi common/framing.c.
 * - Khi tab trinh duyet dong (ws close) -> huy ngay tcpSocket de C Server nhan EOF
 *   va don dep ClientSession + trang thai phong y het nhu khi bam Ctrl+C o CLI.
 */

const net = require('net');
const { WebSocketServer } = require('ws');

const WS_PORT = parseInt(process.env.WS_PORT || '8080', 10);
const TCP_HOST = process.env.TCP_HOST || '127.0.0.1';
const TCP_PORT = parseInt(process.env.TCP_PORT || '8888', 10);
const MAX_LINE_LEN = 16384; /* Khop MAX_LINE_LEN trong common/protocol.h */

let nextClientId = 1;

function maskSensitive(line) {
  if (line.startsWith('LOGIN|') || line.startsWith('REGISTER|')) {
    const parts = line.split('|');
    if (parts.length >= 3) {
      return `${parts[0]}|${parts[1]}|***`;
    }
  }
  return line;
}

const wss = new WebSocketServer({ port: WS_PORT });

console.log(`[BRIDGE] WebSocket server listening on ws://localhost:${WS_PORT}`);
console.log(`[BRIDGE] Forwarding 1-to-1 to C TCP Server at ${TCP_HOST}:${TCP_PORT}`);

wss.on('connection', (ws, req) => {
  const cid = nextClientId++;
  const remoteAddr = req.socket.remoteAddress || 'unknown';
  console.log(`[BRIDGE #${cid}] Browser connected (${remoteAddr}) -> opening TCP socket...`);

  const tcpSocket = net.createConnection({ host: TCP_HOST, port: TCP_PORT });
  tcpSocket.setNoDelay(true);

  let tcpBuffer = '';
  let closed = false;

  const cleanup = (reason) => {
    if (closed) return;
    closed = true;
    console.log(`[BRIDGE #${cid}] Closed (${reason})`);
    if (!tcpSocket.destroyed) {
      tcpSocket.destroy();
    }
    if (ws.readyState === ws.OPEN || ws.readyState === ws.CONNECTING) {
      ws.close();
    }
  };

  tcpSocket.on('connect', () => {
    console.log(`[BRIDGE #${cid}] Connected to C Server ${TCP_HOST}:${TCP_PORT}`);
  });

  /* Chieu C Server -> Browser: gom TCP byte-stream va cat dong theo '\n' */
  tcpSocket.on('data', (chunk) => {
    tcpBuffer += chunk.toString('utf8');

    if (tcpBuffer.length > MAX_LINE_LEN * 4) {
      console.error(`[BRIDGE #${cid}] Buffer overflow protection triggered`);
      cleanup('TCP buffer overflow');
      return;
    }

    let nlIndex;
    while ((nlIndex = tcpBuffer.indexOf('\n')) !== -1) {
      let line = tcpBuffer.slice(0, nlIndex);
      tcpBuffer = tcpBuffer.slice(nlIndex + 1);

      if (line.endsWith('\r')) {
        line = line.slice(0, -1);
      }

      if (line.length > 0 && ws.readyState === ws.OPEN) {
        const preview = line.length > 90 ? `${line.slice(0, 90)}...` : line;
        console.log(`[BRIDGE #${cid}] RX <- C: ${preview}`);
        ws.send(line);
      }
    }
  });

  /* Chieu Browser -> C Server: dam bao ket thuc bang '\n' */
  ws.on('message', (data) => {
    const raw = data.toString('utf8').replace(/\r?\n$/, '');
    if (!raw) return;

    console.log(`[BRIDGE #${cid}] TX -> C: ${maskSensitive(raw)}`);
    if (!tcpSocket.destroyed) {
      tcpSocket.write(`${raw}\n`, 'utf8');
    }
  });

  ws.on('close', () => cleanup('Browser disconnected'));
  ws.on('error', (err) => {
    console.error(`[BRIDGE #${cid}] WS error: ${err.message}`);
    cleanup('WS error');
  });

  tcpSocket.on('close', () => cleanup('C Server closed TCP connection'));
  tcpSocket.on('error', (err) => {
    console.error(`[BRIDGE #${cid}] TCP error: ${err.message}`);
    if (ws.readyState === ws.OPEN) {
      ws.send(`503|BRIDGE_TCP_ERROR|Khong the ket noi toi C Server (${TCP_HOST}:${TCP_PORT})`);
    }
    cleanup('TCP error');
  });
});

wss.on('error', (err) => {
  console.error(`[BRIDGE] Fatal WebSocketServer error: ${err.message}`);
});
