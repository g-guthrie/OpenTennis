// The same as server.mjs, for Cloudflare: the page is handed out near each player, and a room is a Durable Object.
//   from the folder above:  npx wrangler deploy       and once:  npx wrangler secret put WORD
import { DurableObject } from "cloudflare:workers";
import { door } from "./door.mjs";
import { Room } from "./room.mjs";

export class Court extends DurableObject {
  room = new Room();

  fetch(request) {
    const [theirs, ours] = Object.values(new WebSocketPair());
    ours.accept();
    ours.binaryType = "arraybuffer";
    const socket = { send: message => { try { ours.send(message); } catch { /* gone */ } }, close: () => { try { ours.close(); } catch { /* gone */ } } };
    ours.addEventListener("message", e => this.room.hears(socket, e.data));
    for (const over of ["close", "error"]) ours.addEventListener(over, () => this.room.goes(socket));
    this.room.comes(new URL(request.url).searchParams.get("id") ?? "", socket);
    return new Response(null, { status: 101, webSocket: theirs });
  }
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    const stop = await door({ path: url.pathname, method: request.method, cookie: request.headers.get("Cookie"), is_secure: url.protocol === "https:",
      read: () => request.text() }, env.WORD);
    if (stop) return new Response(stop.body, stop);
    const name = /^\/room\/([\w-]{1,40})$/.exec(url.pathname)?.[1];
    if (!name) {
      const file = await env.ASSETS.fetch(request), reply = new Response(file.body, file);
      if (file.ok && url.searchParams.has("v")) reply.headers.set("Cache-Control", "private, max-age=31536000, immutable"); // as in server.mjs
      return reply;
    }
    const origin = request.headers.get("Origin");
    if (request.headers.get("Upgrade") !== "websocket" || (origin && new URL(origin).host !== url.host)) return new Response("Not here", { status: 403 });
    return env.COURT.get(env.COURT.idFromName(name)).fetch(request);
  },
};
