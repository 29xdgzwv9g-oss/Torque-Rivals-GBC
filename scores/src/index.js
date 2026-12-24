// The shared leaderboard: one small table, and a page to remove entries.
import ADMIN_PAGE from "./admin.js";

const SEASON_BOARDS = 4, BOARDS = SEASON_BOARDS + 18;   // the numbering of web/boards.js
const TIME = 0;
const SHOWN = 10;                   // rows per season board; a track shows its holder
const KEPT = 1000;                  // rows stored per board, so nobody can fill the database
const FRESH = 10000;                // ms one copy of the boards may be served again
const MIN_PASSWORD = 12;

// What a real game can produce, lowest and highest. It stops silly scores, not a determined cheat.
const LIMITS = [[3000, 65534], [1, 8], [1, 20000], [1, 60000]];
const LAP_LIMITS = [480, 36000];    // 8 seconds to 10 minutes, in frames
const NAME = /^[A-Z0-9.!-]{3}$/;
const RUDE = new Set(("ASS FAG FUC FUK FUX FCK KKK NIG NGR CUM DIK DIC COK COC CNT KUM TIT SEX JIZ " +
  "NAZ WTF FKU PUS VAG RAP SLT HOE PIS POO SHT").split(" "));

const CORS = { "Access-Control-Allow-Origin": "*", "Access-Control-Allow-Headers": "Content-Type" };
const json = (data, status = 200) => Response.json(data, { status, headers: CORS });

let ready = false, copy = null, copyUntil = 0;

async function prepare(db) {
  if (ready) return;
  await db.batch([
    // `rank` sorts every board the same way: the lowest is the best.
    db.prepare(`CREATE TABLE IF NOT EXISTS scores (
      id INTEGER PRIMARY KEY AUTOINCREMENT, board INTEGER NOT NULL, rank INTEGER NOT NULL,
      time INTEGER NOT NULL, name TEXT NOT NULL, player TEXT NOT NULL,
      at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, UNIQUE (player, board, rank, time))`),
    db.prepare("CREATE INDEX IF NOT EXISTS best ON scores (board, rank, time, id)"),
  ]);
  ready = true;
}

const lowIsBest = (board) => board === TIME || board >= SEASON_BOARDS;

/** The best score of each player's initials, best first. Whoever was first wins a tie. */
async function top(db) {
  const { results } = await db.prepare(`
    SELECT id, board, name, rank, time, at FROM (
      SELECT *, ROW_NUMBER() OVER (PARTITION BY board ORDER BY rank, time, id) AS place FROM (
        SELECT *, ROW_NUMBER() OVER (PARTITION BY board, player, name ORDER BY rank, time, id) AS own FROM scores
      ) WHERE own = 1
    ) WHERE place <= CASE WHEN board < ${SEASON_BOARDS} THEN ${SHOWN} ELSE 1 END ORDER BY board, place`).all();
  return results.map((r) => ({ id: r.id, board: r.board, name: r.name, value: Math.abs(r.rank), time: r.time, at: r.at }));
}

const publicBoards = (rows) => rows.map(({ board, name, value, time }) => ({ board, name, value, time }));

export function valid(r) {
  if (!r || !Number.isInteger(r.board) || r.board < 0 || r.board >= BOARDS) return false;
  if (!Number.isInteger(r.value) || !Number.isInteger(r.time) || !NAME.test(r.name)) return false;
  const lap = r.board >= SEASON_BOARDS;
  const [low, high] = lap ? LAP_LIMITS : LIMITS[r.board];
  if (r.value < low || r.value > high || r.time < 0 || r.time > 65535) return false;
  return r.board === TIME ? r.time === r.value : lap ? r.time === 0 : true;
}

async function submit(request, db) {
  const text = await request.text();
  let body;
  try { body = JSON.parse(text.length < 8000 ? text : ""); } catch { return json({ error: "bad request" }, 400); }
  const { player, records } = body ?? {};
  if (typeof player !== "string" || !/^[0-9a-f-]{36}$/.test(player) || !Array.isArray(records) || records.length > 40)
    return json({ error: "bad request" }, 400);
  const good = records.filter(valid);
  if (good.length) {
    // Sending a record again only changes its initials: that is how a late signature gets here.
    const add = db.prepare(`INSERT INTO scores (board, rank, time, name, player) VALUES (?, ?, ?, ?, ?)
      ON CONFLICT (player, board, rank, time) DO UPDATE SET name = excluded.name`);
    const trim = db.prepare(`DELETE FROM scores WHERE id IN
      (SELECT id FROM scores WHERE board = ? ORDER BY rank, time, id LIMIT -1 OFFSET ${KEPT})`);
    await db.batch([
      ...good.map((r) => add.bind(r.board, lowIsBest(r.board) ? r.value : -r.value, r.time,
        RUDE.has(r.name) ? "---" : r.name, player)),
      ...[...new Set(good.map((r) => r.board))].map((b) => trim.bind(b)),
    ]);
  }
  copy = null;
  return json({ boards: publicBoards(await top(db)), accepted: good.length });
}

async function allowed(request, env) {
  const hash = (s) => crypto.subtle.digest("SHA-256", new TextEncoder().encode(s));
  const [a, b] = await Promise.all([hash(request.headers.get("Authorization") ?? ""), hash(`Bearer ${env.ADMIN_PASSWORD}`)]);
  const x = new Uint8Array(a), y = new Uint8Array(b);
  return x.reduce((diff, v, i) => diff | (v ^ y[i]), 0) === 0;
}

async function admin(request, env, path) {
  if ((env.ADMIN_PASSWORD ?? "").length < MIN_PASSWORD)
    return json({ error: `Set ADMIN_PASSWORD to at least ${MIN_PASSWORD} characters in Cloudflare first.` }, 503);
  if (!(await allowed(request, env))) return json({ error: "Wrong password." }, 401);
  if (request.method === "GET") return json({ boards: await top(env.DB) });
  const [, , , id, all] = path.split("/");
  if (request.method !== "DELETE" || !/^\d+$/.test(id ?? "")) return json({ error: "not found" }, 404);
  // "all" removes everything that browser ever sent.
  await env.DB.prepare(all === "all" ? "DELETE FROM scores WHERE player = (SELECT player FROM scores WHERE id = ?)"
    : "DELETE FROM scores WHERE id = ?").bind(Number(id)).run();
  copy = null;
  return json({ boards: await top(env.DB) });
}

export default {
  async fetch(request, env) {
    const path = new URL(request.url).pathname;
    if (request.method === "OPTIONS") return new Response(null, { headers: CORS });
    if (path === "/admin") return new Response(ADMIN_PAGE, {
      headers: { "Content-Type": "text/html; charset=utf-8", "X-Frame-Options": "DENY" } });
    try {
      if (path === "/scores" && request.method === "GET") {
        if (!copy || Date.now() > copyUntil) {
          await prepare(env.DB);
          copy = publicBoards(await top(env.DB));
          copyUntil = Date.now() + FRESH;
        }
        return json({ boards: copy });
      }
      if (path === "/scores" && request.method === "POST") { await prepare(env.DB); return await submit(request, env.DB); }
      if (path.startsWith("/admin/scores")) { await prepare(env.DB); return await admin(request, env, path); }
    } catch (error) {
      console.error(error);
      return json({ error: "The leaderboard is resting. Try again later." }, 500);
    }
    return json({ error: "not found" }, 404);
  },
};
