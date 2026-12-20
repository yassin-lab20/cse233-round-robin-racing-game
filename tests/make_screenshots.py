#!/usr/bin/env python3
"""Render captured terminal output as a PNG image.

Plain log:   make_screenshots.py LOG OUT.png "title" [first_line] [last_line]
ANSI frames: make_screenshots.py --frame N LOG OUT.png "title"
             (picks frame N of a capture made with `script`, e.g. the live
              terminal animation, and strips the escape codes)
"""
import re
import sys
from PIL import Image, ImageDraw, ImageFont

MONO = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
MONO_B = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
SIZE = 15
LINE_H = 21
PAD = 18
BAR_H = 30

BG = (28, 31, 38)
BAR = (43, 48, 59)
FG = (214, 219, 229)
DIM = (128, 138, 156)
GREEN = (126, 214, 132)
YELLOW = (232, 199, 106)
CYAN = (122, 199, 222)
RED = (233, 129, 129)
WHITE = (245, 247, 250)

ANSI = re.compile(r"\x1b\[[0-9;?]*[a-zA-Z]")


def colour_for(line):
    """Return (colour, bold) for one line of captured output."""
    s = line.rstrip()
    if "WINNER" in s or "crossed the finish line" in s:
        return GREEN, True
    if "weather changes" in s or "weather:" in s:
        return CYAN, False
    low = s.lower()
    if "boost zone" in low or "boost x" in low or "short boost" in low:
        return YELLOW, False
    if "breaks down" in low:
        return RED, False
    if "debris" in s or "pits" in s:
        return YELLOW, False
    if s.strip().startswith("round ") and "finished" in s:
        return CYAN, False
    if "====" in s or "Race configuration" in s or "Race summary" in s:
        return WHITE, True
    if s.strip().startswith("last:") or s.strip().startswith("order:"):
        return DIM, False
    if "INVARIANT" in s or "FAILED" in s:
        return RED, True
    if "scheduler grants" in s:
        return CYAN, False
    return FG, False


def frames_from_capture(path):
    """Split a `script` capture into the frames the program repainted."""
    with open(path, "r", errors="replace") as fh:
        raw = fh.read()
    parts = re.split(r"\x1b\[H\x1b\[2J", raw)
    out = []
    for p in parts[1:]:                       # part 0 is everything before frame 1
        text = ANSI.sub("", p)
        lines = [l.rstrip() for l in text.split("\n")]
        while lines and not lines[-1].strip():
            lines.pop()
        out.append(lines)
    return out


def render(lines, out_path, title):
    f = ImageFont.truetype(MONO, SIZE)
    fb = ImageFont.truetype(MONO_B, SIZE)
    ft = ImageFont.truetype(MONO_B, 12)

    longest = max((f.getlength(l) for l in lines), default=200)
    width = int(longest) + 2 * PAD
    height = BAR_H + PAD + LINE_H * len(lines) + PAD

    img = Image.new("RGB", (width, height), BG)
    d = ImageDraw.Draw(img)

    d.rectangle([0, 0, width, BAR_H], fill=BAR)
    for i, c in enumerate([(255, 95, 86), (255, 189, 46), (39, 201, 63)]):
        d.ellipse([12 + i * 20, 10, 24 + i * 20, 22], fill=c)
    tw = ft.getlength(title)
    d.text(((width - tw) / 2, 9), title, font=ft, fill=(190, 197, 210))

    y = BAR_H + PAD - 4
    for line in lines:
        colr, bold = colour_for(line)
        d.text((PAD, y), line, font=(fb if bold else f), fill=colr)
        y += LINE_H

    img.save(out_path)
    print("%s  %dx%d  %d lines" % (out_path, width, height, len(lines)))


def main(argv):
    if argv[1] == "--frame":
        n = int(argv[2])
        capture, out, title = argv[3], argv[4], argv[5]
        frames = frames_from_capture(capture)
        if not frames:
            sys.exit("no frames found in " + capture)
        want = None
        if n >= 1000:                       # 1000+ means "first frame whose
            needle = argv[6]                # last: line contains this text"
            for fr in frames:
                if any(needle in l for l in fr[-3:]):
                    want = fr
                    break
            if want is None:
                want = frames[len(frames) // 2]
        else:
            want = frames[min(n, len(frames)) - 1]
        render(want, out, title)
        return

    log, out, title = argv[1], argv[2], argv[3]
    first = int(argv[4]) if len(argv) > 4 else None
    last = int(argv[5]) if len(argv) > 5 else None
    with open(log, "r", errors="replace") as fh:
        lines = fh.read().split("\n")
    lines = lines[first - 1: last] if first is not None else lines[:last]
    while lines and lines[-1].strip() == "":
        lines.pop()
    render(lines, out, title)


if __name__ == "__main__":
    main(sys.argv)
