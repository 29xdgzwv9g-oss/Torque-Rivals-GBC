// Keyboard, controller and touch, all pressing the same eight buttons.
// A button is down while any one of them holds it.
const BUTTONS = ["up", "down", "left", "right", "A", "B", "start", "select"];
const KEYS = {
  ArrowUp: "up", ArrowDown: "down", ArrowLeft: "left", ArrowRight: "right",
  KeyW: "up", KeyS: "down", KeyA: "left", KeyD: "right",
  KeyX: "A", KeyK: "A", Space: "A",
  KeyZ: "B", KeyJ: "B",
  Enter: "start", KeyC: "select", Backspace: "select",
};
// Browsers number the buttons of common controllers the same way: 0 is the
// bottom face button, 7 the right trigger, 12-15 the D-pad.
const PAD = { 0: "A", 7: "A", 1: "B", 2: "B", 5: "B", 6: "B", 8: "select", 9: "start",
  12: "up", 13: "down", 14: "left", 15: "right" };
const STEER = 0.35, PUSH = 0.7;     // turbo and traps sit on up and down: ask for a firm push

function stick(x, y, held) {
  if (x < -STEER) held.add("left");
  if (x > STEER) held.add("right");
  if (Math.abs(y) > PUSH && Math.abs(y) > Math.abs(x)) held.add(y < 0 ? "up" : "down");
}

export function readPad(pad) {
  const held = new Set();
  pad.buttons.forEach((b, i) => { if (PAD[i] && (b.pressed || b.value > 0.4)) held.add(PAD[i]); });
  stick(pad.axes[0] || 0, pad.axes[1] || 0, held);
  // An unrecognised controller often reports its D-pad as one dial with eight stops.
  if (pad.mapping !== "standard" && pad.axes.length > 9 && Math.abs(pad.axes[9]) <= 1.01) {
    const turn = (Math.round((pad.axes[9] + 1) * 3.5) * Math.PI) / 4;
    stick(Math.sin(turn), -Math.cos(turn), held);
  }
  return held;
}

export class Controls {
  constructor(press) {
    this.press = press;
    this.down = {};
    this.keys = new Set();
    this.touch = new Map();
    this.active = () => false;
    addEventListener("keydown", (e) => this.key(e, true));
    addEventListener("keyup", (e) => this.key(e, false));
    addEventListener("blur", () => { this.keys.clear(); this.touch.clear(); });
  }

  key(e, down) {
    const button = KEYS[e.code];
    if (!button) return;
    if (!down) { this.keys.delete(e.code); return; }
    if (!this.active() || e.ctrlKey || e.metaKey || e.altKey) return;
    // Enter and Space still work on a page button reached with Tab.
    if (e.target.closest?.("button, a") && (e.code === "Enter" || e.code === "Space")) return;
    e.preventDefault();
    this.keys.add(e.code);
  }

  /** The on-screen pad. The D-pad follows a sliding thumb. */
  bindTouch(root) {
    for (const el of root.querySelectorAll("[data-pad]")) {
      const move = (e) => {
        const held = new Set();
        if (el.dataset.pad === "dpad") {
          const r = el.getBoundingClientRect();
          stick(((e.clientX - r.left) / r.width) * 2 - 1, (((e.clientY - r.top) / r.height) * 2 - 1) * 1.4, held);
        } else held.add(el.dataset.pad);
        this.touch.set(e.pointerId, held);
        el.dataset.held = [...held].join(" ");
      };
      const end = (e) => { this.touch.delete(e.pointerId); el.dataset.held = ""; };
      el.addEventListener("pointerdown", (e) => { e.preventDefault(); el.setPointerCapture?.(e.pointerId); move(e); });
      el.addEventListener("pointermove", (e) => { if (this.touch.has(e.pointerId)) move(e); });
      for (const type of ["pointerup", "pointercancel", "lostpointercapture"]) el.addEventListener(type, end);
      el.addEventListener("contextmenu", (e) => e.preventDefault());
    }
  }

  /** Call once per drawn frame: browsers only report controllers when asked. */
  poll() {
    let held = new Set([...this.keys].map((code) => KEYS[code]));
    for (const set of this.touch.values()) for (const b of set) held.add(b);
    this.pad = null;
    let pads = [];
    try { pads = navigator.getGamepads?.() ?? []; } catch { /* not allowed inside some frames */ }
    for (const pad of pads) {
      if (!pad?.connected) continue;
      this.pad = pad.id;
      if (document.hasFocus()) for (const b of readPad(pad)) held.add(b);
    }
    for (const b of BUTTONS) {
      // Opposite directions at once cannot happen on a real D-pad.
      const on = held.has(b) && !(b === "right" && held.has("left")) && !(b === "down" && held.has("up"));
      if (on !== !!this.down[b]) this.press(b, (this.down[b] = on));
    }
  }
}
