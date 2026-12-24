import { SCORES_URL } from "./config.js";
import { Emulator } from "./emulator.js";
import { Controls } from "./controls.js";
import { Online } from "./online.js";
import { SEASON, TRACKS, readBoards, key, show } from "./boards.js";

const $ = (id) => document.getElementById(id);
const PREFIX = "torque-rivals:";
const store = {
  get(name) { try { return JSON.parse(localStorage.getItem(PREFIX + name)); } catch { return null; } },
  set(name, value) { try { localStorage.setItem(PREFIX + name, JSON.stringify(value)); return true; } catch { return false; } },
};

const TABS = [
  { title: "Fastest season", rule: "Beat Zero to get on" },
  { title: "Most dares won", short: "Dares", rule: "Ties go to the faster season" },
  { title: "Most damage", short: "Damage", rule: "Dealt in one season" },
  { title: "Most Cred", short: "Cred", rule: "Earned in one season" },
  { title: "Fastest laps", short: "Laps", rule: "One holder per track. Any car, any season" },
  { title: "Laps, reversed", short: "Reversed", rule: "The same tracks, driven backwards" },
];

const game = await (await fetch("game.json")).json();      // track names and the rivals' scores
const online = new Online(SCORES_URL, store, game.rivals.map(key));
const isRival = new Set(game.rivals.map(key));
let emulator, tab = 0, shared = null, offline = false, saved = readSave(), local;

function fromText(base64) { return Uint8Array.from(atob(base64), (c) => c.charCodeAt(0)); }
function readSave() {
  try { return fromText(store.get("save")); } catch { return null; }
}

/* ------------------------------------------------------------ leaderboard */
const el = (tag, text, cls) => {
  const e = document.createElement(tag);
  if (text != null) e.textContent = text;
  if (cls) e.className = cls;
  return e;
};

function draw() {
  const t = TABS[tab], laps = tab >= SEASON.length, source = shared ?? local;
  $("board-title").textContent = t.title;
  $("board-rule").textContent = t.rule;
  for (const b of $("tabs").children) b.setAttribute("aria-pressed", b.value === String(tab));
  const rows = [];
  if (laps) {
    for (let i = 0; i < TRACKS; i++) {
      const board = SEASON.length + (tab - SEASON.length) * TRACKS + i;
      rows.push([game.tracks[i], source.find((r) => r.board === board), "track"]);
    }
  } else source.filter((r) => r.board === tab).forEach((r, i) => rows.push([i + 1, r, "place"]));
  $("rows").replaceChildren(...rows.map(([label, r, cls]) => {
    const tr = el("tr");
    if (r && online.isMine(r)) tr.className = "mine";
    else if (r && !shared && isRival.has(key(r))) tr.className = "rival";
    tr.append(el("td", label, cls), el("td", r?.name ?? "---", "name"), el("td", r ? show(r.board, r.value) : "", "value"));
    return tr;
  }));
  $("empty").hidden = rows.length > 0;
  if (!rows.length) {
    const last = local.filter((r) => r.board === tab).at(-1);
    $("empty").textContent = `Nobody yet. Beat ${last.name}'s ${show(tab, last.value)} in the game and you're on.`;
  }
  $("board-note").textContent = shared ? "Everyone who plays here is on the same boards."
    : offline ? "Can't reach the shared boards. These are yours, and new records will be sent later."
    : "Records in this browser. The rivals hold them until you beat them.";
}

function got(boards) {
  if (boards) { shared = boards; offline = false; draw(); }
}
function lost() { offline = !shared; draw(); }
const refresh = () => SCORES_URL && online.ask().then(got, lost);

function readLocal(fresh) {
  const records = saved && readBoards(saved);
  local = records ?? game.rivals;
  if (records) online.watch(records, fresh);
}

$("tabs").append(...TABS.map((t, i) => {
  const b = el("button", t.short ?? "Season");
  b.value = i;
  b.type = "button";
  b.onclick = () => { tab = i; draw(); };
  return b;
}));
$("privacy").hidden = !SCORES_URL;
readLocal(false);
draw();
refresh();
online.flush().then(got, lost);
setInterval(() => { if (!document.hidden) refresh(); }, 60000);

/* ------------------------------------------------------------ the game */
const controls = new Controls((button, down) => emulator?.press(button, down));
controls.active = () => emulator?.running;
controls.bindTouch($("pad"));
let dirty = false, muted = store.get("muted") === true;

function keep() {
  if (!dirty) return;
  dirty = false;
  saved = emulator.ram();
  $("no-save").hidden = store.set("save", btoa(String.fromCharCode(...saved)));
  readLocal(true);
  if (!shared) draw();
}

async function play() {
  $("play").disabled = true;
  $("play-label").textContent = "Loading";
  try {
    const [module, rom] = await Promise.all([
      globalThis.Binjgb({ locateFile: (file) => `binjgb/${file}` }),
      fetch("rom.json").then((r) => { if (!r.ok) throw new Error(r.status); return r.json(); }).then((d) => fromText(d.rom)),
    ]);
    emulator = new Emulator(module, rom, $("screen"), saved, () => { dirty = true; });
  } catch (error) {
    console.error(error);
    $("play").disabled = false;
    $("play-label").textContent = "That didn't load. Try again";
    return;
  }
  emulator.muted = muted;
  $("play").hidden = true;
  $("screen").focus({ preventScroll: true });
  emulator.start();
  (function poll() {
    controls.poll();
    $("pad-found").hidden = !controls.pad;
    requestAnimationFrame(poll);
  })();
  setInterval(() => { keep(); online.flush().then(got, lost); }, 1000);
}
$("play").onclick = play;

document.addEventListener("visibilitychange", () => {
  if (!emulator) return;
  if (document.hidden) { keep(); emulator.stop(); online.flush(true).catch(() => {}); }
  else emulator.start();
});
addEventListener("pagehide", () => { if (emulator) keep(); });

/* ------------------------------------------------------------ the housing */
function setMuted(off) {
  muted = off;
  $("sound").textContent = off ? "Sound off" : "Sound on";
  $("sound").setAttribute("aria-pressed", !off);
  if (emulator) emulator.muted = off;
  store.set("muted", off);
}
$("sound").onclick = () => setMuted(!muted);
setMuted(muted);

// Whole-number scaling keeps every pixel the same size.
function fit() {
  const box = $("glass").getBoundingClientRect(), dpr = devicePixelRatio || 1;
  const big = document.body.classList.contains("big");
  const room = Math.min(box.width / 160, (big ? box.height : innerHeight * 0.78) / 144);
  const scale = Math.max(1, Math.floor(room * dpr)) / dpr;
  $("screen").style.width = `${160 * scale}px`;
  $("screen").style.height = `${144 * scale}px`;
}
async function setBig(on) {
  document.body.classList.toggle("big", on);
  $("big").textContent = on ? "Leave full screen" : "Full screen";
  try {                             // iPhones refuse this; filling the page still works there
    if (on) await $("deck").requestFullscreen?.();
    else if (document.fullscreenElement) await document.exitFullscreen();
  } catch { /* the page view is enough */ }
  fit();
}
$("big").onclick = () => setBig(!document.body.classList.contains("big"));
document.addEventListener("fullscreenchange", () => { if (!document.fullscreenElement) setBig(false); });
new ResizeObserver(fit).observe($("glass"));
addEventListener("resize", fit);
fit();
