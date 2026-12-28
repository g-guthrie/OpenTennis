// Plays the sounds the game asks for by name (match/sounds.h). data/sounds/*.bin: tools/match/web_data.py.
const Sound = (() => {
  let context = null, all = null, voice = null, loudness = 1, spoken = 0;
  const packs = {}, loops = {}, playing = {};          // packs: what is known of every court, and of the one that is played on

  // A list of sounds and their clips. A clip is decoded when it is first wanted; hits are wanted at once, so they are decoded early.
  async function load(name, as) {
    const bytes = await (await fetch(at_site("data/sounds/" + name + ".bin"))).arrayBuffer(), length = new DataView(bytes).getUint32(0, true);
    const list = JSON.parse(new TextDecoder().decode(new Uint8Array(bytes, 4, length)));
    let at = 4 + length;
    const clips = {};
    for (const clip in list.sizes) clips[clip] = { bytes: bytes.slice(at, at += list.sizes[clip]), sound: null };
    packs[as] = { sounds: list.sounds, clips };
    for (const kind in loops) if (as === "court") quiet(kind);
    if (context) prepare();
  }
  const EARLY = /^(racket|bounce|net|step|squeak|stomp|slide|clay|man|woman|judge)/;
  async function decoded(name) {                       // what several courts have lies in a pack of its own
    const clip = [packs.court, packs.all, packs.shared].find(pack => pack && pack.clips[name]).clips[name];
    return clip.sound ||= context.decodeAudioData(clip.bytes).then(sound => { clip.bytes = null; return sound; });
  }
  async function prepare() {
    for (const pack of Object.values(packs)) for (const name in pack.sounds)
      if (EARLY.test(name)) for (const clip of pack.sounds[name].clips) await decoded(clip).catch(() => {});
  }
  const find = name => { if (packs.all) for (const pack of [packs.court, packs.all]) if (pack && pack.sounds[name]) return pack.sounds[name]; };
  function any_clip(sound, name) {                     // not the same one twice in a row
    const n = sound.clips.length, last = playing[name] ? playing[name].last : -1;
    let i = Math.floor(Math.random() * n);
    if (i === last && n > 1) i = (i + 1) % n;
    (playing[name] ||= {}).last = i;
    return decoded(sound.clips[i]);
  }
  function through(source, loud, side, to = all) {
    const gain = context.createGain(), pan = context.createStereoPanner();
    gain.gain.value = loud; pan.pan.value = side;
    source.connect(gain).connect(pan).connect(to);
    return gain;
  }
  const softly = (gain, loud, seconds) => gain.gain.setTargetAtTime(loud, context.currentTime, seconds);

  async function plays(name, loud, side) {
    const sound = context && context.state === "running" && find(name);
    if (!sound) return;
    const asked = context.currentTime, source = context.createBufferSource();
    source.buffer = await any_clip(sound, name);
    if (context.currentTime - asked > 0.3 && EARLY.test(name)) return;      // too late to belong to anything
    playing[name].gain = through(source, loud * sound.loud, side);
    source.start();
  }
  function fades(name) { if (playing[name] && playing[name].gain) softly(playing[name].gain, 0, 0.6); }

  async function goes_on(name, loud) {
    if (!context || context.state !== "running") return;
    if (loops[name]) { if (Math.abs(loops[name].loud - loud) > 0.01) { loops[name].loud = loud; if (loops[name].gain) softly(loops[name].gain, loud * loops[name].sound.loud, 0.5); } return; }
    const sound = find(name);
    if (!sound) return;
    const loop = loops[name] = { sound, loud, gain: null, source: context.createBufferSource() };
    loop.source.buffer = await any_clip(sound, name);
    if (loops[name] !== loop) return;
    loop.source.loop = true;
    loop.gain = through(loop.source, 0, 0);
    softly(loop.gain, loop.loud * sound.loud, 0.8);
    loop.source.start(0, Math.random() * loop.source.buffer.duration);
  }
  function quiet(name) { const loop = loops[name]; delete loops[name]; if (loop && loop.gain) { softly(loop.gain, 0, 0.2); loop.source.stop(context.currentTime + 1); } }

  // One after the other, each when the one before is over.
  let line = Promise.resolve(), turn = 0;
  function says(name, after) {
    if (!context || context.state !== "running" || !find(name)) return;
    const mine = turn, from = context.currentTime + after;
    line = line.then(async () => {
      const sound = find(name);
      if (mine !== turn || !sound) return;
      const source = context.createBufferSource();
      source.buffer = await any_clip(sound, name);
      const at = Math.max(from, spoken, context.currentTime);
      through(source, sound.loud, 0, voice);
      source.start(at);
      spoken = at + source.buffer.duration + 0.04;
    }).catch(() => {});
  }

  return {
    load, plays, goes_on, fades, says,
    // Browsers let a page be heard only after a key or a click.
    wakes() {
      if (!context) {
        context = new AudioContext({ latencyHint: "interactive" });
        all = context.createGain(); all.gain.value = loudness;
        voice = context.createGain(); voice.gain.value = 0.9; voice.connect(all);
        const limit = context.createDynamicsCompressor();
        limit.threshold.value = -8; limit.ratio.value = 6; limit.attack.value = 0.002; limit.release.value = 0.15;
        all.connect(limit).connect(context.destination);
        prepare();
      }
      if (context.state === "suspended" && loudness) context.resume();
    },
    loud(to) { loudness = to; if (all) softly(all, to, 0.05); },
    rests(yes) { if (context) yes ? context.suspend() : loudness && context.resume(); },
    forgets() { ++turn; spoken = 0; line = Promise.resolve(); for (const name in playing) fades(name); },
    state: () => ({ context: context && context.state, loops: Object.keys(loops), packs: Object.keys(packs) })
  };
})();
