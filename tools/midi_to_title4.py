#!/usr/bin/env python3
"""Arrange a Standard MIDI file across all four Game Boy Color channels.

This is the title-screen companion to tools/midi_to_music.py. The race
converter still writes the two-voice tables used by src/music.c. This tool
keeps four independent parts:

    channel 1 square  lead / top line
    channel 2 square  harmony / inner voice
    channel 3 wave    bass
    channel 4 noise   chord stabs, downbeats, and strong accents

It writes a JSON arrangement and can render a Game Boy-like WAV or, if
ffmpeg is on PATH, an MP3 preview. It does not change src/music.c.

    python3 tools/midi_to_title4.py data/music/appassionata-3.mid
    python3 tools/midi_to_title4.py song.mid -o build/title4/song.json --mp3 preview.mp3

Python 3 standard library only. MP3 export needs ffmpeg.
"""
from __future__ import annotations

import argparse
import json
import shutil
import struct
import subprocess
import sys
import wave
from pathlib import Path

# Game Boy Color vblank: 4.194304 MHz / (154 lines * 456 cycles).
VBLANK_HZ = 4194304 / 70224
MIDI_C2 = 36
MIDI_B7 = 107
MAX_DUR = 255
SAMPLE_RATE = 44100
NOTE_NAMES = ("nC", "nCs", "nD", "nDs", "nE", "nF", "nFs", "nG", "nGs", "nA", "nAs", "nB")
NOTE_FREQ = (
    44, 157, 263, 363, 457, 547, 631, 711, 786, 856, 923, 986, 1046, 1102, 1155, 1205, 1253, 1297,
    1339, 1379, 1417, 1452, 1486, 1517, 1547, 1575, 1602, 1627, 1650, 1673, 1694, 1714, 1732, 1750,
    1767, 1783, 1798, 1812, 1825, 1837, 1849, 1860, 1871, 1881, 1890, 1899, 1907, 1915, 1923, 1930,
    1936, 1943, 1949, 1954, 1959, 1964, 1969, 1974, 1978, 1982, 1985, 1989, 1992, 1995, 1998, 2001,
    2004, 2006, 2009, 2011, 2013, 2015,
)
WAVE_BYTES = (
    0x02, 0x46, 0x8A, 0xCE, 0xFF, 0xFE, 0xED, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10, 0x01, 0x12,
)
ROOT = Path(__file__).resolve().parent.parent

# Noise hit kinds stored in the arrangement.
NOISE_REST = 0
NOISE_TICK = 1
NOISE_SNARE = 2
NOISE_KICK = 3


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
    tempos = []
    timesigs = []
    notes = []  # (start, end, pitch, velocity)
    track_end = 0

    for _track in range(ntrks):
        if i + 8 > len(data) or data[i:i + 4] != b"MTrk":
            raise MidiError("missing MTrk chunk")
        length = int.from_bytes(data[i + 4:i + 8], "big")
        i += 8
        end = i + length
        if end > len(data):
            raise MidiError("truncated MIDI track")
        tick = 0
        running = None
        sounding = {}  # (channel, pitch) -> [(start, velocity)]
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
                elif meta == 0x58 and ln >= 2:
                    timesigs.append((tick, payload[0], 1 << payload[1]))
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
                continue
            key = (channel, p1)
            if kind == 0x90 and p2:
                sounding.setdefault(key, []).append((tick, p2))
            elif kind == 0x80 or (kind == 0x90 and p2 == 0):
                starts = sounding.get(key)
                if starts:
                    start, vel = starts.pop(0)
                    if tick > start:
                        notes.append((start, tick, p1, vel))
                    if not starts:
                        del sounding[key]
        for (_channel, pitch), starts in sounding.items():
            for start, vel in starts:
                if tick > start:
                    notes.append((start, tick, pitch, vel))
        track_end = max(track_end, tick)
        i = end

    if not notes:
        raise MidiError("MIDI file has no playable notes")
    tempos.sort()
    if not tempos or tempos[0][0] != 0:
        tempos.insert(0, (0, 500000))
    timesigs.sort()
    if not timesigs or timesigs[0][0] != 0:
        timesigs.insert(0, (0, 4, 4))
    return division, tempos, timesigs, notes, track_end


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
    return n - MIDI_C2 + 1


def note_macro(note):
    if note == 0:
        return "R"
    idx = note - 1
    return "N(%s,%d)" % (NOTE_NAMES[idx % 12], 2 + idx // 12)


def collapse(grid, onsets=None):
    events = []
    if not grid:
        return events
    pitch = grid[0]
    dur = 1
    for i, value in enumerate(grid[1:], start=1):
        retrigger = bool(onsets and onsets[i] and value == pitch and value != 0)
        if value == pitch and dur < MAX_DUR and not retrigger:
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


def pad_events(events, target):
    frames = sum(d for _, d in events)
    while frames < target:
        dur = min(MAX_DUR, target - frames)
        events.append((0, dur))
        frames += dur
    return events


def choose_harmony(candidates, prev):
    if not candidates:
        return 0
    if prev:
        return min(candidates, key=lambda p: (abs(p - prev), -p))
    return max(candidates)


def arrange(path):
    data = Path(path).read_bytes()
    division, tempos, timesigs, raw_notes, track_end = parse_midi(data)

    framed = []
    total = 1
    velocities = []
    for start, end, pitch, vel in raw_notes:
        sf = int(round(tick_to_seconds(start, tempos, division) * VBLANK_HZ))
        ef = int(round(tick_to_seconds(end, tempos, division) * VBLANK_HZ))
        if ef <= sf:
            ef = sf + 1
        framed.append((sf, ef, fold_pitch(pitch), vel))
        velocities.append(vel)
        total = max(total, ef)
    total = max(total, int(round(tick_to_seconds(track_end, tempos, division) * VBLANK_HZ)))

    sounding = [[] for _ in range(total)]
    onsets = [[] for _ in range(total)]
    for sf, ef, pitch, vel in framed:
        if 0 <= sf < total:
            onsets[sf].append((pitch, vel))
        for f in range(max(0, sf), min(total, ef)):
            sounding[f].append(pitch)

    lead = [0] * total
    harmony = [0] * total
    bass = [0] * total
    lead_on = [False] * total
    harm_on = [False] * total
    bass_on = [False] * total
    prev_h = 0

    for f in range(total):
        pitches = sorted(set(sounding[f]))
        started = {p for p, _vel in onsets[f]}
        if not pitches:
            prev_h = 0
            continue
        top = pitches[-1]
        low = pitches[0]
        lead[f] = top
        lead_on[f] = top in started
        if low != top:
            bass[f] = low
            bass_on[f] = low in started
        remain = [p for p in pitches if p != top and p != low]
        if remain:
            chosen = choose_harmony(remain, prev_h)
            harmony[f] = chosen
            harm_on[f] = chosen in started
            prev_h = chosen
        elif len(pitches) == 2:
            # Two-note texture: keep the inner/lower note off the lead.
            prev_h = 0
        else:
            prev_h = 0

    # Meter map for downbeat noise.
    sig_i = 0
    numer, denom = timesigs[0][1], timesigs[0][2]
    beat_frames = set()
    bar_frames = set()
    # Walk ticks in musical time using the tempo map at each beat.
    tick = 0
    while tick <= track_end:
        while sig_i + 1 < len(timesigs) and timesigs[sig_i + 1][0] <= tick:
            sig_i += 1
            numer, denom = timesigs[sig_i][1], timesigs[sig_i][2]
        frame = int(round(tick_to_seconds(tick, tempos, division) * VBLANK_HZ))
        if 0 <= frame < total:
            beat_frames.add(frame)
            beats_per_bar = numer if denom <= 4 else max(1, numer // 3)
            # Recreate bar starts from the latest timesig tick.
            sig_tick = timesigs[sig_i][0]
            beat_ticks = max(1, int(round(division * 4 / denom)))
            if denom >= 8 and numer % 3 == 0:
                beat_ticks *= 3
                beats_per_bar = numer // 3
            rel = tick - sig_tick
            if rel % max(1, beat_ticks * beats_per_bar) == 0:
                bar_frames.add(frame)
        step = max(1, int(round(division * 4 / denom)))
        if denom >= 8 and numer % 3 == 0:
            step *= 3
        tick += step

    vel_sorted = sorted(velocities)
    strong_vel = vel_sorted[int(len(vel_sorted) * 0.82)] if vel_sorted else 100
    noise = [0] * total
    last_hit = -99
    for f in range(total):
        hits = onsets[f]
        if not hits:
            continue
        chord = len(hits) >= 3
        bass_hit = bass_on[f]
        strong = max(v for _p, v in hits) >= strong_vel
        downbeat = f in bar_frames or any(abs(f - b) <= 1 for b in bar_frames)
        beat = f in beat_frames or any(abs(f - b) <= 1 for b in beat_frames)
        kind = 0
        if chord and (downbeat or strong or len(hits) >= 4):
            kind = NOISE_SNARE
        elif bass_hit and downbeat:
            kind = NOISE_KICK
        elif strong and beat and (lead_on[f] or bass_hit):
            kind = NOISE_TICK
        elif chord:
            kind = NOISE_TICK
        if not kind:
            continue
        gap = 4 if kind == NOISE_SNARE else 6
        if f - last_hit < gap:
            continue
        noise[f] = kind
        last_hit = f

    noise_events = []
    i = 0
    while i < total:
        kind = noise[i]
        if kind:
            dur = 3 if kind != NOISE_TICK else 2
            dur = min(dur, total - i)
            noise_events.append((kind, dur))
            i += dur
            rest = 0
            while i < total and noise[i] == 0:
                rest += 1
                i += 1
            if rest:
                # Keep rests split at MAX_DUR when collapsing later.
                while rest:
                    chunk = min(MAX_DUR, rest)
                    noise_events.append((0, chunk))
                    rest -= chunk
        else:
            rest = 1
            i += 1
            while i < total and noise[i] == 0:
                rest += 1
                i += 1
            while rest:
                chunk = min(MAX_DUR, rest)
                noise_events.append((0, chunk))
                rest -= chunk
    while noise_events and noise_events[-1][0] == 0:
        noise_events.pop()
    if not noise_events:
        noise_events = [(0, 1)]

    voices = {
        "pulse1": collapse(lead, lead_on),
        "pulse2": collapse(harmony, harm_on) if any(harmony) else [(0, 1)],
        "wave": collapse(bass, bass_on) if any(bass) else [(0, 1)],
        "noise": noise_events,
    }
    frames = max(sum(d for _, d in ev) for ev in voices.values())
    for key in voices:
        pad_events(voices[key], frames)
    return {
        "source": Path(path).name,
        "vblank_hz": VBLANK_HZ,
        "frames": frames,
        "seconds": frames / VBLANK_HZ,
        "channels": voices,
        "tempo_uspq": tempos[0][1],
    }


def validate(arrangement):
    frames = arrangement["frames"]
    for name, events in arrangement["channels"].items():
        if not events:
            raise MidiError("%s is empty" % name)
        got = 0
        for note, dur in events:
            if name != "noise" and note != 0 and not (1 <= note <= 72):
                raise MidiError("%s note %s is outside C2-B7" % (name, note))
            if name == "noise" and note not in (0, 1, 2, 3):
                raise MidiError("bad noise hit %s" % note)
            if not (1 <= dur <= MAX_DUR):
                raise MidiError("%s duration %s is not 1-255" % (name, dur))
            got += dur
        if got != frames:
            raise MidiError("%s length %s != %s" % (name, got, frames))
    pitched = ("pulse1", "pulse2", "wave")
    if not any(note for name in pitched for note, _dur in arrangement["channels"][name]):
        raise MidiError("arrangement has no pitched notes")


def wave_table():
    samples = []
    for b in WAVE_BYTES:
        samples.append(((b >> 4) & 0xF))
        samples.append(b & 0xF)
    return [((s - 7.5) / 7.5) for s in samples]


WAVE = wave_table()


def pulse_hz(freq_reg):
    return 131072.0 / (2048 - freq_reg)


def wave_hz(freq_reg):
    return 65536.0 / (2048 - freq_reg)


def frames_to_samples(frames):
    return max(1, int(round(frames * SAMPLE_RATE / VBLANK_HZ)))


def tile_cycle(cycle, n):
    if n <= 0:
        return []
    reps = n // len(cycle) + 1
    return (cycle * reps)[:n]


def render_square(events, duty, amp):
    out = []
    for note, dur in events:
        n = frames_to_samples(dur)
        if not note:
            out.extend([0.0] * n)
            continue
        hz = pulse_hz(NOTE_FREQ[note - 1])
        period = max(2, int(round(SAMPLE_RATE / hz)))
        high = max(1, min(period - 1, int(round(period * duty))))
        cycle = [amp] * high + [-amp] * (period - high)
        out.extend(tile_cycle(cycle, n))
    return out


def render_wave(events, amp):
    out = []
    for note, dur in events:
        n = frames_to_samples(dur)
        if not note:
            out.extend([0.0] * n)
            continue
        hz = wave_hz(NOTE_FREQ[note - 1])
        step = hz * 32.0 / SAMPLE_RATE
        period = max(32, int(round(32.0 / step)))
        cycle = [WAVE[int(i * step) & 31] * amp for i in range(period)]
        out.extend(tile_cycle(cycle, n))
    return out


def render_noise(events, amp):
    out = []
    lfsr = 0x7FFF
    for kind, dur in events:
        n = frames_to_samples(dur)
        if not kind:
            out.extend([0.0] * n)
            continue
        period = {NOISE_TICK: 6, NOISE_SNARE: 10, NOISE_KICK: 18}[kind]
        width7 = kind == NOISE_SNARE
        env = amp * {NOISE_TICK: 0.55, NOISE_SNARE: 0.85, NOISE_KICK: 1.0}[kind]
        hold = 0
        sample = 1.0 if (lfsr & 1) == 0 else -1.0
        hit = []
        for i in range(n):
            if hold <= 0:
                bit = (lfsr ^ (lfsr >> 1)) & 1
                lfsr = (lfsr >> 1) | (bit << 14)
                if width7:
                    lfsr = (lfsr & ~0x40) | (bit << 6)
                sample = 1.0 if (lfsr & 1) == 0 else -1.0
                hold = period
            hold -= 1
            hit.append(sample * env * (1.0 - (i / n)))
        out.extend(hit)
    return out


def mix_preview(arrangement):
    ch1 = render_square(arrangement["channels"]["pulse1"], 0.50, 0.46)
    ch2 = render_square(arrangement["channels"]["pulse2"], 0.25, 0.30)
    ch3 = render_wave(arrangement["channels"]["wave"], 0.40)
    ch4 = render_noise(arrangement["channels"]["noise"], 0.22)
    n = max(len(ch1), len(ch2), len(ch3), len(ch4))
    mix = [0.0] * n
    for buf in (ch1, ch2, ch3, ch4):
        for i, sample in enumerate(buf):
            mix[i] += sample
    peak = max((abs(s) for s in mix), default=1.0) or 1.0
    scale = 0.89 / peak
    return [s * scale for s in mix]


def write_wav(path, samples):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    pcm = bytearray(len(samples) * 2)
    for i, sample in enumerate(samples):
        value = int(round(sample * 32767.0))
        if value > 32767:
            value = 32767
        elif value < -32767:
            value = -32767
        struct.pack_into("<h", pcm, i * 2, value)
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(SAMPLE_RATE)
        wav.writeframes(pcm)


def write_mp3(wav_path, mp3_path):
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        raise MidiError("ffmpeg is required for --mp3")
    Path(mp3_path).parent.mkdir(parents=True, exist_ok=True)
    subprocess.check_call(
        [
            ffmpeg, "-y", "-i", str(wav_path),
            "-codec:a", "libmp3lame", "-b:a", "128k",
            "-ar", "44100", "-ac", "1", str(mp3_path),
        ]
    )


def arrangement_json(arrangement):
    payload = {
        "source": arrangement["source"],
        "vblank_hz": arrangement["vblank_hz"],
        "frames": arrangement["frames"],
        "seconds": arrangement["seconds"],
        "channels": {
            name: [[note, dur] for note, dur in events]
            for name, events in arrangement["channels"].items()
        },
        "note_macros": {
            name: ["%s,%d" % (note_macro(note) if name != "noise" else str(note), dur)
                   for note, dur in events]
            for name, events in arrangement["channels"].items()
        },
    }
    return json.dumps(payload, indent=2) + "\n"


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Arrange MIDI across four Game Boy Color channels for title music."
    )
    parser.add_argument("midi", help="input .mid file")
    parser.add_argument("-o", "--out", help="output .json path (default: alongside the MIDI)")
    parser.add_argument("--wav", help="optional Game Boy-like WAV preview of the whole song")
    parser.add_argument("--mp3", help="optional MP3 preview of the whole song (needs ffmpeg)")
    args = parser.parse_args(argv)

    midi_path = Path(args.midi)
    if not midi_path.is_file():
        sys.exit("midi file not found: %s" % midi_path)
    out_path = Path(args.out) if args.out else midi_path.with_suffix(".4voice.json")

    try:
        arrangement = arrange(midi_path)
        validate(arrangement)
    except MidiError as exc:
        sys.exit("%s: %s" % (midi_path, exc))

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(arrangement_json(arrangement))
    shown = out_path
    try:
        shown = out_path.resolve().relative_to(ROOT)
    except ValueError:
        pass
    counts = {name: len(ev) for name, ev in arrangement["channels"].items()}
    print("wrote", shown)
    print(
        "frames", arrangement["frames"],
        "(%.2fs at %.2f Hz vblank)" % (arrangement["seconds"], VBLANK_HZ),
    )
    print(
        "events pulse1", counts["pulse1"],
        "pulse2", counts["pulse2"],
        "wave", counts["wave"],
        "noise", counts["noise"],
    )

    wav_path = Path(args.wav) if args.wav else None
    tmp_wav = None
    if args.mp3 and not wav_path:
        tmp_wav = Path(args.mp3).with_suffix(".wav")
        wav_path = tmp_wav
    if wav_path or args.mp3:
        samples = mix_preview(arrangement)
        write_wav(wav_path, samples)
        if args.wav:
            print("wrote", args.wav)
        if args.mp3:
            try:
                write_mp3(wav_path, args.mp3)
            except MidiError as exc:
                sys.exit(str(exc))
            print("wrote", args.mp3)
        if tmp_wav and tmp_wav.exists():
            tmp_wav.unlink()


if __name__ == "__main__":
    main()
