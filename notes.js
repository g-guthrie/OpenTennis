// What came of the shots: the last one of each player beside the court, and the statistics of the match in the pause menu.
const Notes = (() => {
  // The numbers of a shot, in the order main.c gives them (struct ShotNote, play/court.h).
  const ORDER = ["kind", "is_serve", "is_return", "is_volley", "is_smash", "is_power", "there_were", "held", "loaded", "pace",
    "from_height", "speed", "over_net", "lift", "timing", "quality", "deep", "fate", "window", "suits", "borrowed", "aside"];
  const FLATS = 1, TOPSPINS = 3, KIND = ["", "Flat", "Slice", "Topspin", "Lob", "Smash", "Drop Shot"];
  const IN = 0, OUT = 1, NET = 2;
  const closes = () => game() ? Lab.closes() / 100 : .7; // of the meter: from here on it is red
  const SERVICE_LINE = 640; // cm from the net: a reply that comes down nearer is weak

  const nobody = () => ({ of: {}, held: 0, loaded: 0, even: 0, full: 0, with_power: [0, 0], without: [0, 0] }); // [won, played]
  const nothing = () => [nobody(), nobody()];
  let of_game = CHOICES.game.map(nothing);
  let last = [null, null];              // shots
  let rally = null;                     // the shot that is not answered yet: { who, shot, sum }
  let risked = [false, false], has_hit = false; // in this point

  const game = () => Link.is_on() ? Link.game() : kept.game;
  const sums = () => of_game[game()];
  const is_stroke = s => !s.is_serve && !s.is_return && !s.is_volley && !s.is_smash && s.kind >= FLATS && s.kind <= TOPSPINS;

  function name_of_shot(s) {
    const kind = KIND[s.kind];
    if (s.is_serve) return kind + " Serve";
    if (s.is_smash) return "Smash";
    if (s.is_volley) return kind + " Volley";
    if (s.is_return) return kind + " Return";
    return is_stroke(s) ? (s.is_power ? "Power " : game() || s.held < 12 ? "Finesse " : "") + kind : kind;
  }

  // ---- what the game tells ----

  function shot(who, numbers) {
    const s = Object.fromEntries(ORDER.map((name, i) => [name, numbers[i]])), one = sums()[who];
    if (rally) {
      rally.shot.met_at = s.from_height;
      if (rally.sum && s.fate === IN && s.deep < SERVICE_LINE && s.kind !== 6) ++rally.sum.weak;
    }
    last[who] = s;
    if (is_stroke(s)) Lab.saw(who, s);
    has_hit = true;
    let sum = null;
    if (is_stroke(s)) {
      sum = one.of[name_of_shot(s)] ||= { hits: 0, winners: 0, errors: 0, weak: 0 };
      ++sum.hits;
      if (s.fate === OUT || s.fate === NET) ++sum.errors;
      if (s.is_power) {
        risked[who] = true;
        ++one.held;
        one.loaded += s.loaded;
        if (s.loaded >= closes()) ++one.even;
        if (s.loaded > .995) ++one.full;
      }
    }
    rally = { who, shot: s, sum };
    show();
  }

  function point(winner) {
    if (winner >= 0 && has_hit) {
      if (rally?.sum && rally.who === winner && rally.shot.fate === IN) ++rally.sum.winners;
      for (const who of [0, 1]) {
        const count = sums()[who][risked[who] ? "with_power" : "without"];
        ++count[1];
        if (who === winner) ++count[0];
      }
    }
    rally = null;
    risked = [false, false];
    has_hit = false;
  }

  // ---- to look at ----

  const row = (cells, tag = "td") => { const r = element("tr"); r.append(...cells.map(c => element(tag, "", c))); return r; };
  const table_of = rows => { const t = element("table", "notes"); t.append(...rows); return t; };
  const share = (part, all) => all ? Math.round(100 * part / all) + "%" : "–";

  const word = t => t < -.3 ? "Too soon" : t > .2 ? "Too late" : Math.abs(t) <= .1 ? "Perfect" : "Good";
  const READ = [
    ["", name_of_shot],
    ["Time available", s => s.is_serve ? "–" : s.there_were + " frames"],
    ["Button held", s => s.is_serve ? "–" : s.held + " frames"],
    ["Meter", s => s.is_power ? Math.round(100 * s.loaded) + "%" : "–"],
    ["Speed at release", s => s.is_serve ? "–" : s.pace.toFixed(1) + " m/s"],
    ["Contact height", s => Math.round(s.from_height) + " cm"],
    ["Speed left by the height", s => game() && is_stroke(s) ? Math.round(100 * s.suits) + "%" : "–"],
    ["Ball speed", s => Math.round(s.speed) + " km/h"],
    ["Over the net", s => s.fate === NET ? "Net" : Math.round(s.over_net) + " cm"],
    ["Spin", s => Math.abs(s.lift).toFixed(2) + (s.lift < 0 ? " N top" : " N back")],
    ["Timing", s => word(s.timing)],
    ["Perfect was", s => s.is_serve ? "–" : s.window >= 1 ? Math.round(s.window) + " frames" : "Not possible"],
    ["Height when met", s => s.met_at ? Math.round(s.met_at) + " cm" : "–"],
  ];

  function show() {
    const readout = $("readout");
    readout.hidden = !kept.readout;
    if (readout.hidden) return;
    readout.replaceChildren(table_of([row(["Last shot", "You", "Opponent"], "th"),
      ...READ.map(([label, read]) => row([label, ...last.map(s => s ? read(s) : "–")]))]));
  }

  function table() {
    const both = sums(), pair = read => both.map(read), hits = one => Object.values(one.of).reduce((n, s) => n + s.hits, 0);
    const kinds = ["Finesse Topspin", "Finesse Flat", "Finesse Slice", ...(game() ? [] : ["Topspin", "Flat", "Slice"]),
      "Power Topspin", "Power Flat", "Power Slice"];
    const names = ["You", "Opponent"];
    return table_of([
      row([CHOICES.game[game()], ...names, ""], "th"),
      row(["Power, of all groundstrokes", ...pair(one => share(one.held, hits(one)))]),
      row(["Average meter at release", ...pair(one => one.held ? Math.round(100 * one.loaded / one.held) + "%" : "–")]),
      row(["Meter reached red", ...pair(one => share(one.even, one.held))]),
      row(["Meter full", ...pair(one => share(one.full, one.held))]),
      row(["Points won after trying power", ...pair(one => share(...one.with_power))]),
      row(["Points won without power", ...pair(one => share(...one.without))]),
      row(["You / Opponent", "Hits", "Winners", "Errors", "Weak replies"], "th"),
      ...kinds.map(kind => row([kind, ...["hits", "winners", "errors", "weak"].map(what => pair(one => one.of[kind]?.[what] || 0).join(" / "))])),
    ]);
  }

  function clear() {
    of_game[game()] = nothing();
    last = [null, null];
    show();
  }

  return { shot, point, show, table, clear };
})();
