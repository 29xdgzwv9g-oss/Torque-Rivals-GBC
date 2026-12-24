// Reads the leaderboards out of the cartridge's battery memory.
// The layout is `Boards` in src/boards.h. Change it there and it must change here.
const AT = 0x1000, VERSION = 1, SIZE = 237;
export const ROWS = 5, TRACKS = 9;
export const SEASON = ["time", "dares", "damage", "cred"];

function checksum(b) {
  let s = 0xa5;
  for (let i = 0; i < SIZE - 1; i++) s = (((s << 1) | (s >> 7)) & 255) ^ b[i];
  return s;
}

/** All 38 records, best first on each board, or null if the memory holds no boards yet.
 *  board 0-3 is a season board, 4-21 a track (nine forward, then nine reversed).
 *  value is tenths of a second for the season time and frames for a lap. */
export function readBoards(ram) {
  const b = ram.subarray(AT, AT + SIZE);
  if (b[0] !== 0x4c || b[1] !== 0x42 || b[2] !== VERSION || b[SIZE - 1] !== checksum(b)) return null;
  const out = [];
  let p = 6;
  const name = () => String.fromCharCode(b[p], b[p + 1], b[p + 2]);
  const word = (at) => b[at] | (b[at + 1] << 8);
  for (let board = 0; board < SEASON.length; board++)
    for (let row = 0; row < ROWS; row++, p += 7) {
      const time = word(p + 5);
      out.push({ board, name: name(), value: board ? word(p + 3) : time, time });
    }
  for (let lap = 0; lap < 2 * TRACKS; lap++, p += 5)
    out.push({ board: SEASON.length + lap, name: name(), value: word(p + 3), time: 0 });
  return out;
}

export const key = (r) => `${r.board}:${r.value}:${r.time}:${r.name}`;

/** "19:05.4" for a season, "21.4" for a lap, a plain number for the rest. */
export function show(board, value) {
  if (board > 0 && board < SEASON.length) return String(value);
  const tenths = board ? Math.floor(value / 6) : value;
  const secs = (tenths % 600) / 10;
  return tenths < 600 || board ? (tenths / 10).toFixed(1)
    : `${Math.floor(tenths / 600)}:${secs.toFixed(1).padStart(4, "0")}`;
}
