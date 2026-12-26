#!/usr/bin/env python3
"""Turn the chords of a song chart into a .progression song for Free Play.

Usage:
    python3 tools/chart2progression.py chart.txt [--out <folder>]

The chart is a text file with the chords as printed on the sheet music, in named sections:

    title: My Song
    key: D minor
    tempo: Fast Rock Beat        (a number such as 126 is used as it is)
    [Verse] Gm Am7 Dm/C Dm/B
    [Chorus] Bbmaj7 Bb6 Am7 Dm

A slash gives the bass note. Every chord gets a voicing: the bass note low, the rest above it,
moving as little as possible from chord to chord. The tempo goes into the file the way the Chord
Stage web app reads it, so importing the song there sets the Beat's BPM and style. Tempo words
without a number are only an estimate (see WORDS), and the script says so.
Keep songs made from published sheet music out of the repo. Standard library only.
"""
import argparse
import json
import os
import re
import sys

PC = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
SHARP = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
TYPES = {
    "": (0, 4, 7), "m": (0, 3, 7), "dim": (0, 3, 6), "aug": (0, 4, 8), "5": (0, 7),
    "maj7": (0, 4, 7, 11), "7": (0, 4, 7, 10), "m7": (0, 3, 7, 10), "m7b5": (0, 3, 6, 10), "dim7": (0, 3, 6, 9),
    "mMaj7": (0, 3, 7, 11), "sus2": (0, 2, 7), "sus4": (0, 5, 7), "7sus4": (0, 5, 7, 10), "6": (0, 4, 7, 9), "m6": (0, 3, 7, 9),
    "9": (0, 4, 10, 14), "m9": (0, 3, 10, 14), "maj9": (0, 4, 11, 14), "add9": (0, 4, 7, 14), "madd9": (0, 3, 7, 14),
    "11": (0, 5, 10, 14), "m11": (0, 3, 10, 17), "13": (0, 4, 10, 21), "m13": (0, 3, 10, 21), "maj13": (0, 4, 11, 21),
}
SAME = {"sus": "sus4", "7sus": "7sus4", "M7": "maj7", "min": "m", "min7": "m7", "-": "m", "-7": "m7", "o": "dim", "o7": "dim7", "+": "aug"}
# Tempo words (all the words must be in the chart's marking; first match wins) -> BPM, web app beat style
WORDS = [("fast rock", 130, "pop"), ("moderate rock", 112, "pop"), ("slow rock", 72, "slowjam"), ("rock", 120, "pop"),
         ("funk", 104, "funk"), ("gospel", 84, "gospel"), ("bossa", 130, "bossa"), ("fast swing", 170, "jazz"), ("swing", 130, "jazz"),
         ("ballad", 70, "slowjam"), ("slowly", 68, "slowjam"), ("slow", 68, "slowjam"), ("moderate", 100, "pop"), ("fast", 140, "pop"), ("bright", 132, "pop")]


def root_of(text, what):
    m = re.match(r"([A-G])([#b]?)", text)
    if not m:
        sys.exit("can't read %s" % what)
    return (PC[m.group(1)] + {"#": 1, "b": -1, "": 0}[m.group(2)]) % 12, text[m.end():]


def parse(name):
    main, _, bass = name.partition("/")
    root, kind = root_of(main, "the chord " + name)
    kind = SAME.get(kind, kind)
    if kind not in TYPES:
        sys.exit("chord type not known: %s" % name)
    low = root_of(bass, "the bass of " + name)[0] if bass else root
    return SHARP[root] + kind + ("/" + SHARP[low] if low != root else ""), [(root + i) % 12 for i in TYPES[kind]], low


def voice(pcs, low, prev):
    """(bass, [upper notes]): bass E2..Eb3, upper notes in the inversion that moves least."""
    bass = min((n for n in range(40, 52) if n % 12 == low), key=lambda n: abs(n - (prev[0] if prev else 45)))
    if low == pcs[0] and (low - 1) % 12 in pcs:   # maj7: the bass has the root, so it doesn't rub against the 7th above
        pcs = pcs[1:]
    best = None
    for k in range(len(pcs)):
        order = pcs[k:] + pcs[:k]
        for start in range(53, 65):
            if start % 12 != order[0]:
                continue
            up = [start]
            for pc in order[1:]:
                up.append(up[-1] + ((pc - up[-1]) % 12 or 12))
            if prev:
                cost = sum(min(abs(a - b) for b in prev[1]) for a in up) + sum(min(abs(a - b) for a in up) for b in prev[1])
            else:
                cost = 0
            cost += abs(sum(up) / len(up) - 62) * 0.3 + (up[-1] - up[0]) * 0.05
            if best is None or cost < best[0]:
                best = (cost, up)
    return bass, best[1]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("chart")
    ap.add_argument("--out", default=None, help="folder for the song (default: next to the chart)")
    a = ap.parse_args()
    head, chords, section, prev = {}, [], None, None
    for line in open(a.chart, encoding="utf-8"):
        line = line.strip()
        m = re.match(r"(title|key|tempo)\s*:\s*(.+)$", line, re.I)
        if m:
            head[m.group(1).lower()] = m.group(2).strip()
            continue
        for tok in re.findall(r"\[[^\]]+\]|[^\s|]+", line):
            if tok[0] == "[":
                section = tok[1:-1].strip()
                continue
            name, pcs, low = parse(tok)
            prev = voice(pcs, low, prev)
            c = {"name": name, "role": "Normal" if chords else "Root", "notes": sorted({prev[0], *prev[1]})}
            if section:
                c["section"], section = section, None
            chords.append(c)
    if "title" not in head or "key" not in head or not chords:
        sys.exit("the chart needs a title:, a key: and some chords")
    key, scale = root_of(head["key"], "the key")
    song = {"name": head["title"], "rootNote": SHARP[key], "scale": "Minor" if scale.strip().lower() in ("m", "minor", "min") else "Major",
            "recordingOctave": 1, "chords": chords}
    tempo = head.get("tempo", "")
    num = re.search(r"\d+", tempo)
    if num:
        song["chordStage"] = {"bpm": int(num.group())}
        print("tempo: %d BPM, from the chart" % int(num.group()))
    else:
        for words, bpm, beat in WORDS:
            if all(w in tempo.lower() for w in words.split()):
                song["chordStage"] = {"bpm": bpm, "beatStyle": beat}
                print('tempo: about %d BPM, an ESTIMATE from "%s" (the chart has no number)' % (bpm, tempo))
                break
        else:
            print("tempo: none in the chart")
    if any("section" in c for c in chords):  # the desktop Chord Stage opens it with the chords laid out on the keys
        song.setdefault("chordStage", {})["songKeys"] = True
    path = os.path.join(a.out or os.path.dirname(os.path.abspath(a.chart)), head["title"].replace("/", "-") + ".progression")
    json.dump({"progression": song}, open(path, "w"), indent=2)
    for c in chords:
        print("%-12s %-10s %s" % (("[%s]" % c["section"]) if "section" in c else "", c["name"], c["notes"]))
    print("wrote", path)


if __name__ == "__main__":
    main()
