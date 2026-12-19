#!/usr/bin/env python3
"""Convert a Standard MIDI file into Torque Rivals note tables.

The game player in src/music.c uses two music voices:
    channel 1 square  lead
    channel 3 wave    bass
A pattern is pairs of (note, length in vblank frames), ended by END.
A sequence is { pattern, transpose } entries and loops at { 0, 0 }.

This tool reads MIDI, reduces it to those two monophonic voices, maps
pitches onto the C2-B7 table (notes 1-72), and writes a C file in that
format. It does not change the songs already in src/music.c.

    python3 tools/midi_to_music.py data/music/bwv-anh-115-menuet.mid
    python3 tools/midi_to_music.py song.mid -o build/gen/song_music.c --name song

Python 3 standard library only.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

# Game Boy Color vblank: 4.194304 MHz / (154 lines * 456 cycles).
VBLANK_HZ = 4194304 / 70224
MIDI_C2 = 36
MIDI_B7 = 107
MAX_DUR = 255
NOTE_NAMES = ("nC", "nCs", "nD", "nDs", "nE", "nF", "nFs", "nG", "nGs", "nA", "nAs", "nB")
ROOT = Path(__file__).resolve().parent.parent


class MidiError(ValueError):
    pass


def read_vlq(data, i):
    n = 0
    for _ in range(4):
        if i >= len(data):
            raise MidiError("truncated variable-length value")
        b = data[i]
        i += 1
        n = (n << 7) | (b & 0x7F)
        if b < 0x80:
            return n, i
    raise MidiError("variable-length value longer than 4 bytes")


def parse_midi(data):
    if data[:4] != b"MThd" or len(data) < 14:
        raise MidiError("not a Standard MIDI file")
    header_len = int.from_bytes(data[4:8], "big")
    if header_len < 6:
        raise MidiError("bad MIDI header length")
    fmt = int.from_bytes(data[8:10], "big")
    ntrks = int.from_bytes(data[10:12], "big")
    division = int.from_bytes(data[12:14], "big")
    if fmt not in (0, 1):
        raise MidiError("only MIDI format 0 and 1 are supported")
    if division & 0x8000:
        raise MidiError("SMPTE time division is not supported")
    if division == 0:
        raise MidiError("MIDI division is zero")

    i = 8 + header_len
    tempos = []  # (tick, microseconds per quarter)
    parts = {}   # (track, channel) -> list of (start, end, pitch)
    track_end = 0

    for track in range(ntrks):
        if i + 8 > len(data) or data[i:i + 4] != b"MTrk":
            raise MidiError("missing MTrk chunk")
        length = int.from_bytes(data[i + 4:i + 8], "big")
        i += 8
        end = i + length
        if end > len(data):
            raise MidiError("truncated MIDI track")
        tick = 0
        running = None
        sounding = {}  # (channel, pitch) -> [start ticks]
        while i < end:
            delta, i = read_vlq(data, i)
            tick += delta
            if i >= end:
                raise MidiError("truncated MIDI event")
            status = data[i]
            if status == 0xFF:
                i += 1
                if i >= end:
                    raise MidiError("truncated meta event")
                meta = data[i]
                i += 1
                ln, i = read_vlq(data, i)
                payload = data[i:i + ln]
                i += ln
                running = None
                if meta == 0x51 and ln == 3:
                    tempos.append((tick, int.from_bytes(payload, "big")))
                continue
            if status in (0xF0, 0xF7):
                i += 1
                ln, i = read_vlq(data, i)
                i += ln
                running = None
                continue
            if status & 0x80:
                running = status
                i += 1
            elif running is None:
                raise MidiError("MIDI running status used before a status byte")
            else:
                status = running
            kind = status & 0xF0
            channel = status & 0x0F
            if kind in (0xC0, 0xD0):
                i += 1
                continue
            if i + 1 >= end:
                raise MidiError("truncated MIDI channel event")
            p1 = data[i]
            p2 = data[i + 1]
            i += 2
            if channel == 9:
                continue  # General MIDI percussion
            key = (channel, p1)
            if kind == 0x90 and p2:
                sounding.setdefault(key, []).append(tick)
            elif kind == 0x80 or (kind == 0x90 and p2 == 0):
                starts = sounding.get(key)
                if starts:
                    start = starts.pop(0)
                    if tick > start:
                        parts.setdefault((track, channel), []).append((start, tick, p1))
                    if not starts:
                        del sounding[key]
        for (channel, pitch), starts in sounding.items():
            for start in starts:
                if tick > start:
                    parts.setdefault((track, channel), []).append((start, tick, pitch))
        track_end = max(track_end, tick)
        i = end

    notes = {k: v for k, v in parts.items() if v}
    if not notes:
        raise MidiError("MIDI file has no playable notes")
    tempos.sort()
    if not tempos or tempos[0][0] != 0:
        tempos.insert(0, (0, 500000))
    return division, tempos, notes, track_end


def tick_to_seconds(tick, tempos, division):
    seconds = 0.0
    prev_tick = 0
    uspq = tempos[0][1]
    for t, tempo in tempos:
        if t >= tick:
            break
        seconds += (t - prev_tick) * uspq / (division * 1_000_000)
        prev_tick = t
        uspq = tempo
    seconds += (tick - prev_tick) * uspq / (division * 1_000_000)
    return seconds


def fold_pitch(midi_note):
    n = midi_note
    while n < MIDI_C2:
        n += 12
    while n > MIDI_B7:
        n -= 12
    return n - MIDI_C2 + 1  # 1 = C2 ... 72 = B7


def mean_pitch(notes):
    return sum(p for _, _, p in notes) / len(notes)


def assign_voices(parts):
    """Pick a lead group and a bass group, then fold leftover parts by pitch."""
    ranked = sorted(parts.items(), key=lambda kv: mean_pitch(kv[1]))
    if len(ranked) == 1:
        notes = ranked[0][1]
        pitches = sorted(p for _, _, p in notes)
        split = pitches[len(pitches) // 2]
        bass = [n for n in notes if n[2] < split]
        lead = [n for n in notes if n[2] >= split]
        if not bass:
            bass = list(lead)
        if not lead:
            lead = list(bass)
        return lead, bass

    bass_key, bass_notes = ranked[0]
    lead_key, lead_notes = ranked[-1]
    lead = list(lead_notes)
    bass = list(bass_notes)
    split = (mean_pitch(lead_notes) + mean_pitch(bass_notes)) / 2
    for key, notes in ranked[1:-1]:
        for note in notes:
            (lead if note[2] >= split else bass).append(note)
    return lead, bass


def notes_to_frames(notes, tempos, division):
    out = []
    for start, end, pitch in notes:
        sf = int(round(tick_to_seconds(start, tempos, division) * VBLANK_HZ))
        ef = int(round(tick_to_seconds(end, tempos, division) * VBLANK_HZ))
        if ef <= sf:
            ef = sf + 1
        out.append((sf, ef, fold_pitch(pitch)))
    return out


def monophonic_frames(framed, choose, total):
    """Paint notes onto a frame grid. choose is max (lead) or min (bass)."""
    grid = [0] * total
    for start, end, pitch in framed:
        for f in range(max(0, start), min(total, end)):
            cur = grid[f]
            grid[f] = pitch if cur == 0 else choose(cur, pitch)
    return grid


def collapse(grid):
    events = []
    if not grid:
        return events
    pitch = grid[0]
    dur = 1
    for value in grid[1:]:
        if value == pitch and dur < MAX_DUR:
            dur += 1
        else:
            events.append((pitch, dur))
            pitch = value
            dur = 1
    events.append((pitch, dur))
    while events and events[-1][0] == 0:
        events.pop()
    if not events:
        raise MidiError("voice collapsed to silence")
    return events


def note_macro(note):
    if note == 0:
        return "R"
    idx = note - 1
    return "N(%s,%d)" % (NOTE_NAMES[idx % 12], 2 + idx // 12)


def c_ident(name):
    ident = re.sub(r"[^A-Za-z0-9_]", "_", name)
    if not ident or ident[0].isdigit():
        ident = "song_" + ident
    return ident


def emit_pattern(name, events):
    lines = ["static const uint8_t %s[] = {" % name]
    row = []
    for note, dur in events:
        row.append("%s,%d" % (note_macro(note), dur))
        if len(row) == 8:
            lines.append("    " + ", ".join(row) + ",")
            row = []
    row.append("END")
    lines.append("    " + ", ".join(row) + " };")
    return "\n".join(lines)


def emit_c(ident, source_name, lead, bass):
    lead_pat = ident + "_lead_pat"
    bass_pat = ident + "_bass_pat"
    return """\
/* Generated by tools/midi_to_music.py from %s.
 * Lead is channel 1 (square); bass is channel 3 (wave).
 * Same pattern/sequence format as src/music.c. Current game songs are unchanged.
 * To audition later, include these tables from src/music.c after the Seq typedef.
 */
#ifndef MIDI_MUSIC_%s_H
#define MIDI_MUSIC_%s_H

#include <stdint.h>

#ifndef N
enum { nC, nCs, nD, nDs, nE, nF, nFs, nG, nGs, nA, nAs, nB };
#define N(n, o) ((n) + ((o) - 2) * 12 + 1)
#define R 0
#define END 0xFF
#endif

typedef struct { const uint8_t *pat; int8_t tr; } MidiSeq;

%s

%s

static const MidiSeq %s_lead[] = { {%s, 0}, {0, 0} };
static const MidiSeq %s_bass[] = { {%s, 0}, {0, 0} };

#endif
""" % (
        source_name,
        ident.upper(),
        ident.upper(),
        emit_pattern(lead_pat, lead),
        emit_pattern(bass_pat, bass),
        ident, lead_pat,
        ident, bass_pat,
    )


def validate_events(label, events):
    if not events:
        raise MidiError("%s voice is empty" % label)
    frames = 0
    for note, dur in events:
        if note != 0 and not (1 <= note <= 72):
            raise MidiError("%s note %s is outside C2-B7" % (label, note))
        if not (1 <= dur <= MAX_DUR):
            raise MidiError("%s duration %s is not 1-255 frames" % (label, dur))
        frames += dur
    return frames


def validate_c(text, ident):
    if "END" not in text:
        raise MidiError("generated C is missing END")
    if "%s_lead" % ident not in text or "%s_bass" % ident not in text:
        raise MidiError("generated C is missing lead/bass sequences")
    if "{0, 0}" not in text:
        raise MidiError("generated C sequences do not loop")
    notes = re.findall(r"N\((n[A-G]s?),\s*(\d+)\)", text)
    if not notes:
        raise MidiError("generated C has no notes")
    for name, octave in notes:
        if name not in NOTE_NAMES:
            raise MidiError("bad note name %s" % name)
        o = int(octave)
        if o < 2 or o > 7:
            raise MidiError("octave %s is outside 2-7" % octave)
    durs = [int(x) for x in re.findall(r",(\d+)", text)]
    if any(d < 1 or d > MAX_DUR for d in durs):
        raise MidiError("generated C has a duration outside 1-255")


def convert(path):
    data = Path(path).read_bytes()
    division, tempos, parts, _track_end = parse_midi(data)
    lead_notes, bass_notes = assign_voices(parts)
    lead_f = notes_to_frames(lead_notes, tempos, division)
    bass_f = notes_to_frames(bass_notes, tempos, division)
    total = 1
    for start, end, _pitch in lead_f + bass_f:
        total = max(total, end)
    lead = collapse(monophonic_frames(lead_f, max, total))
    bass = collapse(monophonic_frames(bass_f, min, total))
    # Keep both voices the same length so a loop stays aligned.
    def pad(events, target):
        frames = validate_events("voice", events)
        while frames < target:
            dur = min(MAX_DUR, target - frames)
            events.append((0, dur))
            frames += dur

    lead_frames = validate_events("lead", lead)
    bass_frames = validate_events("bass", bass)
    pad(lead, max(lead_frames, bass_frames))
    pad(bass, max(lead_frames, bass_frames))
    return lead, bass, tempos[0][1]


def main(argv=None):
    parser = argparse.ArgumentParser(description="Convert MIDI to Torque Rivals note tables.")
    parser.add_argument("midi", help="input .mid file")
    parser.add_argument("-o", "--out", help="output .c path (default: alongside the MIDI, .c)")
    parser.add_argument("--name", help="C identifier prefix (default: MIDI file stem)")
    args = parser.parse_args(argv)

    midi_path = Path(args.midi)
    if not midi_path.is_file():
        sys.exit("midi file not found: %s" % midi_path)
    ident = c_ident(args.name or midi_path.stem)
    out_path = Path(args.out) if args.out else midi_path.with_suffix(".c")

    try:
        lead, bass, uspq = convert(midi_path)
        text = emit_c(ident, midi_path.name, lead, bass)
        validate_c(text, ident)
    except MidiError as exc:
        sys.exit("%s: %s" % (midi_path, exc))

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(text)
    lead_frames = sum(d for _, d in lead)
    bass_frames = sum(d for _, d in bass)
    bpm = 60_000_000 / uspq
    resolved = out_path.resolve()
    try:
        shown = resolved.relative_to(ROOT)
    except ValueError:
        shown = resolved
    print("wrote", shown)
    print("lead events", len(lead), "bass events", len(bass),
          "frames", lead_frames, "(%.2fs at %.2f Hz vblank)" % (lead_frames / VBLANK_HZ, VBLANK_HZ))
    print("tempo %.2f BPM; voices are monophonic approximations" % bpm)
    if lead_frames != bass_frames:
        sys.exit("lead and bass frame counts differ")


if __name__ == "__main__":
    main()
