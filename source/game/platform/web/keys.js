// The keyboard, the window and the pause button.
const touchMode = new URLSearchParams(location.search).has("mobile") || navigator.maxTouchPoints > 0 && matchMedia("(pointer: coarse)").matches;
const canvas = $("canvas");
const down = new Set(); // the keys that are held

const bits_in = (keys, code) => Object.keys(keys).reduce((bits, what) => keys[what].includes(code) ? bits | DOES[what].bits : bits, 0);
const held_in = keys => [...down].reduce((bits, code) => bits | bits_in(keys, code), 0);
const means_something = code => (are_two_here() ? TOGETHER : [kept.keys]).some(keys => bits_in(keys, code));

// Two at one keyboard: the window that has it tells the other one what its player presses.
const are_two_here = () => Link.is_one_keyboard();
function tell_keys() {
  Module.keysDown = held_in(are_two_here() ? TOGETHER[Link.seat()] : kept.keys);
  if (are_two_here()) Link.held(held_in(TOGETHER[1 - Link.seat()]));
}
const forget_keys = () => { down.clear(); Module.touch?.reset(); tell_keys(); };

addEventListener("keydown", e => {
  if (e.metaKey || e.ctrlKey || e.target.matches?.("textarea")) return;
  if (screen) {
    e.preventDefault();
    if (!e.repeat || !listens) menu_key(e.code);
  } else if (e.code === "Escape") {
    e.preventDefault();
    if (!e.repeat) pause();
  } else if (means_something(e.code)) {
    e.preventDefault();
    down.add(e.code);
    tell_keys();
  }
});
addEventListener("keyup", e => { if (down.delete(e.code)) tell_keys(); });
addEventListener("blur", forget_keys);

for (const wakes of ["keydown", "pointerdown"]) addEventListener(wakes, () => { if (!screen) Sound.wakes(); }, true);
addEventListener("visibilitychange", () => Sound.rests(document.hidden || !!screen));
canvas.addEventListener("pointerdown", () => canvas.focus());
$("pause").onclick = pause;

function fit() {
  const scale = touchMode ? Math.min(devicePixelRatio, 2, 1600 / Math.max(1,canvas.clientWidth), 1080 / Math.max(1,canvas.clientHeight)) : devicePixelRatio;
  canvas.width = Math.max(1, Math.round(canvas.clientWidth * scale));
  canvas.height = Math.max(1, Math.round(canvas.clientHeight * scale));
  if (screen) Module._choose_view(kept.camera); // nothing else draws while the match is paused
}
new ResizeObserver(fit).observe(canvas); // the window, or the levers beside it
fit();
