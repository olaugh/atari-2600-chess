"use strict";
(async () => {
  const $ = id => document.getElementById(id);
  const canvas = $("screen"), ctx = canvas.getContext("2d"), say = $("say"), secs = $("secs");
  // Stella's joypad buttons: the switches are on it too
  const BIT = { FIRE: 0, SELECT: 2, RESET: 3, UP: 4, DOWN: 5, LEFT: 6, RIGHT: 7, DIFF_A: 10, DIFF_B: 12 };
  // the cartridge's variables, from the start of the 128 bytes
  const SIDE = 0x40, FRAME = 0x54, HUMAN = 0x56, MESSAGE = 0x59;

  let core, rom;
  try {
    const [m, data] = await Promise.all([createStella({ print() {}, printErr() {} }),
      fetch("atari-2600-chess.df?v=2").then(r => { if (!r.ok) throw new Error("HTTP " + r.status); return r.arrayBuffer(); })]);
    core = m; rom = new Uint8Array(data);
    const p = core._malloc(rom.length);
    core.HEAPU8.set(rom, p);
    if (!core._web_load(p, rom.length)) throw new Error("the emulator refused the cartridge");
  } catch (e) {
    say.textContent = "The game did not load (" + (e.message || e) + "). Try reloading the page.";
    return;
  }
  for (const el of document.querySelectorAll(".switches button")) el.disabled = false;
  const ram = a => core.HEAPU8[core._web_ram() + a];

  // Each input (a key, a finger, a gamepad) holds buttons down by itself; a button is up when none holds it.
  // The changes reach the Atari in order and three frames apart, so that it sees even the quickest taps.
  const held = {}, queue = [];
  let down = 0, wait = 0;
  const hold = (b, by, on) => {
    const s = (held[b] ??= new Set()), before = s.size;
    if (on) s.add(by); else s.delete(by);
    if (!before !== !s.size) queue.push([BIT[b], !!s.size]);
  };
  const tap = b => { hold(b, "tap", true); hold(b, "tap", false); };
  const releaseAll = () => { for (const b in held) for (const by of [...held[b]]) hold(b, by, false); };

  let steady = 0, lastFrame = -1, thinking = false, thought = 0, strong = false, fast = false;
  const frame = () => {
    if (wait) wait--;
    else if (queue.length) { const [bit, on] = queue.shift(); down = on ? down | 1 << bit : down & ~(1 << bit); wait = 2; }
    core._web_frame(down);
    // The cartridge counts the pictures it draws. While it thinks, the search uses that byte for other things:
    // a count that goes up by one, picture after picture, means that the board is on the screen.
    const f = ram(FRAME);
    steady = f === (lastFrame + 1 & 255) ? steady + 1 : 0;
    lastFrame = f;
    thinking = steady < 5;
    thought = thinking ? thought + 1 : 0;
  };

  const difficulty = a => {
    strong = a;
    tap(a ? "DIFF_A" : "DIFF_B");
    $("diffA").setAttribute("aria-pressed", a);
    $("diffB").setAttribute("aria-pressed", !a);
  };
  const select = () => { if (!thinking) tap("SELECT"); };
  const reset = () => {
    if (!thinking) return tap("RESET");
    // while it thinks, the Atari does not look at Reset: switch it off and on instead
    queue.length = 0; down = 0; wait = 0;
    core._web_power();
    difficulty(strong);
  };
  const setFast = on => { fast = on; $("fast").setAttribute("aria-pressed", on); $("fast").textContent = on ? "On" : "Off"; };
  $("diffA").onclick = () => difficulty(true);
  $("diffB").onclick = () => difficulty(false);
  $("select").onclick = select;
  $("reset").onclick = reset;
  $("fast").onclick = () => setFast(!fast);

  const KEYS = { ArrowUp: "UP", ArrowDown: "DOWN", ArrowLeft: "LEFT", ArrowRight: "RIGHT", Space: "FIRE" };
  const ACTIONS = { KeyS: select, KeyR: reset, KeyD: () => difficulty(!strong), KeyF: () => setFast(!fast) };
  addEventListener("keydown", e => {
    if (e.ctrlKey || e.metaKey || e.altKey) return;
    const b = KEYS[e.code], act = ACTIONS[e.code];
    if (!b && !act) return;
    if (e.code === "Space" && e.target.closest("a, button") && e.target.matches(":focus-visible")) return; // Space presses the focused button
    e.preventDefault();
    if (e.repeat) return;
    if (b) hold(b, e.code, true); else act();
  });
  addEventListener("keyup", e => { if (KEYS[e.code]) hold(KEYS[e.code], e.code, false); });
  addEventListener("blur", releaseAll);
  // after a click on a switch, the keyboard goes back to the game
  for (const el of document.querySelectorAll(".switches button")) el.addEventListener("pointerup", () => setTimeout(() => el.blur()));

  for (const el of document.querySelectorAll("#pad button")) {
    const set = on => { hold(el.dataset.b, "touch", on); el.classList.toggle("on", on); };
    el.addEventListener("pointerdown", e => { e.preventDefault(); el.setPointerCapture(e.pointerId); set(true); });
    for (const t of ["pointerup", "pointercancel", "lostpointercapture"]) el.addEventListener(t, () => set(false));
    el.addEventListener("contextmenu", e => e.preventDefault());
  }

  const padDown = {};
  const gamepads = () => {
    for (const g of navigator.getGamepads?.() ?? []) {
      if (!g) continue;
      const pressed = i => !!g.buttons[i]?.pressed, axis = (n, s) => { const v = (g.axes[n] ?? 0) * s; return v > 0.5 && v <= 1.01; };
      const std = g.mapping === "standard", by = "pad" + g.index;
      hold("LEFT", by, axis(0, -1) || std && pressed(14)); hold("RIGHT", by, axis(0, 1) || std && pressed(15));
      hold("UP", by, axis(1, -1) || std && pressed(12)); hold("DOWN", by, axis(1, 1) || std && pressed(13));
      hold("FIRE", by, pressed(0) || pressed(1) || pressed(2) || pressed(3));
      for (const [i, act] of [[8, select], [9, reset]]) {
        if (pressed(i) && !padDown[by + i]) act();
        padDown[by + i] = pressed(i);
      }
    }
  };
  addEventListener("gamepaddisconnected", e => { for (const b in BIT) hold(b, "pad" + e.gamepad.index, false); });

  // only the part of the TV picture with the board and the messages: around it, a real TV shows an empty border
  const LEFT = 30, TOP = 22;
  let image;
  const draw = () => {
    const w = core._web_width(), h = core._web_height();
    if (!w || !h) return;
    if (!image || image.width !== w || image.height !== h) image = ctx.createImageData(w, h);
    const p = core._web_pixels();
    image.data.set(core.HEAPU8.subarray(p, p + w * h * 4));
    ctx.putImageData(image, -LEFT, -TOP);
  };
  const THINKING = "The Atari is thinking…";
  const report = () => {
    if (thinking) {
      if (thought > 10 && say.textContent !== THINKING) say.textContent = THINKING;
      const t = thought > 10 ? " " + Math.floor(thought / 60) + " s" : "";
      if (secs.textContent !== t) secs.textContent = t;
      $("select").disabled = true;
      return;
    }
    const m = ram(MESSAGE), end = m & 7, over = end >= 3, mine = !((ram(SIDE) ^ ram(HUMAN)) & 0x40);
    const text = end === 3 ? (mine ? "Checkmate. The Atari wins." : "Checkmate. You win!")
      : over ? "Stalemate: a draw."
      : m & 0x40 ? "That move is not legal. Try another."
      : (end === 1 ? "Check! " : "") + "Your move: you are " + (ram(HUMAN) & 0x40 ? "Black." : "White.");
    if (say.textContent !== text) say.textContent = text;
    if (secs.textContent) secs.textContent = "";
    $("select").disabled = over;
  };

  // The Atari draws 60 pictures a second, whatever the display does; after a pause it does not catch up.
  const MS = 1000 / 59.92;
  let last = performance.now(), owed = 0;
  const loop = now => {
    requestAnimationFrame(loop);
    owed = Math.min(owed + now - last, 100);
    last = now;
    gamepads();
    let ran = false;
    for (; owed >= MS; owed -= MS) { frame(); ran = true; }
    if (fast) for (const end = performance.now() + 11; thinking && performance.now() < end; ran = true) frame();
    if (ran) { draw(); report(); }
  };
  requestAnimationFrame(loop);
  window.atari = { core, ram, state: () => ({ thinking, thought, down, strong, fast }) };
})();
