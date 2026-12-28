// The levers of the new game: every number of its strokes, to change while the match goes on. They are on the screen whenever that game
// starts. What there is to set the game says itself (play/lab_words.c). On the left the shot as it flies, on the right its numbers.

const Lab = (() => {
  const SHOTS = ["tap-flat", "tap-topspin", "tap-slice", "held-flat", "held-topspin", "held-slice"];
  const NAMES = { "tap-flat": "Flat", "tap-topspin": "Topspin", "tap-slice": "Slice", "held-flat": "Power Flat", "held-topspin": "Power Topspin", "held-slice": "Power Slice" };
  const TINT = { flat: "#5fe08a", topspin: "#6aa8ff", slice: "#ffe066" };
  const AIMS = [["deep", 1], ["middle", 0], ["short", -1]]; // and what the stick says
  const AIM_NAMES = { deep: "Deep", middle: "Sideways", short: "Short" };
  const OTHERS = { serve: "First Serve", "second-serve": "Second Serve", return: "Return", volley: "Volley", lob: "Lob", drop: "Drop Shot", smash: "Smash" };
  const SWITCHES = ["equal", "return-strokes"];
  const OPEN_AT_FIRST = ["Speed and Flight", "Where It Comes Down"];
  const FOLLOWS = ["Speed", "Height Over the Net", "Spin"], FOLLOWED = [["speed"], ["clearance", "short-clearance"], ["spin"]];
  const WITH = { // what the shot on the left is hit with
    behind: { label: "Behind the Baseline", unit: "cm", from: -500, to: 400, step: 10, usual: 60 },
    wide: { label: "Drawn Wide, Hit Crosscourt", unit: "cm", from: -400, to: 600, step: 10, usual: 100 },
    height: { label: "Contact Height", unit: "cm", from: 20, to: 230, step: 5, usual: 105 },
    meter: { label: "Meter", unit: "%", from: 0, to: 100, step: 5, usual: 80 },
    incoming: { label: "Speed of Their Ball, as It Is Met", unit: "km/h", from: 15, to: 100, step: 5, usual: 45 },
    timing: { label: "How Badly Timed", unit: "%", from: 0, to: 100, step: 5, usual: 0 },
    rating: { label: "Rating of This Side", unit: "", from: 30, to: 100, step: 1, usual: 76 },
    stamina: { label: "Stamina Left", unit: "%", from: 0, to: 100, step: 5, usual: 100 },
  };
  const BASELINE = 1189, SIDELINE = 411.5, SERVICE_LINE = 640; // cm

  const box = $("lab");
  let words = [];        // { shot, what, group, label, unit, from, to, step, usual }
  let shot = "tap-flat", aim = "deep", is_open = false, stands = false, watches = false, shows_text = false;
  const tried = Object.fromEntries(Object.entries(WITH).map(([what, w]) => [what, w.usual]));
  const landed = Object.fromEntries(SHOTS.map(s => [s, []])); // of the real match: { who, deep, aside, fate }

  kept.lab ||= {};
  kept.lab.at ||= 0;
  kept.lab.open ||= Object.fromEntries(OPEN_AT_FIRST.map(title => [title, true])); // sections by their titles
  kept.lab.sets = [0, 1, 2].map(i => kept.lab.sets?.[i] || {}); // only what is not as usual

  // ---- the numbers ----

  const set_now = () => kept.lab.sets[kept.lab.at];
  const name = word => word.shot + " " + word.what;
  const word_of = (shot, what) => words.find(w => w.shot === shot && w.what === what);
  const value_of = word => set_now()[name(word)] ?? word.usual;
  const value = (shot, what) => value_of(word_of(shot, what));
  const closes = () => words.length ? value("all", "ring-closes") : 80; // per cent of the meter
  const text = () => Object.entries(set_now()).map(([what, v]) => what + " " + v).join("\n") + "\n";

  function learns_words() {
    words = UTF8ToString(Module._lab_lists()).trim().split("\n").map(line => {
      const [shot, what, group, label, unit, from, to, step, usual] = line.split("|");
      return { shot, what, group: OTHERS[shot] || group, unit, from: +from, to: +to, step: +step, usual: +usual,
        label: label.replace(/^.* Against (?=tap-|held-)/, "").replace(/(tap|held)-\w+/, s => NAMES[s]) };
    });
    for (const set of kept.lab.sets)
      for (const what in set) if (!words.some(w => name(w) === what)) delete set[what]; // from an older game
  }

  function tells(said) { // to the game; said: the numbers of the other window
    if (!words.length) learns_words();
    const bytes = new TextEncoder().encode((said ?? text()) + "\0");
    const room = Module._lab_lists();
    Module.HEAPU8.set(bytes, room);
    return Module._lab_takes();
  }

  function change(word, v) {
    const digits = (String(word.step).split(".")[1] || "").length;
    v = +Math.min(word.to, Math.max(word.from, Math.round(v / word.step) * word.step)).toFixed(digits);
    if (v === word.usual) delete set_now()[name(word)];
    else set_now()[name(word)] = v;
    keep();
    tells();
    looks_again();
  }

  // ---- one shot, flown ----

  function flies(shot, aim, by = tried) { // by: whose ratings
    const HEAD = 11, full = closes(), meter = tried.meter / full;
    const at = Module._lab_flies_from(SHOTS.indexOf(shot), AIMS.find(([a]) => a === aim)[1], -BASELINE - tried.behind, -tried.wide, tried.height,
      Math.min(1, meter), full < 100 ? Math.max(0, (tried.meter - full) / (100 - full)) : 0, tried.incoming, tried.timing / 100, by.rating, by.stamina / 100) >> 2;
    const [count, speed, over, spin, strength, deep, aside, spread_deep, spread_aside, slowest, fastest] = Module.HEAPF32.slice(at, at + HEAD);
    const points = Module.HEAPF32.slice(at + HEAD, at + HEAD + 3 * count);
    return { count, speed, over, spin, strength, deep, aside, spread_deep, spread_aside, slowest: speed * slowest, fastest: speed * fastest, points };
  }

  // ---- drawn ----

  const canvas_of = (width, height) => Object.assign(element("canvas"), { width: 2 * width, height: 2 * height });
  const map = canvas_of(290, 400), side = canvas_of(290, 100), speeds = canvas_of(290, 66);
  const MAP = { scale: .29, middle: 145, net: 388 };                    // points to a cm
  const SIDE = { scale: .078, tall: .22, net: 118, floor: 92 };
  const on_map = (deep, aside) => [MAP.middle + aside * MAP.scale, MAP.net - deep * MAP.scale];
  const on_side = (x, y) => [SIDE.net + x * SIDE.scale, SIDE.floor - y * SIDE.tall];
  const tint = shot => TINT[shot.split("-")[1]];

  function begins(canvas) {
    const g = canvas.getContext("2d");
    g.setTransform(2, 0, 0, 2, 0, 0);
    g.clearRect(0, 0, canvas.width, canvas.height);
    return g;
  }

  function line(g, color, width, ...points) {
    g.strokeStyle = color;
    g.lineWidth = width;
    g.beginPath();
    points.forEach(([x, y], i) => i ? g.lineTo(x, y) : g.moveTo(x, y));
    g.stroke();
  }

  function dot(g, color, [x, y], radius, is_ring) {
    g.beginPath();
    g.arc(x, y, radius, 0, 7);
    g[is_ring ? "strokeStyle" : "fillStyle"] = color;
    g.lineWidth = 1.5;
    is_ring ? g.stroke() : g.fill();
  }

  function cluster(g, f, color, is_chosen) {
    const [x, y] = on_map(f.deep, f.aside);
    g.beginPath();
    g.ellipse(x, y, Math.max(1.5, f.spread_aside * MAP.scale), Math.max(1.5, f.spread_deep * MAP.scale), 0, 0, 7);
    g.globalAlpha = is_chosen ? .38 : .1;
    g.fillStyle = color;
    g.fill();
    g.globalAlpha = is_chosen ? 1 : .55;
    g.strokeStyle = color;
    g.lineWidth = is_chosen ? 2 : 1;
    g.stroke();
    g.globalAlpha = 1;
  }

  // Where the middle can be taken hold of: at the number itself, which the shot misses when it is hit from a bad place, or late.
  const hold_of = aim => on_map(value(shot, aim + "-depth"), value(shot, aim + "-side"));
  const edges_of = f => ({ aside: on_map(f.deep, f.aside + f.spread_aside), deep: on_map(f.deep + f.spread_deep, f.aside) });

  function draw_map() {
    const g = begins(map), WHITE = "#ffffffc0";
    g.fillStyle = "#24587a";
    g.fillRect(...on_map(BASELINE, -SIDELINE), 2 * SIDELINE * MAP.scale, BASELINE * MAP.scale);
    line(g, WHITE, 1.5, on_map(0, -SIDELINE), on_map(BASELINE, -SIDELINE), on_map(BASELINE, SIDELINE), on_map(0, SIDELINE));
    line(g, WHITE, 1, on_map(SERVICE_LINE, -SIDELINE), on_map(SERVICE_LINE, SIDELINE));
    line(g, WHITE, 1, on_map(0, 0), on_map(SERVICE_LINE, 0));
    line(g, "#fff", 3, on_map(0, -SIDELINE - 60), on_map(0, SIDELINE + 60));
    for (const { who, deep, aside, fate } of landed[shot]) if (fate !== 2) dot(g, who ? "#fffa" : "#fff", on_map(deep, aside), 2.2, !!who);
    for (const other of SHOTS) if (other !== shot) cluster(g, flies(other, aim), tint(other), false);
    for (const [other] of AIMS) if (other !== aim) dot(g, tint(shot), hold_of(other), 4, true);
    const f = flies(shot, aim), edges = edges_of(f);
    cluster(g, f, tint(shot), true);
    line(g, tint(shot), 1, hold_of(aim), on_map(f.deep, f.aside));
    dot(g, tint(shot), hold_of(aim), 5);
    dot(g, "#fff", edges.aside, 3.5);
    dot(g, "#fff", edges.deep, 3.5);
  }

  // How fast this shot turns out, ball by ball: his, and thinner that of a usual player. Four of five are between the marks.
  function draw_speeds() {
    const g = begins(speeds), FROM = 60, TO = 200, FOOT = 52, TALL = 42, WITHIN = 1.2816, across = kmh => 290 * (kmh - FROM) / (TO - FROM);
    const usual = Object.fromEntries(Object.entries(WITH).map(([what, w]) => [what, w.usual]));
    for (const [by, color, width] of [[usual, "#fff6", 1], [tried, tint(shot), 2.5]]) {
      const f = flies(shot, aim, by), wide = Math.max(.5, (f.fastest - f.slowest) / 2 / WITHIN);
      line(g, color, width, ...Array.from({ length: 146 }, (_, i) => {
        const kmh = FROM + i * (TO - FROM) / 145;
        return [across(kmh), FOOT - TALL * Math.exp(-(((kmh - f.speed) / wide) ** 2) / 2)];
      }));
      if (by === tried) for (const kmh of [f.slowest, f.fastest]) line(g, "#fff", 1.5, [across(kmh), FOOT - 6], [across(kmh), FOOT + 3]);
    }
    g.fillStyle = "#fff9";
    g.font = "600 10px system-ui";
    g.textAlign = "center";
    for (let kmh = 80; kmh < TO; kmh += 20) g.fillText(kmh, across(kmh), 63);
  }

  const net_hold = () => on_side(0, 100 + flies(shot, aim).over);

  function draw_side() {
    const g = begins(side);
    line(g, "#ffffff70", 1.5, on_side(-1500, 0), on_side(2200, 0));
    for (const x of [-BASELINE, BASELINE]) line(g, "#fff", 2, on_side(x, 0), on_side(x, 12));
    line(g, "#fff", 2, on_side(0, 0), on_side(0, 100));
    for (const other of [...SHOTS.filter(s => s !== shot), shot]) {
      const { points, count } = flies(other, aim);
      g.globalAlpha = other === shot ? 1 : .3;
      line(g, tint(other), other === shot ? 2.5 : 1, ...Array.from({ length: count }, (_, i) => on_side(points[3 * i], points[3 * i + 1])));
    }
    g.globalAlpha = 1;
    dot(g, "#fff", net_hold(), 4);
  }

  function in_words() {
    const { points, count, speed, over, spin, strength } = flies(shot, aim), ACROSS = 300; // cm behind the bounce
    let bounce = 1;
    while (bounce < count - 1 && points[3 * bounce + 1] > 6) ++bounce;
    let there = bounce;
    while (there < count - 1 && points[3 * there] < points[3 * bounce] + ACROSS) ++there;
    return `${Math.round(speed)} km/h, ${Math.round(over)} cm over the net, ${Math.round(Math.abs(spin) / 50) * 50} rpm ${spin > 0 ? "topspin" : "slice"}, ` +
      `down after ${(bounce / 60).toFixed(2)} s. Three metres on it is ${Math.round(points[3 * there + 1])} cm high. Strength ${Math.round(100 * strength)}%.`;
  }

  // ---- by hand ----

  const from = (canvas, e) => { const b = canvas.getBoundingClientRect(); return [(e.clientX - b.left) * 290 / b.width, (e.clientY - b.top) * 290 / b.width]; };
  const apart = ([a, b], [c, d]) => Math.hypot(a - c, b - d);

  function drags(canvas, grasps) { // grasps: from where he takes hold to what a move of the pointer does
    let moves = null;
    canvas.onpointerdown = e => { moves = grasps(from(canvas, e)); if (moves) canvas.setPointerCapture(e.pointerId); };
    canvas.onpointermove = e => moves?.(from(canvas, e));
    canvas.onpointerup = canvas.onpointercancel = () => { moves = null; };
  }

  drags(map, at => {
    const NEAR = 9, f = flies(shot, aim), edges = edges_of(f), [x, y] = on_map(f.deep, f.aside);
    for (const [edge, what, spread, distance] of [["aside", "spread-side", f.spread_aside, p => p[0] - x], ["deep", "spread-depth", f.spread_deep, p => y - p[1]]])
      if (apart(at, edges[edge]) < NEAR) {
        const wider = spread / Math.max(1, value(shot, what)); // by bad timing and the rest
        return p => change(word_of(shot, what), Math.max(0, distance(p)) / MAP.scale / wider);
      }
    const nearest = AIMS.map(([a]) => a).sort((a, b) => apart(at, hold_of(a)) - apart(at, hold_of(b)))[0];
    aim = nearest;
    const moves = p => {
      set_now()[shot + " " + aim + "-side"] = 0;
      change(word_of(shot, aim + "-side"), Math.abs(p[0] - MAP.middle) / MAP.scale);
      change(word_of(shot, aim + "-depth"), (MAP.net - p[1]) / MAP.scale);
    };
    show();
    return apart(at, hold_of(aim)) < 2 * NEAR ? moves : null;
  });

  drags(side, at => {
    if (apart(at, net_hold()) > 14 || value(shot, "follows") === 1) return null;
    const what = aim === "short" ? "short-clearance" : "clearance";
    let last = at[1];
    return p => {
      const by = (last - p[1]) / SIDE.tall, word = word_of(shot, what);
      if (Math.abs(by) < word.step) return;
      last = p[1];
      change(word, value_of(word) + by);
    };
  });

  // ---- the page ----

  let rows = []; // { word, row, inputs }

  function number_row(word, v, turned) {
    const row = element("div", "number"), slide = element("input"), exact = element("input");
    for (const [input, type] of [[slide, "range"], [exact, "number"]]) {
      Object.assign(input, { type, min: word.from, max: word.to, step: word.step, value: v });
      input.setAttribute("aria-label", word.label);
    }
    slide.oninput = () => turned(+slide.value);
    exact.onchange = () => turned(+exact.value);
    row.append(element("span", "", word.label), exact, element("i", "", word.unit), slide);
    return { word, row, inputs: [slide, exact] };
  }

  function chooses_row(word, all, columns) {
    const row = element("div", "number"), choose = element("select");
    all.forEach((label, i) => choose.append(new Option(label, i)));
    choose.value = value_of(word);
    choose.style.gridColumn = "2 / 4";
    choose.onchange = () => change(word, +choose.value);
    row.style.gridTemplateColumns = columns;
    row.append(element("span", "", word.label), choose);
    return { word, row, inputs: [choose] };
  }

  const row_of = word => word.what === "follows" ? chooses_row(word, FOLLOWS, "1fr 40px 90px")
    : SWITCHES.includes(word.what) ? chooses_row(word, ["Off", "On"], "1fr 20px 50px") : number_row(word, value_of(word), v => change(word, v));

  let sections = []; // { title, list, count }: how many are not as usual
  const all_open = () => sections.length > 0 && sections.every(s => kept.lab.open[s.title]);

  function section(title, list) {
    const all = element("details"), head = element("summary", "", title), count = element("b");
    const made = list.map(row_of);
    rows.push(...made);
    sections.push({ title, list, count });
    head.append(count);
    all.open = !!kept.lab.open[title];
    all.ontoggle = () => { kept.lab.open[title] = all.open; keep(); };
    all.append(head, ...made.map(r => r.row));
    return all;
  }

  function grouped(list) { // in the order the game tells them
    const by = new Map();
    for (const word of list) by.set(word.group, [...by.get(word.group) || [], word]);
    return [...by].map(([title, list]) => section(title, list));
  }

  const key = (label, press, is_on = false) => { const b = element("button", is_on ? "on" : "", label); b.onclick = () => { press(); show(); canvas.focus(); }; return b; };
  const keys = (...all) => { const k = element("div", "keys"); k.append(...all); return k; };

  function plays_anew() {
    stands = false;
    Link.stand_or_play();
    Module._new_match(0, 1 + Math.floor(Math.random() * 0xfffffff), watches ? 0 : 1, kept.assist);
  }

  function resets(is_his) {
    for (const what in set_now()) if (is_his(what)) delete set_now()[what];
    keep();
    tells();
  }

  const told = element("p");

  function text_field() {
    const field = element("textarea");
    field.value = text();
    field.setAttribute("aria-label", "The settings as text");
    field.onchange = () => {
      const set = {};
      for (const line of field.value.split("\n")) {
        const [shot, what, v] = line.replace(/#.*/, "").trim().split(/\s+/);
        if (word_of(shot, what) && Number.isFinite(+v)) set[shot + " " + what] = +v;
      }
      kept.lab.sets[kept.lab.at] = set;
      keep();
      tells();
      show();
    };
    return field;
  }

  function show() {
    box.hidden = !is_open;
    if (!is_open) return;
    const scrolled = [...box.children].map(side => side.scrollTop);
    const left = element("div", "side"), right = element("div", "side"), shots = element("div", "shots");
    const is_unfolded = all_open();
    rows = [];
    sections = [];
    for (const s of SHOTS) {
      const button = key(NAMES[s], () => { shot = s; }, s === shot);
      button.style.setProperty("--tint", tint(s));
      shots.append(button);
    }
    left.append(
      keys(key(stands ? "Go On" : "Stand Still", () => { stands = !stands; Link.stand_or_play(); }, stands),
        key("Watch Two Computers", () => { watches = !watches; plays_anew(); }, watches), key("Close", close)),
      shots, map,
      keys(...AIMS.map(([a]) => key(AIM_NAMES[a], () => { aim = a; }, a === aim)), key("Clear Dots", () => { landed[shot] = []; })),
      side, told, element("h2", "", "Speed, km/h"), speeds, element("h2", "", "Hit With"),
      ...Object.entries(WITH).map(([what, word]) => number_row(word, tried[what], v => { tried[what] = v; looks_again(); }).row));
    right.append(
      keys(...["A", "B", "C"].map((label, i) => key(label, () => { kept.lab.at = i; keep(); tells(); }, i === kept.lab.at)),
        key("Reset Shot", () => resets(what => what.startsWith(shot + " "))), key("Reset All", () => resets(() => true)),
        key(is_unfolded ? "Fold All" : "Open All", () => { const open = !all_open(); for (const s of sections) kept.lab.open[s.title] = open; keep(); }),
        key("As Text", () => { shows_text = !shows_text; }, shows_text)),
      ...(shows_text ? [text_field()] : []),
      element("h2", "", NAMES[shot]), ...grouped(words.filter(w => w.shot === shot)),
      element("h2", "", "Every Shot"), ...grouped(words.filter(w => w.shot === "all")),
      element("h2", "", "Other Strokes"), ...grouped(words.filter(w => w.shot in OTHERS)));
    box.replaceChildren(left, right);
    [left, right].forEach((side, i) => { side.scrollTop = scrolled[i] || 0; });
    looks_again();
  }

  function looks_again() { // the numbers have changed, and nothing else
    if (!is_open) return;
    const follow = FOLLOWED[value(shot, "follows")];
    for (const { word, row, inputs } of rows) {
      for (const input of inputs) if (+input.value !== value_of(word)) input.value = value_of(word);
      row.classList.toggle("changed", name(word) in set_now());
      row.classList.toggle("follows", word.shot === shot && follow.includes(word.what));
    }
    for (const { list, count } of sections) count.textContent = list.filter(w => name(w) in set_now()).length || "";
    draw_map();
    draw_side();
    draw_speeds();
    told.textContent = in_words();
  }

  function saw(who, s) { // a stroke of the match
    const MOST = 60, KINDS = { 1: "flat", 2: "slice", 3: "topspin" }, dots = landed[(s.is_power ? "held-" : "tap-") + KINDS[s.kind]];
    dots.push({ who, deep: s.deep, aside: s.aside, fate: s.fate });
    if (dots.length > MOST) dots.shift();
    if (is_open && !box.hidden) draw_map();
  }

  function close() {
    if (!is_open) return;
    is_open = stands = false;
    if (watches) { watches = false; plays_anew(); }
    Link.stand_or_play();
    box.hidden = true;
  }

  function open() {
    if (Link.waits() || Link.is_on()) return;
    is_open = true;
    show();
  }

  return { open, close, tells, text, saw, closes, is_open: () => is_open, stands: () => stands };
})();
