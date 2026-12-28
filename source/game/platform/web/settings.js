// What can be chosen, and what the player chose last time.

// What a key can mean: the bits read_pad() in main.c knows.
const UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, FLAT = 16, TOPSPIN = 32, SLICE = 64, LOB = 128;
const TO_NET = 256, TO_BASELINE = 512, DROP = 1024;

// What there is to press, and the keys for it to begin with.
const DOES = {
  up: { label: "Move up", bits: UP, keys: ["ArrowUp", "KeyW"] },
  down: { label: "Move down", bits: DOWN, keys: ["ArrowDown", "KeyS"] },
  left: { label: "Move left", bits: LEFT, keys: ["ArrowLeft", "KeyA"] },
  right: { label: "Move right", bits: RIGHT, keys: ["ArrowRight", "KeyD"] },
  topspin: { label: "Topspin", bits: TOPSPIN, keys: ["KeyK"] },
  flat: { label: "Flat", bits: FLAT, keys: ["KeyJ"] },
  slice: { label: "Slice", bits: SLICE, keys: ["KeyL"] },
  lob: { label: "Lob", bits: LOB, keys: ["KeyI"] },
  dropshot: { label: "Drop shot", bits: DROP, keys: ["KeyU"] },
  net: { label: "Go to the net (hold)", bits: TO_NET, keys: ["Space", "KeyE"] },
  back: { label: "Back to the baseline (hold)", bits: TO_BASELINE, keys: ["KeyH"] },
};

// Two people at one keyboard: the left half and the right half. What is not here nobody presses then.
const TOGETHER = [
  { up: "KeyW", down: "KeyS", left: "KeyA", right: "KeyD", topspin: "KeyF", flat: "KeyG", slice: "KeyH", lob: "KeyT", dropshot: "KeyR",
    net: "Space", back: "KeyX" },
  { up: "ArrowUp", down: "ArrowDown", left: "ArrowLeft", right: "ArrowRight", topspin: "KeyK", flat: "KeyJ", slice: "KeyL", lob: "KeyI", dropshot: "KeyU",
    net: "Enter", back: "Slash" },
];

// What the pause menu turns through. The orders are those of CameraView (match/camera.h) and DisplayMode (match/display.h).
const CHOICES = {
  camera: ["Middle Plus", "Middle Plus Far", "Middle Plus Close", "TV Plus", "TV Plus Far", "TV Plus Close",
    "Zoom Plus", "Zoom Plus Far", "Zoom Plus Close"],
  court: ["Roland Garros", "London", "US Open", "Australian Open", "Indian Wells"],
  bars: ["Always", "Until the serve", "Off"],
  scoreboard: ["Always", "Until the serve", "Off"],
  sound: ["Loud", "Medium", "Quiet", "Off"],
  assist: ["Off", "On"],
  game: ["Original", "New"],
  readout: ["Off", "On"],
  glow: ["Off", "On"],
};
const USUAL = { camera: 0, court: 0, bars: 1, scoreboard: 1, sound: 0, assist: 1, game: 0, readout: 0, glow: 1 };

const LOUDNESS = [1, .5, .2, 0]; // of CHOICES.sound

const usual_keys = () => Object.fromEntries(Object.entries(DOES).map(([what, does]) => [what, [...does.keys]]));

let kept = {};
try { kept = JSON.parse(localStorage.getItem("tennis")) || {}; } catch (e) { /* nothing is remembered here */ }
if (!(kept.since >= 2)) { delete kept.readout; delete kept.assist; } // their usual has changed since
if (!(kept.since >= 5)) { kept.game &&= 1; delete kept.numbers; delete kept.equal; } // there were three new games
kept.since = 5;
kept.keys = { ...usual_keys(), ...kept.keys };
for (const what in kept.keys) if (!DOES[what]) delete kept.keys[what]; // from an older game
for (const what in CHOICES) if (!CHOICES[what][kept[what]]) kept[what] = USUAL[what];

function keep() {
  try { localStorage.setItem("tennis", JSON.stringify(kept)); } catch (e) { /* then only until the page is closed */ }
}
