#!/usr/bin/env python3
# gpl-defrag fuzz seeds, from NOTQ3L's tests/fuzz/make-seeds.py. Copyright (C) 2026 Kevin Remisoski (Kr3m).
# GPL-2.0-or-later.
"""Write small valid inputs for each fuzz target into engine/build/fuzz/seeds/<target>/, made from numbers here
(and ffmpeg for the Ogg and WebM ones, a system DejaVu font for the TrueType one, when present), and the hostile
fonts of ttf_cves.py."""
import io
import os
import random
import shutil
import struct
import subprocess
import tempfile
import sys
import zipfile
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ttf_cves  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "engine", "build", "fuzz", "seeds")


def put(target, name, data):
    d = os.path.join(OUT, target)
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, name), "wb") as f:
        f.write(data)


def png(w, h, color_type, depth, interlace=0):
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    ch = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[color_type]
    row = (w * ch * depth + 7) // 8
    raw = b"".join(bytes([y % 5]) + bytes((x * 7 + y) & 255 for x in range(row)) for y in range(h))
    out = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, depth, color_type, 0, 0, interlace))
    if color_type == 3:
        out += chunk(b"PLTE", bytes(range(48)))
    return out + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")


def bsp(version, aligned):
    """a box room: one brush, a node splitting two leafs, a 3x3 patch; unaligned lumps as some compilers leave them"""
    ents = b'{\n"classname" "worldspawn"\n}\n'
    shaders = b"textures/seed".ljust(64, b"\0") + struct.pack("<ii", 0, 1)
    planes = b"".join(struct.pack("<4f", *n, 64.0) for n in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)))
    nodes = struct.pack("<3i3i3i", 0, -1, -2, -64, -64, -64, 64, 64, 64)
    leafs = struct.pack("<12i", 0, 0, 64, -64, -64, 128, 64, 64, 0, 0, 0, 0) + struct.pack("<12i", 0, 0, -64, -64, -64, 64, 64, 64, 0, 1, 0, 1)
    leafsurfs = struct.pack("<i", 0)
    leafbrushes = struct.pack("<i", 0)
    models = struct.pack("<6f4i", -64, -64, -64, 64, 64, 64, 0, 1, 0, 1)
    brushes = struct.pack("<3i", 0, 6, 0)
    sides = b"".join(struct.pack("<2i", i, 0) for i in range(6))
    verts = b"".join(struct.pack("<3f2f2f3f4B", x * 32.0, y * 32.0, 0, 0, 0, 0, 0, 0, 0, 1, 255, 255, 255, 255) for y in range(3) for x in range(3))
    surfs = struct.pack("<12i3f9f2i", 0, -1, 2, 0, 9, 0, 0, -1, 0, 0, 0, 0, *([0.0] * 12), 3, 3)
    lumps = [ents, shaders, planes, nodes, leafs, leafsurfs, leafbrushes, models, brushes, sides, verts, b"", b"", surfs, b"", b"", b""]
    if version == 47:
        lumps.append(b"")
    head = 8 + 8 * len(lumps)
    out, dirs = b"", b""
    for data in lumps:
        if aligned:
            out += bytes(-(head + len(out)) % 4)
        dirs += struct.pack("<ii", head + len(out), len(data))
        out += data
    return b"IBSP" + struct.pack("<i", version) + dirs + out


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    for i, method in enumerate((zipfile.ZIP_DEFLATED, zipfile.ZIP_STORED)):
        b = io.BytesIO()
        with zipfile.ZipFile(b, "w", method) as z:
            z.writestr("maps/a.txt", bytes(range(256)) * 8)
            z.writestr("scripts/a.shader", "textures/a\n{\n\tmap $lightmap\n}\n" * 20)
        put("pk3", "seed%d.pk3" % i, b.getvalue())
    for i, args in enumerate(((8, 8, 6, 8), (16, 4, 2, 8), (7, 5, 3, 4), (9, 9, 0, 16), (8, 8, 4, 8), (13, 11, 6, 8, 1))):
        put("png", "seed%d.png" % i, png(*args))
    try:
        from PIL import Image
        for i, mode in enumerate(("RGB", "L")):
            b = io.BytesIO()
            Image.new(mode, (24, 16), 128 if mode == "L" else (10, 200, 30)).save(b, "JPEG", quality=80, progressive=bool(i))
            put("jpeg", "seed%d.jpg" % i, b.getvalue())
    except ImportError:
        pass
    put("msg", "seed0", bytes([1, 0, 3, 0, 0, 0, 4, 255, 255, 0, 8, 1, 2]) + b"hello\0")
    put("roq", "seed0.roq", struct.pack("<HIH", 0x1084, 0xffffffff, 30) + struct.pack("<HIH", 0x1001, 8, 0) + struct.pack("<HHHH", 16, 16, 8, 8))
    put("vdf", "seed0.vdf", b'"libraryfolders"\n{\n\t"0"\n\t{\n\t\t"path"\t\t"/home/x/.steam"\n\t\t"apps"\n\t\t{\n\t\t\t"282440"\t\t"1"\n\t\t}\n\t}\n}\n')
    put("parse", "seed0", b'textures/a\n{\n\tq3map_sun 1 1 1 100 45 60\n\t{\n\t\tmap $lightmap // c\n\t}\n}\n\\name\\x\\model\\sarge\n/* block */ "quoted string"\n')
    for n in sorted(os.listdir(os.path.join(ROOT, "assets", "hud"))):
        if n.endswith(".cfg"):
            put("shudcfg", n, open(os.path.join(ROOT, "assets", "hud", n), "rb").read())
    put("shudcfg", "seed0.cfg", b'!default { font sansman; fontsize 8 12; }\n# Name { rect 0 0 64 32; color 1 1 1 1; text "x;}"; }\n'
        b'DefragTimer { rect 10 10 20 20; visflags !intermission; }\nvar $x 3\n#comment\n')
    for n in sorted(os.listdir(os.path.join(ROOT, "assets", "hud"))):
        if n.endswith(".cfg"):
            put("shud", n, open(os.path.join(ROOT, "assets", "hud", n), "rb").read() + b"\0" + bytes(range(0, 240, 7)))
    put("shud", "seed0.cfg", b'!default { font sansman; fontsize 8 12; }\n# Name { rect 0 0 64 32; color 1 1 1 1; text "x;}"; }\nScore_NME { rect 10 10 20 20 }\n')
    put("names", "seed0", b'\x24^0Black^*bBlink^*nAnd^*fOn^*aOff^8^9')
    put("names", "seed2", b'\x23^*g14Grad^*r^*s^*o0Edge^*d4Drop^*d^*g1^*o^xY^bZ')
    put("names", "seed1", b'\x08   ^^00 a    b^\x01^')
    # CGAZ: 8 floats, 6 ints, 3 moves, then the 21 mdd_ cvar values (CGAZ's, then the snap HUD's), one per line
    snap = b"0b00011\n0b000\n0\n1\n176 4\n.9 .5 .7 .7\n.05 .05 .05 .15\n.5 .7 .9 .7\n.5 .7 .9 .15\n.5 .7 .9 .7\n.05 .05 .05 .15\n"
    cvars = b"0b1\n0b110\n1\n180 8\n.25 .25 .25 .5\n0 1 0 .5\n0 .25 .25 .5\n1 1 0 .5\n0\n0\n" + snap
    put("cgaz", "seed0", struct.pack("<8f6i3b", 400, 50, 0, 30, 0, 1, 1, 90, 0, 0, 320, 800, 0, 1280, 127, 127, 0) + cvars)
    put("cgaz", "seed1", struct.pack("<8f6i3b", 250, -10, 0, 0, 0, 0.5, 1, 110, 0, 0, 320, 800, 16, 1920, 0, -127, 10) + cvars)
    put("cgaz", "seed2", struct.pack("<8f6i3b", 600, 600, 20, 200, 10, 0.2, 0.9, 120, 0, 0, 320, 800, 8 | 16, 2560, 127, 0, 0)
        + b"1\n0b111\n0\n182 7\n0 0 0 0\n0 1 0 1\n0 1 1 1\n1 0 0 1\n100\n2\n"
        + b"0b11111\n0b111\n0\n1.3\n182 2\n1 1 4 .4\n0 0 0 0\n1 0 0 1\n0 1 0 1\n0 0 1 1\n1 1 1 1\n")
    # demos: each game's gamestate and commands, then snapshots of small random numbers
    rnd = random.Random(1)
    head = {
        "q3": b"0 \\g_gametype\\4\\mapname\\st1\\sv_maxclients\\8\n5 0\n20 baseq3-1\n23 00\n24 a=b:1@\n33 *1\n289 sound/a.wav\n",
        "defrag": b"0 \\g_gametype\\0\\mapname\\st1\\sv_maxclients\\8\\df_promode\\1\n20 defrag-3\n",
        "ta": b"0 \\g_gametype\\5\\mapname\\st1\\sv_maxclients\\8\n1 \\fs_game\\missionpack\n20 baseq3-1\n",
        "cpma": b"0 \\mapname\\st1\\sv_maxclients\\8\n20 cpma-1\n672 \\t\\5\\tl\\10\\sl\\5\\tw\\0\\ts\\900\\td\\0\n710 \\sr\\1\\sb\\2\n",
        "ql": b"0 \\protocol\\91\\g_gametype\\5\\mapname\\st1\\sv_maxclients\\8\n15 0111111\n18 *1\n274 sound/a.wav\n658 00\n",
        "qpub": b"0 \\g_gametype\\9\\mapname\\st1\\sv_maxclients\\8\n20 notq3l-not3w-2\n",
    }
    players = {"ql": 529}
    for name, text in head.items():
        body = text + b"".join(b"%d n\\p%d\\t\\%d\\model\\sarge\\hc\\100\n" % (players.get(name, 544) + i, i, 1 + i % 2) for i in range(3)) + b"\n"
        body += b"cscores 1 0 0 0 5 10 1 0 0 0 0 0 0 0 0 0 0\n" + b"cscores_ca 1 0 0 0 1 5 10 1 0 0 0 0 0 0 0 0 0 0 0\n"
        body += b"cxscores 1 0 5 aaaa 1 0 0 0\n" + b"ctinfo 1 0 1 100 50 5 0\n" + b"ccs 672 \"\\t\\1\"\n" + b'cchat "a"\n'
        for _ in range(4):
            body += b"s" + b"".join(struct.pack("<i", rnd.choice((0, 0, 0, 1, 2, 3, 7, 14, 40, 63, 80, 130))) for _ in range(117)) + b"\x06"
            for n in range(6):
                body += struct.pack("<52i", *([n + 1, rnd.choice((0, 1, 2, 3, 4, 10, 13 + rnd.randrange(90)))]
                                              + [rnd.choice((0, 0, 0, 1, 2, 5, 9, 12, 60, 100, 200)) for _ in range(50)]))
        put("demo", name, body)
    # a demo file: one block, a gamestate of no use, and garbage
    put("demoscan", "seed0", struct.pack("<ii", 1, 16) + bytes(range(16)) + struct.pack("<ii", -1, -1))
    put("bsp", "seed0.bsp", bsp(46, True))
    put("bsp", "seed1.bsp", bsp(47, True))
    put("bsp", "seed2.bsp", bsp(46, False))
    for name, (data, _) in ttf_cves.fonts().items():
        put("ttf", name, data)
    for i, f in enumerate(("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
                           "/usr/share/fonts/truetype/lyx/dsrom10.ttf")):
        if os.path.exists(f):
            put("ttf", "seed%d.ttf" % i, open(f, "rb").read())
    ff = shutil.which("ffmpeg")
    if ff:
        with tempfile.TemporaryDirectory() as t:
            o = os.path.join(t, "a.ogg")
            if subprocess.run([ff, "-nostdin", "-loglevel", "error", "-f", "lavfi", "-i", "sine=f=440:d=0.3", "-c:a", "libvorbis", "-q:a", "0", o]).returncode == 0:
                put("ogg", "seed0.ogg", open(o, "rb").read())
            w = os.path.join(t, "a.webm")
            if subprocess.run([ff, "-nostdin", "-loglevel", "error", "-f", "lavfi", "-i", "testsrc=s=64x48:d=0.2:r=10", "-f", "lavfi",
                               "-i", "sine=d=0.2", "-c:v", "libaom-av1", "-cpu-used", "8", "-c:a", "libopus", "-shortest", w]).returncode == 0:
                put("webm", "seed0.webm", open(w, "rb").read())


if __name__ == "__main__":
    main()
