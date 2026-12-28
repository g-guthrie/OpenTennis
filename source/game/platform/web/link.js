// Two people, one match. Each computer plays all of it, and they tell each other only which keys are pressed (match/online.h).
// This is what joins them: who sits where, how the match begins, that both clocks go alike, and what is said when the line is bad.

const Link = (() => {
  const COMPARED = 60;      // as in match/online.h
  const HEAD = 7, MOST = 32; // of a message of keys: its numbers, and the most keys in it
  const PATIENCE = 700;     // ms until it is said that the other one is late

  let wire = null;          // wires.js
  let is_one_keyboard = false; // two windows on one computer: the one with the keyboard tells what the other one's player presses
  let seat = 0;             // 0: this one was there first, and has the near player
  let played = 0;           // of CHOICES.game
  let is_on = false;        // both are there, and play
  let match = 0;            // its seed: what belongs to an older one is not listened to
  let held_there = 0;       // of this one's keys, those pressed on the other window's keyboard
  let rests_there = false;
  let heard_at = 0, told_at = 0, theirs = 0, delay = 0; // ms; theirs: the other one's clock in his last message; delay: there and back
  let ahead = 0;            // of the other one, in ticks
  let compares = 0, marks = {}; // by tick: what one of the two saw
  let beats = 0;
  let room = 0;             // in the game's memory, for keys

  const say = $("notice");
  let says_until = 0;
  function notice(text, seconds = 0) { // 0: until something else is to be said
    clearTimeout(says_until);
    if (say.textContent !== text) say.textContent = text;
    if (seconds) says_until = setTimeout(() => { say.textContent = ""; }, 1000 * seconds);
  }

  // ---- the keys, there and back ----

  // [match, first tick, how many ticks he has settled, how many of mine he knows, his lead, his clock, mine as he last heard it, rests; keys]
  // Every message has all keys the other one does not know yet: one that is lost does no harm.
  let known = 0; // of this one's ticks the other one knows so many

  function tell() {
    if (!is_on) return;
    room ||= Module._malloc(4 * MOST);
    const count = Module._tell_keys(known, room), now = performance.now(), sent = Module._ticks_sent();
    const message = new Int32Array(HEAD + 1 + count);
    message.set([match, known, sent, Module._ticks_heard(), Math.round(16 * ahead), now, theirs && theirs + (now - heard_at), screen ? 1 : 0]);
    message.set(Module.HEAPU32.subarray(room >> 2, (room >> 2) + count), HEAD + 1);
    wire.hurry(message, now - heard_at > 250);
    told_at = now;
  }

  function hears_keys(message) {
    if (!is_on || message[0] !== match) return;
    const [, from, sent, knows, their_lead, clock, mine, rests] = message, keys = message.subarray(HEAD + 1);
    room ||= Module._malloc(4 * MOST);
    Module.HEAPU32.set(keys, room >> 2);
    Module._hear_keys(from, room, keys.length);
    known = Math.max(known, knows);
    heard_at = performance.now();
    theirs = clock;
    if (mine) delay += (Math.max(0, heard_at - mine) - delay) * (delay ? .05 : 1);
    // Both see the other one late by the same delay, so half of what differs is true.
    ahead += (Module._ticks_sent() - sent - ahead) * .1;
    const truly = (ahead - their_lead / 16) / 2;
    Module._keep_pace(Math.abs(truly) < .6 ? 1 : 1 - Math.max(-.04, Math.min(.04, truly * .015)));
    if (!!rests !== rests_there) { rests_there = !!rests; stand_or_play(); }
  }

  function beat() { // also when nobody plays: a pause has to be known, and what was lost to be sent again
    if (!is_on) return;
    if (performance.now() - told_at > 50) tell();
    if (performance.now() - heard_at > PATIENCE) notice("Waiting for the other player");
    else if (/^Waiting/.test(say.textContent)) notice("");
    compare();
  }

  function compare() {
    room ||= Module._malloc(4 * MOST);
    while (Module._mark_at(compares, room)) {
      const mark = Module.HEAPU32[room >> 2];
      wire.send({ is: "mark", match, at: compares, mark });
      compare_mark(compares, mark);
      compares += COMPARED;
    }
  }

  function compare_mark(at, mark) {
    if (marks[at] === undefined) marks[at] = mark;
    else if (marks[at] !== mark) end("The two matches have come apart");
    else delete marks[at];
  }

  // ---- the match begins ----

  function start_match({ seed, assists, game, lab }) {
    Lab.close(); // a number changed on one side alone would make two matches of one
    Lab.tells(lab);
    Module._play_new_game(game);
    played = game;
    Notes.show();
    if (!Module._new_match(seat, seed, 3, assists) || !Module._play_online()) throw new Error("the match could not start");
    match = seed;
    is_on = true;
    known = held_there = ahead = delay = theirs = compares = 0;
    heard_at = performance.now();
    rests_there = false;
    marks = {};
    clearInterval(beats);
    beats = setInterval(beat, 25);
    if (screen) resume(); else stand_or_play();
    notice("");
  }

  const HEARS = {
    seat({ seat: mine }) {
      seat = mine;
      if (is_on) return;
      notice("Waiting for the other player: open this page there, and choose Play Online");
      if (screen) show();
    },
    there() { if (seat && !is_on) say_here(); }, // both are in the room
    full() { end("Two are playing already"); },
    // The second one has what it takes: here is what is played.
    here({ assist }) {
      if (seat) return;
      const start = { seed: 1 + Math.floor(Math.random() * 0x3fffffff), assists: kept.assist | assist << 1, players: on_court, court, game: kept.game, lab: Lab.text() };
      wire.send({ is: "begin", ...start });
      start_match(start);
    },
    async begin(start) {
      notice("The match is coming");
      const comes = go_to_court(start.court);
      await change_players(start.players);
      await comes;
      if (wire) start_match(start);
    },
    held({ pressed }) { held_there = pressed; },
    mark({ match: of, at, mark }) { if (is_on && of === match) compare_mark(at, mark); },
    bye() { waits_again("The other player has left"); },
    gone() { waits_again("The other player is gone"); },
  };

  async function say_here() {
    notice("The other player is there");
    if (is_one_keyboard) await everything_loaded;
    wire?.send({ is: "here", assist: kept.assist });
  }

  const hear = message => {
    if (!wire) return;
    if (message instanceof Int32Array) return hears_keys(message);
    Promise.resolve().then(() => HEARS[message.is]?.(message)).catch(e => end("Sorry: " + e.message));
  };

  // ---- there and away ----

  function invite() { // a second window
    const name = Wires.any_name(), wide = Math.floor(window.screen.availWidth / 2);
    is_one_keyboard = true;
    seat = 0;
    wire = Wires.between_windows(name, hear);
    const url = new URL(location.href);
    url.search = "?join=" + name;
    const other = window.open(url, "_blank", `popup,left=${wide},top=0,width=${wide},height=${window.screen.availHeight}`);
    if (!other) close();
    return !!other;
  }

  function join(name) { // this is that window
    is_one_keyboard = true;
    Sound.loud(0); // both are in one place: once is enough
    Module._pause_match(1);
    wire = Wires.between_windows(name, hear);
    seat = 1;
    notice("Waiting for the other window");
    say_here();
  }

  function meet(name = "court") { // another computer that has this page open
    is_one_keyboard = false;
    notice("Connecting");
    wire = Wires.online(name, hear, lost => { if (wire && !is_on) lost ? end("There is no server to play through") : notice("Connecting"); });
  }

  function stop() { // and on alone, against the computer
    clearInterval(beats);
    held_there = 0;
    rests_there = false;
    if (is_on) {
      is_on = false;
      APPLY.game(kept.game);
      Module._new_match(0, 1 + Math.floor(Math.random() * 0x3fffffff), 1, kept.assist);
    }
    stand_or_play();
    if (screen) show();
  }

  function waits_again(why) { // whoever comes next can begin with this one
    if (is_one_keyboard) return end(why);
    stop();
    notice(why, 6);
  }

  function close() {
    wire?.close();
    wire = null;
  }

  function end(why) {
    if (!wire) return;
    wire.send({ is: "bye" });
    close();
    stop();
    Sound.loud(LOUDNESS[kept.sound]);
    notice(why, 6);
    if (is_one_keyboard && seat) window.close(); // the second window is there for this alone
  }

  const leave = () => end("");

  function stand_or_play() {
    Module._pause_match(screen || rests_there || Lab.stands() ? 1 : 0);
    if (is_on) notice(rests_there && !screen ? "The other player has paused" : "");
  }

  addEventListener("pagehide", () => wire?.send({ is: "bye" }));

  return {
    invite, join, meet, leave, stand_or_play, tell,
    keys: () => wire && !is_on && is_one_keyboard && seat ? 0 : Module.keysDown | held_there,
    is_on: () => is_on,
    is_one_keyboard: () => is_on && is_one_keyboard,
    game: () => played,
    waits: () => !!wire && !is_on,
    seat: () => seat,
    line: () => is_on && !is_one_keyboard ? Math.round(delay) + " ms, " + (wire.is_direct() ? "direct" : "through the server") : "",
    rests() { if (is_on) tell(); },
    held(pressed) { if (is_on) wire.send({ is: "held", pressed }); }, // the other one's keys, pressed on this window's keyboard
  };
})();
