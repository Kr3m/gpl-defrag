#!/usr/bin/env python3
# gpl-defrag (from NOTQ3L) TrueType regression fonts. Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
"""Hostile fonts, one for each class of the stb_truetype CVEs, made from numbers here.

    tests/fuzz/ttf_cves.py

Each font goes through stb_truetype alone (tests/fuzz/stb_raw.c), where AddressSanitizer must report the read,
and through the renderer's font loader (the ttf fuzz target), which must refuse it cleanly. A good font is the
control: both read it without a report. make-seeds.py puts the same fonts in the ttf seed corpus.
"""
import os
import re
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "engine", "build", "fuzz")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))


def glyph_a():
    # one contour, three points on the curve: (100,0) (500,0) (300,600)
    g = struct.pack(">hhhhh", 1, 100, 0, 500, 600) + struct.pack(">HH", 2, 0) + bytes([1, 1, 1])
    g += struct.pack(">hhh", 100, 400, -200) + struct.pack(">hhh", 0, 0, 600)
    return g + b"\0" * (len(g) & 1)


def cmap4(code, glyph):
    seg = 2
    end, start, delta = [code, 0xFFFF], [code, 0xFFFF], [(glyph - code) & 0xFFFF, 1]
    body = struct.pack(">HHHHHHH", 4, 16 + 8 * seg, 0, 2 * seg, 4, 1, 0)
    body += struct.pack(">%dH" % seg, *end) + b"\0\0" + struct.pack(">%dH" % seg, *start)
    body += struct.pack(">%dH" % seg, *delta) + struct.pack(">%dH" % seg, 0, 0)
    return struct.pack(">HHHHI", 0, 1, 3, 1, 12) + body


def tables(glyphs=None):
    glyphs = glyphs or [b"", glyph_a()]
    loca, at = [], 0
    for g in glyphs:
        loca.append(at // 2)
        at += len(g)
    loca.append(at // 2)
    head = struct.pack(">IIIIHH", 0x10000, 0x10000, 0, 0x5F0F3CF5, 0, 1000) + b"\0" * 16
    head += struct.pack(">hhhhHHhhh", 0, 0, 600, 800, 0, 8, 2, 0, 0)
    hhea = struct.pack(">Ihhh", 0x10000, 800, -200, 0) + struct.pack(">Hhhhhhh", 600, 0, 0, 600, 1, 0, 0)
    hhea += b"\0" * 8 + struct.pack(">hH", 0, len(glyphs))
    return {
        b"cmap": cmap4(ord("A"), 1),
        b"glyf": b"".join(glyphs),
        b"head": head,
        b"hhea": hhea,
        b"hmtx": b"".join(struct.pack(">Hh", 600, 0) for _ in glyphs),
        b"loca": struct.pack(">%dH" % len(loca), *loca),
        b"maxp": struct.pack(">IH", 0x5000, len(glyphs)),
    }


def font(t, num_tables=None, entry=None, last=None, unpadded=False):
    """the tables in tag order, or with last at the end; entry maps a tag to the (offset, length) written for it"""
    tags = sorted(tag for tag in t if tag != last) + ([last] if last else [])
    data, offsets = b"", {}
    at = 12 + 16 * len(tags)
    for tag in tags:
        offsets[tag] = (at + len(data), len(t[tag]))
        data += t[tag] + (b"" if unpadded and tag == tags[-1] else b"\0" * (-len(t[tag]) % 4))
    out = struct.pack(">IHHHH", 0x10000, num_tables or len(tags), 0, 0, 0)
    for tag in tags:
        off, ln = (entry or {}).get(tag, offsets[tag])
        out += tag + struct.pack(">III", 0, off, ln)
    return out + data


def fonts():
    t = tables()
    good = font(t)

    record = dict(t)
    record[b"cmap"] = struct.pack(">HHHH", 0, 1, 3, 1)

    cff = dict(t)
    del cff[b"glyf"], cff[b"loca"]
    cff[b"CFF "] = b"\x01\x00"

    many = struct.pack(">hhhhh", 1, 0, 0, 100, 100) + struct.pack(">HH", 60000, 0)
    off_curve = struct.pack(">hhhhh", 1, 0, 0, 100, 100) + struct.pack(">HH", 0, 0) + bytes([0]) + struct.pack(">hh", 50, 50) + b"\0"

    return {
        "good.ttf": (good, "control"),
        "cve-2022-25516-directory.ttf": (font(t, num_tables=4000), "CVE-2022-25516: the table directory runs past the file (stbtt__find_table)"),
        "cve-2022-25514-cmap.ttf": (font(t, entry={b"cmap": (len(good), 44)}), "CVE-2022-25514: the cmap lies past the file (ttUSHORT)"),
        "cve-2022-25515-record.ttf": (font(record, last=b"cmap"), "CVE-2022-25515: the file ends inside a cmap encoding record (ttULONG)"),
        "cve-2026-5314-head.ttf": (font(t, entry={b"head": (len(good) - 8, 54)}), "CVE-2026-5314: head runs past the file (stbtt_InitFont_internal)"),
        "cve-2026-5315-cff.otf": (font(cff, last=b"CFF ", unpadded=True), "CVE-2026-5315: a CFF font cut inside its header (stbtt__buf_get8)"),
        "cve-2026-18497-points.ttf": (font(tables([b"", many])), "CVE-2026-18497: an outline claims 60001 points (stbtt__GetGlyphShapeTT)"),
        "cve-2026-18497-off-curve.ttf": (font(tables([b"", off_curve])), "CVE-2026-18497: a contour of one point off the curve (stbtt__GetGlyphShapeTT)"),
    }


def build_raw():
    exe = os.path.join(OUT, "stb_raw")
    os.makedirs(OUT, exist_ok=True)
    subprocess.run(["clang", "-std=gnu11", "-g", "-O1", "-w", "-fsanitize=address,undefined", "-fno-sanitize=shift-base",
                    "-fno-omit-frame-pointer", "-o", exe, os.path.join(ROOT, "tests", "fuzz", "stb_raw.c"), "-lm"], check=True)
    return exe


def run(cmd):
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0:halt_on_error=1", UBSAN_OPTIONS="halt_on_error=1")
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env, check=False)
    text = r.stdout.decode(errors="replace")
    report = next((l.strip() for l in text.splitlines() if "ERROR: AddressSanitizer" in l or "runtime error" in l), "")
    frame = re.search(r"#0 0x[0-9a-f]+ in (\w+)", text)
    if report and frame:
        report = "%s in %s" % (report.split(" on ")[0].split(": ")[-1], frame.group(1))
    return r.returncode, report


def main():
    subprocess.run([sys.executable, os.path.join(ROOT, "tests", "fuzz", "build.py"), "ttf"], check=True)
    raw = build_raw()
    engine = os.path.join(OUT, "fuzz_ttf")
    ok = True
    with tempfile.TemporaryDirectory() as tmp:
        for name, (data, what) in fonts().items():
            path = os.path.join(tmp, name)
            with open(path, "wb") as f:
                f.write(data)
            rc_raw, rep_raw = run([raw, path])
            rc_eng, rep_eng = run([engine, path])
            control = name == "good.ttf"
            good = (rc_raw == 0 and not rep_raw) if control else bool(rep_raw)
            good = good and rc_eng == 0 and not rep_eng
            ok = ok and good
            print("%-30s %s  stb_truetype alone: %s; the game's loader: %s" % (name, "ok" if good else "FAILED",
                  rep_raw or "read cleanly", rep_eng or "no report"))
            print("%32s %s" % ("", what))
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
