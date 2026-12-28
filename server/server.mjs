// The page and its server for two who play each other. Needs Node 20 or later and nothing else:
//   WORD=something node server/server.mjs [PORT]      8080 if none is given; without WORD everybody may come in
// HOST=127.0.0.1 keeps it to this computer.
// It hands out the folder above this one, and joins two who chose Play Online (room.mjs).
import { createHash } from "node:crypto";
import { createReadStream } from "node:fs";
import { readFile, stat } from "node:fs/promises";
import { createServer } from "node:http";
import { extname, join, normalize, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { brotliCompressSync, constants } from "node:zlib";
import { door } from "./door.mjs";
import { Room } from "./room.mjs";

const SITE = fileURLToPath(new URL("..", import.meta.url));
const PORT = +(process.argv[2] ?? process.env.PORT ?? 8080), WORD = process.env.WORD;
const KINDS = { ".html": "text/html; charset=utf-8", ".js": "text/javascript", ".wasm": "application/wasm", ".json": "application/json",
  ".txt": "text/plain; charset=utf-8", ".jpg": "image/jpeg", ".bin": "application/octet-stream" };
const IS_OURS = /^(index\.html|[\w-]+\.js|match\.wasm|data\/[\w\/.-]+)$/; // the rest of the folder is nobody's business
const GETS_SMALLER = /\.(html|js|wasm|json|txt)$/;                        // the others are packed already

const packed = new Map(); // by path: { changed, bytes }

async function smaller(path, changed) {
  if (packed.get(path)?.changed !== changed) {
    const bytes = await readFile(join(SITE, path));
    packed.set(path, { changed, bytes: brotliCompressSync(bytes, { params: { [constants.BROTLI_PARAM_QUALITY]: 9 } }) });
  }
  return packed.get(path).bytes;
}

const read_all = async request => { let all = ""; for await (const part of request) if ((all += part).length > 1000) break; return all; };

const asks_at_door = (request, url) => door({ path: url.pathname, method: request.method, cookie: request.headers.cookie,
  is_secure: request.headers["x-forwarded-proto"] === "https", read: () => read_all(request) }, WORD);

async function answer(request, reply) {
  const url = new URL(request.url, "http://here"), stop = await asks_at_door(request, url);
  if (stop) return reply.writeHead(stop.status, stop.headers).end(stop.body);
  const path = normalize(decodeURIComponent(url.pathname)).split(sep).join("/").replace(/^\/+/, "") || "index.html";
  const about = IS_OURS.test(path) ? await stat(join(SITE, path)).catch(() => null) : null;
  if (!about?.isFile()) return reply.writeHead(404).end("Not here");
  const mark = `"${about.size.toString(36)}-${Math.round(about.mtimeMs).toString(36)}"`;
  const headers = { "Content-Type": KINDS[extname(path)] ?? KINDS[".bin"], ETag: mark, Vary: "Accept-Encoding",
    // A file is asked for with a sum of what is in it (index.html): it never changes, and stays on the player's computer.
    "Cache-Control": url.searchParams.has("v") ? "private, max-age=31536000, immutable" : "no-cache" };
  if (request.headers["if-none-match"] === mark) return reply.writeHead(304, headers).end();
  if (GETS_SMALLER.test(path) && /\bbr\b/.test(request.headers["accept-encoding"] ?? "")) {
    const bytes = await smaller(path, about.mtimeMs);
    return reply.writeHead(200, { ...headers, "Content-Encoding": "br", "Content-Length": bytes.length }).end(bytes);
  }
  reply.writeHead(200, { ...headers, "Content-Length": about.size });
  if (request.method === "HEAD") return reply.end();
  createReadStream(join(SITE, path)).on("error", () => reply.destroy()).pipe(reply);
}

// ---- web sockets (RFC 6455), as much of them as is needed ----

const TEXT = 1, BINARY = 2, CLOSE = 8, PING = 9, PONG = 10, LONGEST = 1 << 20;

function frame(kind, bytes) {
  const n = bytes.length, head = Buffer.alloc(n < 126 ? 2 : n < 65536 ? 4 : 10);
  head[0] = 0x80 | kind;
  head[1] = n < 126 ? n : n < 65536 ? 126 : 127;
  if (head.length === 4) head.writeUInt16BE(n, 2);
  if (head.length === 10) head.writeBigUInt64BE(BigInt(n), 2);
  return Buffer.concat([head, bytes]);
}

// The first frame in the bytes, { kind, bytes, size, is_last }; null: not all of it is there yet.
function first_frame(b) {
  if (b.length < 2) return null;
  let n = b[1] & 127, at = 2;
  if (n === 126) { if (b.length < 4) return null; n = b.readUInt16BE(2); at = 4; }
  else if (n === 127) { if (b.length < 10) return null; n = Number(b.readBigUInt64BE(2)); at = 10; }
  if (n > LONGEST || !(b[1] & 128)) throw new Error("not a frame of a browser");
  if (b.length < at + 4 + n) return null;
  const bytes = Buffer.from(b.subarray(at + 4, at + 4 + n));
  for (let i = 0; i < n; ++i) bytes[i] ^= b[at + (i & 3)];
  return { kind: b[0] & 15, is_last: !!(b[0] & 128), bytes, size: at + 4 + n };
}

function talk(line, hears, goes) {
  let rest = Buffer.alloc(0), parts = [], kind = 0, is_over = false;
  const socket = {
    send: message => { if (!line.destroyed) line.write(typeof message === "string" ? frame(TEXT, Buffer.from(message)) : frame(BINARY, message)); },
    close: () => { if (!line.destroyed) line.end(frame(CLOSE, Buffer.alloc(0))); },
  };
  const over = () => { if (!is_over) { is_over = true; clearInterval(pings); goes(socket); line.destroy(); } };
  let answers = true;
  const pings = setInterval(() => { if (!answers) return over(); answers = false; line.write(frame(PING, Buffer.alloc(0))); }, 10000);
  line.setNoDelay(true);
  line.on("close", over).on("error", over).on("end", over).on("data", data => {
    try {
      rest = Buffer.concat([rest, data]);
      for (let f; (f = first_frame(rest)); ) {
        rest = rest.subarray(f.size);
        answers = true;
        if (f.kind === CLOSE) return over();
        if (f.kind === PING) line.write(frame(PONG, f.bytes));
        if (f.kind >= CLOSE) continue;
        if (f.kind) kind = f.kind;
        parts.push(f.bytes);
        if (!f.is_last) continue;
        const whole = Buffer.concat(parts);
        parts = [];
        hears(socket, kind === TEXT ? whole.toString() : whole);
      }
    } catch { over(); }
  });
  return socket;
}

const rooms = new Map();

async function meets(request, line, early) {
  const url = new URL(request.url, "http://here"), name = /\/room\/([\w-]{1,40})$/.exec(url.pathname)?.[1], key = request.headers["sec-websocket-key"];
  const comes_from = request.headers.origin && new URL(request.headers.origin).host;
  if (!name || !key || (comes_from && comes_from !== request.headers.host) || await asks_at_door(request, url)) return line.end("HTTP/1.1 403 Forbidden\r\n\r\n");
  const accept = createHash("sha1").update(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").digest("base64");
  line.write(`HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ${accept}\r\n\r\n`);
  if (!rooms.has(name)) rooms.set(name, new Room());
  const room = rooms.get(name);
  if (early.length) line.unshift(early);
  const socket = talk(line, (s, message) => room.hears(s, message), s => { room.goes(s); if (room.is_empty()) rooms.delete(name); });
  room.comes(url.searchParams.get("id") ?? "", socket);
}

createServer((request, reply) => answer(request, reply).catch(() => reply.headersSent ? reply.destroy() : reply.writeHead(500).end()))
  .on("upgrade", (request, line, early) => { line.on("error", () => {}); meets(request, line, early).catch(() => line.destroy()); })
  .listen(PORT, process.env.HOST, () => console.log(`http://${process.env.HOST || "localhost"}:${PORT}/${WORD ? "" : "   (no WORD: everybody who finds it may come in)"}`));
