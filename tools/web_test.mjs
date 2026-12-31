// Checks the web version: score server rules, then the real page in Chromium, from a
// button press in the game to a row on the shared board. Needs Playwright and Node 22.
// Run `make && python3 tools/make_site.py` first. Pictures go to build/shots/web-*.png.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdirSync, readFileSync } from "node:fs";
import { createServer } from "node:http";
import { createRequire } from "node:module";
import { extname, join, normalize } from "node:path";
import { DatabaseSync } from "node:sqlite";
import server from "../scores/src/index.js";
import { SCORES_URL } from "../web/config.js";

const { chromium, devices } = createRequire(import.meta.url)("playwright");
const SITE = "build/site";
const TYPES = { ".html": "text/html", ".js": "text/javascript", ".css": "text/css", ".json": "application/json",
  ".svg": "image/svg+xml", ".png": "image/png", ".wasm": "application/wasm" };
mkdirSync("build/shots", { recursive: true });

/** The few calls of Cloudflare's database that the server uses, on Node's own SQLite. */
function database() {
  const db = new DatabaseSync(":memory:");
  const prepare = (sql, args = []) => ({
    bind: (...a) => prepare(sql, a),
    all: async () => ({ results: db.prepare(sql).all(...args) }),
    run: async () => db.prepare(sql).run(...args),
  });
  return { prepare, batch: async (list) => { for (const s of list) await s.run(); } };
}
const env = { DB: database(), ADMIN_PASSWORD: "correct horse battery" };
const call = async (method, path, body, headers) => {
  const r = await server.fetch(new Request("http://x" + path, { method, headers, body: body && JSON.stringify(body) }), env);
  return { status: r.status, ...(await r.json()) };
};
const id = (n) => `00000000-0000-4000-8000-${String(n).padStart(12, "0")}`;
const send = (n, ...records) => call("POST", "/scores", { player: id(n), records });
const on = (boards, board) => boards.filter((r) => r.board === board).map((r) => `${r.name} ${r.value}`);

async function rules() {
  assert.deepEqual((await call("GET", "/scores")).boards, []);
  const season = (name, value, time = 9000) => ({ board: 2, name, value, time });
  await send(1, season("BRD", 900), season("BRD", 700));
  await send(2, season("CDP", 900), { board: 0, name: "CDP", value: 8000, time: 8000 });
  let r = await send(3, season("AAA", 900, 8000), { board: 0, name: "AAA", value: 7000, time: 7000 });
  assert.deepEqual(on(r.boards, 2), ["AAA 900", "BRD 900", "CDP 900"]);    // faster, then first; one row each
  assert.deepEqual(on(r.boards, 0), ["AAA 7000", "CDP 8000"]);
  r = await send(3, season("ZED", 900, 8000));                             // signed late: same record
  assert.deepEqual(on(r.boards, 2), ["ZED 900", "BRD 900", "CDP 900"]);
  r = await send(1, { board: 5, name: "BRD", value: 1300, time: 0 });
  r = await send(2, { board: 5, name: "CDP", value: 1200, time: 0 });
  assert.deepEqual(on(r.boards, 5), ["CDP 1200"]);                         // a track has one holder
  for (const bad of [season("abc", 5), season("<b>", 5), season("AAA", 99999), season("AAA", 1.5),
    { board: 5, name: "AAA", value: 10, time: 0 }, { board: 22, name: "AAA", value: 900, time: 0 },
    { board: 0, name: "AAA", value: 100, time: 100 }, null])
    assert.equal((await send(4, bad)).accepted, 0, JSON.stringify(bad));
  assert.equal((await call("POST", "/scores", { player: "me", records: [] })).status, 400);
  r = await send(5, season("FUK", 901));
  assert.equal(on(r.boards, 2)[0], "--- 901");
  // Removing entries needs the password, and one press can clear a whole player.
  const key = { Authorization: "Bearer correct horse battery" };
  assert.equal((await call("GET", "/admin/scores", null, { Authorization: "Bearer nope" })).status, 401);
  const rows = (await call("GET", "/admin/scores", null, key)).boards;
  const rude = rows.find((x) => x.name === "---"), cdp = rows.find((x) => x.name === "CDP");
  assert.equal((await call("DELETE", `/admin/scores/${rude.id}`)).status, 401);
  await call("DELETE", `/admin/scores/${rude.id}`, null, key);
  r = await call("DELETE", `/admin/scores/${cdp.id}/all`, null, key);
  assert(!r.boards.some((x) => ["---", "CDP"].includes(x.name)));
  assert.deepEqual(on(r.boards, 5), ["BRD 1300"]);                         // the next best steps up
  assert.equal((await server.fetch(new Request("http://x/admin/scores"), { DB: env.DB })).status, 503);
  console.log("PASS rules");
}

/** Serves the site with the score server beside it, or just as GitHub Pages will: in a folder, as built. */
function host(folder = "") {
  const http = createServer(async (req, res) => {
    let path = new URL(req.url, "http://x").pathname;
    if (!path.startsWith(`${folder}/`)) { res.writeHead(404).end(); return; }
    path = path.slice(folder.length);
    if (!folder && /^\/(scores|admin)/.test(path)) {
      if (host.down) { res.writeHead(500).end(); return; }
      const chunks = [];
      for await (const c of req) chunks.push(c);
      const r = await server.fetch(new Request("http://x" + path, { method: req.method,
        headers: { authorization: req.headers.authorization ?? "" }, body: chunks.length ? Buffer.concat(chunks) : undefined }), env);
      res.writeHead(r.status, Object.fromEntries(r.headers)).end(Buffer.from(await r.arrayBuffer()));
      return;
    }
    try {
      let data = readFileSync(join(SITE, normalize(path === "/" ? "/index.html" : path)));
      if (!folder && path === "/config.js") data = "export const SCORES_URL = location.origin;";
      res.writeHead(200, { "Content-Type": TYPES[extname(path) || ".html"] ?? "application/octet-stream" }).end(data);
    } catch { res.writeHead(404).end(); }
  });
  return new Promise((done) => http.listen(0, () => done({ url: `http://localhost:${http.address().port}${folder}/`, http })));
}

const picture = (page) => page.evaluate(() => document.getElementById("screen").toDataURL());
async function changes(page, act, what) {
  const before = await picture(page);
  await act();
  for (let i = 0; i < 40; i++) {
    await page.waitForTimeout(100);
    if (await picture(page) !== before) return;
  }
  assert.fail(`${what} did nothing`);
}
async function tap(page, code, wait = 350) {
  await page.keyboard.down(code);
  await page.waitForTimeout(90);
  await page.keyboard.up(code);
  await page.waitForTimeout(wait);
}

let url, browser;
const errors = [];
async function open(options, save, at = url) {
  const context = await browser.newContext(options);
  if (save) await context.addInitScript((s) => localStorage["torque-rivals:save"] ??= JSON.stringify(s), save);
  const p = await context.newPage();
  p.on("pageerror", (e) => errors.push(String(e)));
  p.on("requestfailed", (r) => {
    const why = r.failure()?.errorText;
    if (why !== "net::ERR_ABORTED") errors.push(`${r.url()} failed: ${why}`);      // reloading the page cancels what it was asking for
  });
  if (at !== url) {
    p.on("response", (r) => { if (r.status() >= 400) errors.push(`${r.url()} gave ${r.status()}`); });
    p.on("request", (r) => { if (!SCORES_URL && !/^(data|blob):/.test(r.url()) && !r.url().startsWith(at)) errors.push(`${r.url()} is outside the page's folder`); });
  }
  await p.goto(at);
  await p.waitForSelector("#rows tr, #empty:not([hidden])");
  return p;
}

async function records() {
  // A lost season one strike from the end: give up, sign, and the page sends the rest.
  const save = execFileSync("python3", ["-c", `
import base64, sys
sys.path.insert(0, "tools")
from gbtest import battery
print(base64.b64encode(battery(race=0, strikes=2, dares=6, damage=[0xD0, 7], score=[0x10, 14], cred=[0, 0],
      time=[0, 200, 0, 0], name=[0] * 3)).decode())`]).toString().trim();
  const p = await open({ viewport: { width: 1280, height: 900 }, deviceScaleFactor: 2 }, save);
  for (const [width, height] of [[1280, 900], [1280, 650], [720, 760]]) {      // no scrolling to find the controls
    await p.setViewportSize({ width, height });
    await p.waitForTimeout(200);
    for (const part of ["#glass", "#keys"]) {
      const box = await p.locator(part).boundingBox();
      assert(box.y >= 0 && box.y + box.height <= height, `${part} is cut off at ${width}x${height}`);
    }
  }
  await p.setViewportSize({ width: 1280, height: 900 });
  await p.waitForTimeout(200);
  await p.screenshot({ path: "build/shots/web-start.png" });
  await p.click("#play");
  await p.waitForSelector("#play", { state: "hidden" });
  await p.waitForTimeout(3500);
  await changes(p, () => tap(p, "KeyX"), "X");
  await p.waitForTimeout(1500);
  await tap(p, "KeyX", 1500);                 // track screen, rivals screen, the grid
  await tap(p, "KeyX", 6000);
  await p.screenshot({ path: "build/shots/web-race.png" });
  await tap(p, "Enter", 800);                 // pause, leave, yes
  await tap(p, "KeyC", 800);
  await tap(p, "ArrowDown", 400);
  host.down = true;                           // the server is away while the season ends
  await tap(p, "KeyX", 1500);
  const signature = () => p.evaluate(() => atob(JSON.parse(localStorage["torque-rivals:save"])).slice(0x1003, 0x1006));
  for (let i = 0; i < 25 && await signature() === "AAA"; i++) {
    await tap(p, "ArrowUp", 150);             // on the initials this makes the first letter B
    await tap(p, "KeyX", 900);
  }
  const name = await signature();
  assert.notEqual(name, "AAA", "the season never reached the initials");
  assert(!(await call("GET", "/scores")).boards.some((r) => r.name === name));
  host.down = false;
  for (let i = 0; i < 6; i++) await tap(p, "KeyX", 900);
  let mine = [];
  for (let i = 0; i < 45 && mine.length < 3; i++) {
    await p.waitForTimeout(1000);
    mine = (await call("GET", "/admin/scores", null, { Authorization: `Bearer ${env.ADMIN_PASSWORD}` })).boards
      .filter((r) => r.board && r.board < 4 && r.name === name);
  }
  assert.deepEqual(mine.map((r) => [r.board, r.value]), [[1, 6], [2, 2000], [3, 3600]]);
  const all = (await call("GET", "/scores")).boards;
  assert(!all.some((r) => ["ZER", "SAB", "RAZ"].includes(r.name)), "a rival's made-up score went online");
  await p.click("#tabs button:nth-child(2)");
  await p.waitForSelector("#rows .mine");
  await p.screenshot({ path: "build/shots/web-board.png" });
  await p.reload();                           // the save and the row are still there
  await p.click("#tabs button:nth-child(2)");
  await p.waitForSelector("#rows .mine");
  console.log("PASS records: a season played with the keyboard reached the shared board as", name);
}

async function controller() {
  // A made-up controller, in the standard layout and as an unrecognised one with a dial.
  const c = await open({ viewport: { width: 1280, height: 900 } });
  await c.evaluate(() => {
    window.pad = { id: "Test pad", connected: true, mapping: "standard", axes: [0, 0, 0, 0],
      buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0 })) };
    navigator.getGamepads = () => [window.pad];
  });
  await c.waitForFunction(() => document.getElementById("pad-status").textContent === "Found: Test pad");    // before Play
  await c.click("#play");
  await c.waitForTimeout(4500);
  assert(await c.isVisible("#pad-found"));
  const push = (axis, v) => c.evaluate(async ([axis, v]) => {
    const rest = window.pad.axes[axis];
    window.pad.axes[axis] = v;
    await new Promise((r) => setTimeout(r, 120));
    window.pad.axes[axis] = rest;
  }, [axis, v]);
  await changes(c, () => push(1, 1), "the left stick");
  await c.evaluate(() => { window.pad.mapping = ""; window.pad.axes = [0, 0, 0, 0, 0, 0, 0, 0, 0, 1.28]; });
  await changes(c, () => push(9, -1), "the D-pad dial");
  await changes(c, () => c.evaluate(async () => {
    window.pad.buttons[0].pressed = true;
    await new Promise((r) => setTimeout(r, 120));
    window.pad.buttons[0].pressed = false;
  }), "the A button");
  // An 8BitDo the browser doesn't know, then the player's own choice of buttons.
  const button = (i) => c.evaluate(async (i) => {
    window.pad.buttons[i].pressed = true;
    await new Promise((r) => setTimeout(r, 120));
    window.pad.buttons[i].pressed = false;
    await new Promise((r) => setTimeout(r, 120));
  }, i);
  await c.evaluate(() => { window.pad.id = "8BitDo Pro 2 (Vendor: 2dc8 Product: 6006)"; window.pad.axes[9] = 0; });
  await c.waitForTimeout(500);
  const read = (own) => c.evaluate(async (own) => {
    const { readPad } = await import("./controls.js");
    return window.pad.buttons.map((_, i) => {
      const buttons = window.pad.buttons.map((_, j) => ({ pressed: i === j, value: 0 }));
      return [...readPad({ ...window.pad, buttons }, own)].join();
    });
  }, own);
  const usual = await read();
  assert.deepEqual([0, 1, 10, 11, 5].map((i) => usual[i]), ["B", "A", "select", "start", ""]);    // and no stuck D-pad
  await c.click("#set-pad");
  await c.waitForTimeout(300);
  const words = () => c.evaluate(() =>          // the car turns on this screen; the text beside it stays
    document.getElementById("screen").getContext("2d").getImageData(88, 0, 72, 144).data.join());
  const still = await words();
  for (const i of [4, 5, 5, 2, 3]) await button(i);                          // a repeat is not taken twice
  assert(await words() === still, "choosing buttons also played the game");
  const own = await c.evaluate(() => JSON.parse(localStorage["torque-rivals:buttons"]));
  assert.deepEqual(own[await c.evaluate(() => window.pad.id)], { 4: "A", 5: "B", 2: "start", 3: "select" });
  await changes(c, () => button(4), "the chosen A button");
  console.log("PASS controller");
}

async function phone() {
  const m = await open(devices["iPhone 13"]);
  assert.equal(await m.evaluate(() => document.documentElement.scrollWidth - innerWidth), 0, "the page scrolls sideways");
  await m.tap("#play");
  await m.waitForTimeout(4500);
  await m.screenshot({ path: "build/shots/web-phone.png" });
  const a = await m.locator('[data-pad="A"]').boundingBox();
  await changes(m, async () => {
    const cdp = await m.context().newCDPSession(m);
    const at = [{ x: a.x + a.width / 2, y: a.y + a.height / 2 }];
    await cdp.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: at });
    await m.waitForTimeout(150);
    await cdp.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
  }, "the touch A button");
  const l = await open({ ...devices["iPhone 13 landscape"] });
  await l.tap("#play");
  await l.waitForTimeout(4000);
  await l.evaluate(() => { document.getElementById("deck").requestFullscreen = () => Promise.reject(); });
  await l.tap("#big");
  await l.waitForTimeout(500);
  await l.screenshot({ path: "build/shots/web-phone-wide.png" });
  console.log("PASS phone");
}

async function published() {
  // The page as GitHub Pages serves it: in the repo's folder, with web/config.js untouched.
  const pages = await host("/Torque-Rivals-GBC");
  try {
    for (const [name, options] of [["laptop", { viewport: { width: 1366, height: 768 } }], ["android", devices["Pixel 7"]]]) {
      const p = await open(options, null, pages.url);
      assert.equal(await p.evaluate(() => document.documentElement.scrollWidth - innerWidth), 0, `${name}: scrolls sideways`);
      await p.click("#play");
      await p.waitForSelector("#play", { state: "hidden" });
      await p.waitForTimeout(3500);
      const press = async () => {
        if (name === "laptop") return tap(p, "KeyX");
        const a = await p.locator('[data-pad="A"]').boundingBox();
        const cdp = await p.context().newCDPSession(p);
        await cdp.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x: a.x + a.width / 2, y: a.y + a.height / 2 }] });
        await p.waitForTimeout(120);
        await cdp.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
      };
      await changes(p, press, `${name}: A`);
      await p.waitForTimeout(1500);
      for (const wait of [1500, 6000]) { await press(); await p.waitForTimeout(wait); }
      await p.screenshot({ path: `build/shots/web-published-${name}.png`, fullPage: true });
      if (!SCORES_URL) {
        for (let i = 1; i <= 6; i++) {
          await p.click(`#tabs button:nth-child(${i})`);
          const words = await p.evaluate(() => document.body.innerText);
          assert(!/shared|everyone who plays|sends|be sent/i.test(words), `${name}: the page promises a shared leaderboard`);
        }
      }
    }
  } finally { pages.http.close(); }
  console.log("PASS published");
}

const wanted = process.argv.slice(2);
const want = (test) => !wanted.length || wanted.includes(test.name);
if (want(rules)) await rules();
const pages = [records, controller, phone, published].filter(want);
if (pages.length) {
  const site = await host();
  url = site.url;
  browser = await chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
  try { await Promise.all(pages.map((test) => test())); } finally { await browser.close(); site.http.close(); }
  assert.deepEqual(errors, []);
}
