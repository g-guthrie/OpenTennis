// The page is for those who know the word. It is asked for once, and a cookie remembers a sum of it. Without a word everybody may come in.
const sum_of = async word => [...new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode("tennis " + word)))]
  .map(b => b.toString(16).padStart(2, "0")).join("");

const page = says => `<!DOCTYPE html><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Tennis</title>
<style>body{margin:0;height:100vh;display:grid;place-items:center;background:#0c1116;color:#fff;font:600 18px system-ui,sans-serif}
input,button{font:inherit;padding:9px 13px;border:0;border-radius:7px}button{background:#f4ee2e;margin-left:8px}</style>
<form method="post" action="enter"><p>${says}</p><input name="word" type="password" autofocus aria-label="Access code"><button>Play</button></form>`;

// { status, headers, body } to answer with; null: he may come in.
export async function door({ path, method, cookie, is_secure, read }, word) {
  if (!word) return null;
  const right = await sum_of(word), headers = { "Content-Type": "text/html; charset=utf-8", "Cache-Control": "no-store" };
  if (path.endsWith("/enter") && method === "POST") {
    if (await sum_of(new URLSearchParams(await read()).get("word") ?? "") !== right) return { status: 403, headers, body: page("Incorrect access code") };
    const keeps = `door=${right}; Path=/; Max-Age=31536000; HttpOnly; SameSite=Lax${is_secure ? "; Secure" : ""}`;
    return { status: 303, headers: { Location: "./", "Set-Cookie": keeps }, body: "" };
  }
  return (cookie ?? "").split(/;\s*/).includes("door=" + right) ? null : { status: 401, headers, body: page("Enter the game access code") };
}
