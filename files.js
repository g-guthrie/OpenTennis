// The match's files: what it needs to begin, then the rest while it is played. How they are laid out: tools/match/web_data.py.
const $ = id => document.getElementById(id);
const wait_text = $("wait");

const RATED = ["Serve", "Return", "Forehand", "Backhand", "Volley", "Power", "Speed", "Stamina"];
const pros = [];         // of players.txt: { name, rated: by RATED }
const models = {};       // by the place in pros: { bytes, pictures }, once they are asked for
const courts = {};       // the same by the place in CHOICES.court
const on_court = [0, 1]; // of pros: the near one and the far one

async function unpacked(bytes) {
  if (bytes[0] !== 0x1f || bytes[1] !== 0x8b) return bytes;
  const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream("gzip"));
  return by_rows(new Uint8Array(await new Response(stream).arrayBuffer()));
}

// Tables lie by columns in some files, which packs better: by_columns() in web_data.py.
function by_rows(file) {
  const ROWS = 0x53574f52, head = new DataView(file.buffer, file.byteOffset);
  if (file.length < 8 || head.getUint32(0, true) !== ROWS) return file;
  const tables = head.getUint32(4, true);
  let from = 8 + 12 * tables, at = 0;
  const out = new Uint8Array(file.length - from);
  for (let i = 0; i < tables; ++i) {
    const [row, rows, is_difference] = [0, 4, 8].map(k => head.getUint32(8 + 12 * i + k, true)), end = at + row * rows;
    for (let k = 0; k < row; ++k) for (let to = at + k; to < end; to += row) out[to] = file[from++];
    if (is_difference) for (let n = new Uint32Array(out.buffer, at, rows), k = 1; k < rows; ++k) n[k] += n[k - 1];
    at = end;
  }
  out.set(file.subarray(from), at);
  return out;
}

async function load(file, how = {}) {
  const reply = await fetch(at_site("data/" + file), how);
  if (!reply.ok) throw new Error(file + " is missing");
  return unpacked(new Uint8Array(await reply.arrayBuffer()));
}

const sleep = ms => new Promise(done => setTimeout(done, ms));

async function load_stubbornly(file) { // what comes while the match is on
  for (let tries = 0; ; ++tries) try { return await load(file, { priority: "low" }); } catch (e) { await sleep(Math.min(15000, 1000 << tries)); }
}

// Two files: the thing itself with small pictures, and the full pictures, which are asked for later. Each is loaded once; one that did not
// come is asked for again the next time.
const load_once = (store, at, file) => store[at] ||= {
  bytes: load(file + ".bin").catch(e => { delete store[at]; throw e; }),
  pictures() { return this.full ||= load_stubbornly(file + "-full.bin"); },
};

const model = pro => load_once(models, pro, "players/" + pros[pro].name.toLowerCase());
const court_name = court => CHOICES.court[court].toLowerCase().replace(" ", "-");
const court_files = court => load_once(courts, court, "courts/" + court_name(court));
let shared_sounds = null; // what several courts have
const court_sounds = async () => {
  await (shared_sounds ||= Sound.load("shared", "shared")).catch(() => { shared_sounds = null; });
  await Sound.load(court_name(court), "court").catch(() => {});
};

// Into the game's memory; it is the game's from then on.
function put(bytes, room = bytes.length) {
  const place = Module._malloc(room);
  Module.HEAPU8.set(bytes, place);
  return place;
}

function read_pros(file) {
  for (const line of new TextDecoder().decode(file).split("\n")) {
    const [what, value] = line.replace(/#.*/, "").trim().split(/\s+/);
    const rating = RATED.findIndex(r => r.toLowerCase() === what);
    if (what === "player") pros.push({ name: value, rated: [] });
    else if (rating >= 0) pros.at(-1).rated[rating] = +value;
  }
}

// ---- the court ----

let court = kept.court; // where the match is
let next_court = null;  // the one that is still on its way

const comes_sharp = async (pictures, files) => Pictures.sharpen(pictures, await files.pictures(), true);

async function go_to_court(asked) {
  next_court = asked;
  try {
    const files = court_files(asked), bytes = await files.bytes;
    if (asked !== next_court) return; // another one was asked for meanwhile
    if (asked !== court && !Module._change_court(put(bytes), bytes.length)) throw new Error("not a court");
    if (asked !== court) comes_sharp(Pictures.take(), files);
    court = asked;
    court_sounds();
  } catch (e) {
    if (asked !== next_court) return;
    kept.court = court;
    keep();
  }
  next_court = null;
}

// ---- the start ----

let all_is_there;
const everything_loaded = new Promise(done => { all_is_there = done; });

// What start_match() in main.c is given, in its order. The first two players of players.txt begin.
const NEEDED = ["players/federer", "players/nadal", "moves.bin", "movements0.bin", "screen.bin", "players.txt", "actions.txt",
  "tuning.txt", "shots.txt", "targets.txt", "swings.txt"];
const MOVEMENTS = NEEDED.indexOf("movements0.bin"), PROS = NEEDED.indexOf("players.txt");
const PATIENCE = 700; // ms that a match waits for its full pictures. After that they come while it is played

// All of it is on its way before the game itself has been compiled.
function sets_out() {
  const pair = [0, 1].map(i => load_once(models, i, NEEDED[i])), here = court_files(court);
  const needed = [...pair.map(p => p.bytes), ...NEEDED.slice(2).map(file => load(file)), here.bytes];
  let come = 0;
  for (const file of needed) file.then(() => { wait_text.textContent = "Loading " + Math.round(100 * ++come / needed.length) + "%"; }, () => {});
  const all = Promise.all(needed);
  return { needed: all, pictures: all.then(() => Promise.all([...pair, here].map(p => p.pictures()))) }; // first things first
}
const coming = sets_out();
for (const part of Object.values(coming)) part.catch(() => {}); // start() says so

async function start() {
  const files = await coming.needed;
  const places = files.map((bytes, i) => put(bytes, i === MOVEMENTS ? SITE.movements.size : bytes.length));
  read_pros(files[PROS]);
  const lists = Module._malloc(8 * files.length);
  new Int32Array(Module.HEAPU8.buffer, lists, 2 * files.length).set([...places, ...files.map(bytes => bytes.length)]);

  const asked = new URLSearchParams(location.search);
  const failed = Module._start_match(lists, lists + 4 * files.length, asked.has("watch") ? 0 : 1);
  if (failed) throw new Error(UTF8ToString(Module._what_is_wrong()) || "the match could not start (" + failed + ")");
  Module._pause_match(1);
  if (asked.has("logo")) Module._show_logo(1);
  const have = files[MOVEMENTS].length;
  if (SITE.movements.pieces > 1) Module._movements_arrived(have);
  const pictures = Pictures.take(), sharp = come_sharp(pictures);
  await Pictures.are_there(pictures);
  await Promise.race([sharp, sleep(PATIENCE)]);
  is_seen = true;
  for (const what in APPLY) APPLY[what](kept[what]);
  Module._pause_match(0);
  wait_text.remove();
  $("pause").hidden = false;
  canvas.focus();
  Module.touch?.ready(asked);
  load_the_rest(places[MOVEMENTS], have);
  sharp.then(() => Sound.load("all", "all")).catch(() => {}).then(court_sounds);
  if (asked.has("join")) Link.join(asked.get("join"));
  if (asked.has("online")) Link.meet();
}

let is_seen = false;

async function come_sharp(pictures) { // those of both players and of the court, one after the other
  const files = await coming.pictures;
  let first = 0;
  const parts = files.map(file => pictures.slice(first, first += Pictures.count(file)));
  await Promise.all(files.map((file, i) => Pictures.sharpen(parts[i], file, is_seen)));
}

// The movements that are seldom played come while the match is on, a megabyte at a time so that no picture is late.
async function load_the_rest(place, have) {
  const MEGABYTE = 1 << 20, { pieces } = SITE.movements, bytes_of = [];
  for (let i = 1; i < pieces; ++i) {
    for (const soon of [i, i + 1]) if (soon < pieces) bytes_of[soon] ||= load_stubbornly("movements" + soon + ".bin");
    const bytes = await bytes_of[i];
    delete bytes_of[i];
    for (let k = 0; k < bytes.length; k += MEGABYTE) {
      Module.HEAPU8.set(bytes.subarray(k, k + MEGABYTE), place + have + k);
      await sleep(4);
    }
    have += bytes.length;
    Module._movements_arrived(i + 1 < pieces ? have : 0);
  }
  all_is_there();
}

var Module = {
  canvas: $("canvas"),
  keysDown: 0,
  keysNow: () => Link.keys() | (Module.touch?.sample() || 0),
  locateFile: (path, base) => base + at_site(path),
  showCall(call) { if ($("call").textContent !== call) $("call").textContent = call; },
  onRuntimeInitialized: () => start().catch(e => { wait_text.textContent = "Sorry: " + e.message; }),
};
