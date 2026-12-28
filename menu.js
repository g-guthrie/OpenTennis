// The pause menu. A screen is a list of rows, perhaps with a table above; the players have one of their own.
const menu = $("menu"), page = $("page");
let screen = null;    // "main", "keys", "notes", "players"; null: the match is on
let at = 0;           // the row, or the player, that is lit up
let listens = null;   // of DOES: what the next key is to do
let chosen = [0, 1];  // of pros, on the players' screen
let picks = 0;        // which of the two is being chosen
let is_busy = false;

const element = (tag, className = "", text = "") => Object.assign(document.createElement(tag), { className, textContent: text });

// ---- the screens ----

// How a choice reaches the game.
const APPLY = {
  camera: view => Module._choose_view(view),
  bars: mode => Module._choose_bars(mode),
  scoreboard: mode => Module._choose_scoreboard(mode),
  assist: yes => Module._assist_movement(yes),
  glow: yes => Module._glow_ball(yes),
  sound: level => Sound.loud(LOUDNESS[level]),
  game: is_new => { Lab.tells(); Module._play_new_game(is_new); Notes.show(); is_new && !Module.touch ? Lab.open() : Lab.close(); },
};

// A row that turns through what there is to choose.
function choice(label, what, apply = APPLY[what], after = "") {
  const turn = by => {
    kept[what] = (kept[what] + by + CHOICES[what].length) % CHOICES[what].length;
    keep();
    apply(kept[what]);
    show();
  };
  return { label, value: CHOICES[what][kept[what]] + after, press: () => turn(1), turn };
}

const turns_court = asked => go_to_court(asked).then(() => { if (screen) show(); });

const name_of = code => code.replace(/^Key|^Digit/, "").replace(/^Arrow(.*)/, "$1 arrow").replace(/([a-z])([A-Z])/g, "$1 $2");

const key_row = ([what, does]) => ({
  label: does.label,
  value: listens === what ? "Press a key" : kept.keys[what].map(name_of).join("  /  ") || "–",
  press() { listens = what; show(); },
});

// Neither works on a page within a page, as on claude.ai: that has no server of ours, and may not open a second window.
const TWO = "Two Players, One Keyboard", ONLINE = "Play Online";

function asks_for_two() {
  if (Link.waits()) Link.leave();
  else if (!Link.invite()) return show_trouble("The browser did not let a second window open");
  show();
}

function asks_for_online() {
  if (Link.waits()) Link.leave();
  else Link.meet();
  show();
}

// While two play, only what changes nothing for the other one.
const together_rows = () => [
  { label: "Resume", press: resume },
  choice("Camera", "camera"),
  ...(Module.touch ? [{ label: "Touch controls", press: Module.touch.configure }] : []),
  { label: Module.touch ? "Keyboard" : "Controls", press: () => go("keys") },
  choice("Stamina Bars", "bars"),
  choice("Scoreboard", "scoreboard"),
  choice("Sound", "sound"),
  { label: "Statistics", press: () => go("notes") },
  ...(Link.line() ? [{ label: "Connection", value: Link.line(), press: show }] : []),
  { label: "Leave the Match", press() { Link.leave(); resume(); } },
];

const together_key_row = what => ({ label: DOES[what].label, value: TOGETHER.map(keys => name_of(keys[what])).join("  /  "), press() {} });

const SCREENS = {
  main: () => ({ title: "Paused", rows: Link.is_on() ? together_rows() : [
    { label: "Resume", press: resume },
    ...(window === window.top ? [
      { label: ONLINE, value: Link.waits() ? "Waiting" : "", press: asks_for_online },
      { label: TWO, press: asks_for_two },
    ] : []),
    { label: "Character Select", press: () => go("players") },
    choice("Game", "game"),
    ...(kept.game ? [{ label: "Levers", value: Lab.is_open() ? "On screen" : "", press() { Lab.open(); resume(); } }] : []),
    { label: "Statistics", press: () => go("notes") },
    choice("Camera", "camera"),
    choice("Court", "court", turns_court, next_court === null ? "" : " …"),
    ...(Module.touch ? [{ label: "Touch controls", press: Module.touch.configure }] : []),
  { label: Module.touch ? "Keyboard" : "Controls", press: () => go("keys") },
    choice("Stamina Bars", "bars"),
    choice("Scoreboard", "scoreboard"),
    choice("Sound", "sound"),
    choice("Assisted Movement", "assist"),
    choice("Ball Glow", "glow"),
    { label: "Restart Match", press() { Module._play_again(1); resume(); } },
  ] }),
  notes: () => ({ title: "Statistics", is_small: true, table: Notes.table(), rows: [
    choice("Shot Readout During Play", "readout", Notes.show),
    { label: "Clear", press() { Notes.clear(); show(); } },
    { label: "Back", press: () => go("main", "Statistics") },
  ] }),
  keys: () => ({ title: Link.is_one_keyboard() ? "Player 1 / Player 2" : "Controls", is_small: true, rows: Link.is_one_keyboard() ? [
    ...Object.keys(TOGETHER[0]).map(together_key_row),
    { label: "Back", press: () => go("main", "Controls") },
  ] : [
    ...Object.entries(DOES).map(key_row),
    { label: "Reset to defaults", press() { kept.keys = usual_keys(); keep(); show(); } },
    { label: "Back", press: () => go("main", "Controls") },
  ] }),
};

function show() {
  menu.className = screen === "players" ? "wide" : "";
  page.dataset.view = screen;
  if (screen === "players") return show_players();
  const { title, rows, is_small, table } = SCREENS[screen]();
  page.replaceChildren(element("h1", "", title), ...(table ? [table] : []), ...rows.map((row, i) => {
    const button = element("button", "row" + (is_small ? " small" : "") + (i === at ? " on" : ""));
    button.append(element("span", "", row.label), element("span", "", row.value));
    button.onpointermove = () => { if (at !== i) light_up(i); };
    button.onclick = () => { at = i; row.press(); };
    return button;
  }));
  page.querySelector(".on")?.scrollIntoView({ block: "nearest" });
}

function show_trouble(why) {
  page.firstChild.textContent = "Sorry: " + why;
}

function light_up(row) {
  at = row;
  page.querySelectorAll(".row").forEach((button, i) => button.classList.toggle("on", i === at));
}

// ---- choosing the players ----

const ACROSS = 5; // faces in a row, on the page and in faces.jpg

function face(pro, i) {
  const button = element("button", "face" + (i === at ? " on" : ""));
  button.setAttribute("aria-label", pro.name);
  button.style.backgroundPosition = 25 * (i % ACROSS) + "% " + 25 * Math.floor(i / ACROSS) + "%";
  if (chosen[0] === i) button.append(element("i", "", "P1"));
  if (chosen[1] === i) button.append(element("i", "cpu", "CPU"));
  button.onpointermove = e => { if (e.pointerType === "mouse" && at !== i) { at = i; show(); } };
  button.onclick = () => { at = i; Module.touch ? show_players() : pick(); };
  return button;
}

function rating(value, i) {
  const bar = element("div", "bar"), track = element("div"), filled = element("b");
  filled.style.width = value + "%";
  track.append(filled);
  bar.append(element("span", "", RATED[i]), track, element("span", "", value));
  return bar;
}

function show_players() {
  const selection = element("div", "pick"), grid = element("div", "grid"), card = element("div", "card");
  grid.append(...pros.map(face));
  card.append(element("h2", "", pros[at].name), ...pros[at].rated.map(rating).filter((_, i) => !kept.game || RATED[i] !== "Power"));
  if (Module.touch && !is_busy) {
    const actions = element("div", "player-actions");
    const back = element("button", "", "Back"), next = element("button", "", picks ? "Play match" : "Select");
    back.onclick = leave_players;
    next.onclick = pick;
    actions.append(back, next);
    card.append(actions);
  }
  selection.append(grid, card);
  page.replaceChildren(element("h1", "", is_busy ? "Loading" : picks ? "Choose the opponent" : "Choose your player"), selection);
  model(at).bytes.catch(() => {}); // so that it is there once it is chosen
}

async function pick() {
  if (is_busy) return;
  chosen[picks] = at;
  if (!picks) {
    picks = 1;
    at = chosen[1];
    return show();
  }
  is_busy = true;
  show();
  try {
    if (await change_players(chosen)) Module._play_again(0);
    is_busy = false;
    resume();
  } catch (e) {
    is_busy = false;
    show();
    show_trouble(e.message);
  }
}

// true: somebody else has come on, and a point has to begin.
async function change_players(wanted) {
  const files = wanted.map(model), bytes = await Promise.all(files.map(f => f.bytes));
  let has_changed = false;
  for (const i of [0, 1]) {
    if (on_court[i] === wanted[i]) continue;
    if (!Module._change_player(i, wanted[i], put(bytes[i]), bytes[i].length)) throw new Error(pros[wanted[i]].name + " could not come on");
    comes_sharp(Pictures.take(), files[i]);
    on_court[i] = wanted[i];
    has_changed = true;
  }
  return has_changed;
}

// ---- there and back ----

function go(to, row = "") { // row: the label of the one to stand on
  screen = to;
  listens = null;
  if (to === "players") {
    picks = 0;
    chosen = [...on_court];
    at = on_court[0];
  } else at = Math.max(0, SCREENS[to]().rows.findIndex(r => r.label === row));
  show();
}

function pause() {
  if (screen || $("pause").hidden) return;
  screen = "main";
  stands_still(true);
  go("main");
}

function resume() {
  screen = null;
  stands_still(false);
  canvas.focus();
}

function stands_still(yes) {
  forget_keys();
  Link.stand_or_play();
  Link.rests();
  Sound.rests(yes);
  menu.hidden = !yes;
  $("pause").hidden = yes;
}

// ---- by key ----

const CAME_BY = { keys: "Controls", notes: "Statistics" };

const ENTERS = ["Enter", "Space", "NumpadEnter"];
const STEPS = { ArrowUp: [0, -1], KeyW: [0, -1], ArrowDown: [0, 1], KeyS: [0, 1], ArrowLeft: [-1, 0], KeyA: [-1, 0], ArrowRight: [1, 0], KeyD: [1, 0] };

function menu_key(code) {
  if (document.body.classList.contains("arrange")) { if (code === "Escape") page.querySelector(".touch-header button:last-child").click(); return; }
  if (listens) return learn_key(code);
  if (is_busy) return;
  const [across, down] = STEPS[code] || [0, 0], enters = ENTERS.includes(code);
  if (screen === "players") {
    if (code === "Escape") leave_players();
    else if (enters) pick();
    else if (across || down) {
      at = (at + ACROSS * down + across + pros.length) % pros.length;
      show();
    }
    return;
  }
  const rows = SCREENS[screen]().rows, row = rows[at];
  if (code === "Escape") screen === "main" ? resume() : go("main", CAME_BY[screen]);
  else if (enters) row.press();
  else if (across) row.turn?.(across);
  else if (down) {
    at = (at + down + rows.length) % rows.length;
    show();
  }
}

function leave_players() {
  if (!picks) return go("main", "Character Select");
  picks = 0;
  at = chosen[0];
  show();
}

function learn_key(code) { // it does nothing else from then on
  if (code !== "Escape") {
    for (const what in kept.keys) kept.keys[what] = kept.keys[what].filter(k => k !== code);
    kept.keys[listens] = [code];
    keep();
  }
  listens = null;
  show();
}
