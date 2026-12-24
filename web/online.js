// Sends new records to the score server, and keeps them until it has them.
import { key } from "./boards.js";

const HOLD = 20000;                 // time to sign a record before it goes out under the old letters
const RETRY = 30000;

export class Online {
  constructor(url, store, rivals) {
    this.url = url;
    this.store = store;
    // The rivals' made-up scores are never sent. The list only grows, so rivals
    // from an older version, still sitting in someone's save, stay out too.
    this.sent = new Set([...(store.get("sent") ?? []), ...rivals]);
    this.mine = new Set(store.get("mine") ?? []);
    this.seen = new Map();
    this.next = 0;
    this.player = store.get("player") ?? crypto.randomUUID();
    store.set("player", this.player);
    this.save();
  }

  save() {
    this.store.set("sent", [...this.sent]);
    this.store.set("mine", [...this.mine]);
  }

  /** Records you set here, by the same text the server's rows make. */
  isMine(record) { return this.mine.has(key(record)); }

  /** Give it the records now in the save. `fresh` is false for those already there at start-up. */
  watch(records, fresh) {
    const now = Date.now(), before = this.seen;
    this.seen = new Map();
    const place = (r) => `${r.board}:${r.value}:${r.time}`;
    const signed = new Set([...before.values()].filter((s) => !this.sent.has(key(s.record))).map((s) => place(s.record)));
    for (const record of records) {
      const k = key(record);
      if (this.sent.has(k)) continue;
      const known = before.get(k);
      // New letters on a record we were holding: it has just been signed.
      const due = known?.due ?? (fresh && !signed.has(place(record)) ? now + HOLD : now);
      this.seen.set(k, { record, due });
    }
  }

  /** Sends what is ready. Returns the server's boards, or null if there was nothing to send. */
  async flush(force) {
    const now = Date.now();
    const ready = [...this.seen.values()].filter((s) => force || s.due <= now).map((s) => s.record);
    if (!this.url || !ready.length || this.busy || (!force && now < this.next)) return null;
    this.busy = true;
    try {
      const boards = await this.ask({
        method: "POST", keepalive: true, headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ player: this.player, records: ready }),
      });
      for (const r of ready) {
        this.sent.add(key(r));
        this.mine.add(key(r));
        this.seen.delete(key(r));
      }
      this.save();
      return boards;
    } catch (error) {
      this.next = now + RETRY;
      throw error;
    } finally {
      this.busy = false;
    }
  }

  async ask(options) {
    const reply = await fetch(`${this.url}/scores`, options);
    if (!reply.ok) throw new Error(`The score server said ${reply.status}`);
    return (await reply.json()).boards;
  }
}
