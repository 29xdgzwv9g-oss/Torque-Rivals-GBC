#!/usr/bin/env python3
"""Crop a Standard MIDI file to a time range and write a new format-0 file.

Used to keep hUGEDriver songs inside one 16KB ROM bank. Public-domain source
MIDIs stay in data/music/; cropped loops used by the ROM are written beside
them with SOURCE notes that record the cut.
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path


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


def write_vlq(n):
    out = [n & 0x7F]
    n >>= 7
    while n:
        out.append(0x80 | (n & 0x7F))
        n >>= 7
    return bytes(reversed(out))


def parse_tracks(data):
    if data[:4] != b"MThd" or len(data) < 14:
        raise MidiError("not a Standard MIDI file")
    header_len = int.from_bytes(data[4:8], "big")
    fmt = int.from_bytes(data[8:10], "big")
    ntrks = int.from_bytes(data[10:12], "big")
    division = int.from_bytes(data[12:14], "big")
    if fmt not in (0, 1):
        raise MidiError("only MIDI format 0 and 1 are supported")
    if division & 0x8000:
        raise MidiError("SMPTE time division is not supported")
    i = 8 + header_len
    tracks = []
    for _ in range(ntrks):
        if data[i:i + 4] != b"MTrk":
            raise MidiError("missing MTrk chunk")
        length = int.from_bytes(data[i + 4:i + 8], "big")
        i += 8
        end = i + length
        tick = 0
        running = None
        events = []
        while i < end:
            delta, i = read_vlq(data, i)
            tick += delta
            status = data[i]
            if status == 0xFF:
                i += 1
                meta = data[i]
                i += 1
                ln, i = read_vlq(data, i)
                payload = data[i:i + ln]
                i += ln
                events.append((tick, "meta", meta, payload))
                running = None
                continue
            if status in (0xF0, 0xF7):
                i += 1
                ln, i = read_vlq(data, i)
                payload = data[i:i + ln]
                i += ln
                events.append((tick, "sysex", status, payload))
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
            if kind in (0xC0, 0xD0):
                events.append((tick, "ch1", status, data[i]))
                i += 1
            else:
                events.append((tick, "ch2", status, data[i], data[i + 1]))
                i += 2
        tracks.append(events)
        i = end
    return division, tracks


def tick_at_seconds(seconds, tempos, division):
    if seconds <= 0:
        return 0
    tick = 0
    elapsed = 0.0
    uspq = tempos[0][1]
    points = tempos + [(10 ** 12, uspq)]
    for idx in range(len(tempos)):
        t0, uspq = tempos[idx]
        t1 = tempos[idx + 1][0] if idx + 1 < len(tempos) else 10 ** 12
        span_ticks = t1 - t0
        span_sec = span_ticks * uspq / (division * 1_000_000)
        if elapsed + span_sec >= seconds:
            need = seconds - elapsed
            return int(round(t0 + need * division * 1_000_000 / uspq))
        elapsed += span_sec
        tick = t1
    return tick


def collect_tempos(tracks):
    tempos = []
    for events in tracks:
        for ev in events:
            if ev[1] == "meta" and ev[2] == 0x51 and len(ev[3]) == 3:
                tempos.append((ev[0], int.from_bytes(ev[3], "big")))
    tempos.sort()
    if not tempos or tempos[0][0] != 0:
        tempos.insert(0, (0, 500000))
    return tempos


def flatten(tracks):
    merged = []
    for events in tracks:
        merged.extend(events)
    merged.sort(key=lambda ev: ev[0])
    return merged


def _note_change(ev, sounding):
    if ev[1] != "ch2":
        return
    status, pitch, vel = ev[2], ev[3], ev[4]
    kind = status & 0xF0
    key = (status & 0x0F, pitch)
    if kind == 0x90 and vel:
        sounding[key] = vel
    elif kind == 0x80 or (kind == 0x90 and vel == 0):
        sounding.pop(key, None)


def crop_events(events, start_tick, end_tick):
    sounding = {}
    kept = []
    started = False
    for ev in events:
        tick = ev[0]
        if tick < start_tick:
            _note_change(ev, sounding)
            if ev[1] == "meta" and ev[2] in (0x51, 0x58, 0x03):
                kept.append((0, ev[1], ev[2], ev[3]))
            continue
        if not started:
            for (ch, pitch), vel in sounding.items():
                kept.append((0, "ch2", 0x90 | ch, pitch, vel))
            started = True
        if tick > end_tick:
            break
        _note_change(ev, sounding)
        kept.append((tick - start_tick, ev[1], *ev[2:]))
    if not started:
        for (ch, pitch), vel in sounding.items():
            kept.append((0, "ch2", 0x90 | ch, pitch, vel))
    for ch, pitch in list(sounding):
        kept.append((end_tick - start_tick, "ch2", 0x80 | ch, pitch, 0))
    kept.sort(key=lambda ev: ev[0])
    kept.append((end_tick - start_tick, "meta", 0x2F, b""))
    return kept


def write_format0(division, events):
    body = bytearray()
    last = 0
    for ev in events:
        tick = ev[0]
        body += write_vlq(tick - last)
        last = tick
        if ev[1] == "meta":
            body += bytes([0xFF, ev[2]])
            body += write_vlq(len(ev[3]))
            body += ev[3]
        elif ev[1] == "sysex":
            body += bytes([ev[2]])
            body += write_vlq(len(ev[3]))
            body += ev[3]
        elif ev[1] == "ch1":
            body += bytes([ev[2], ev[3]])
        else:
            body += bytes([ev[2], ev[3], ev[4]])
    header = b"MThd" + (6).to_bytes(4, "big") + (0).to_bytes(2, "big")
    header += (1).to_bytes(2, "big") + division.to_bytes(2, "big")
    track = b"MTrk" + len(body).to_bytes(4, "big") + body
    return header + track


def crop_midi(src, dst, start_sec, end_sec):
    data = Path(src).read_bytes()
    division, tracks = parse_tracks(data)
    tempos = collect_tempos(tracks)
    start_tick = tick_at_seconds(start_sec, tempos, division)
    end_tick = tick_at_seconds(end_sec, tempos, division)
    if end_tick <= start_tick:
        raise MidiError("crop end must be after crop start")
    events = crop_events(flatten(tracks), start_tick, end_tick)
    Path(dst).write_bytes(write_format0(division, events))
    return start_tick, end_tick


def main(argv=None):
    parser = argparse.ArgumentParser(description="Crop a MIDI file to a time range.")
    parser.add_argument("midi")
    parser.add_argument("-o", "--out", required=True)
    parser.add_argument("--start", type=float, default=0.0, help="start time in seconds")
    parser.add_argument("--end", type=float, required=True, help="end time in seconds")
    args = parser.parse_args(argv)
    try:
        crop_midi(args.midi, args.out, args.start, args.end)
    except MidiError as exc:
        print("%s: %s" % (args.midi, exc), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
