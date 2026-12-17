#!/usr/bin/env python3
# Pack a folder of gpl-defrag's own files into a pk3, byte for byte reproducible.
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
#
# usage: pack-pk3.py <source folder> <output.pk3>

import os
import sys
import zipfile

REFUSED = {".qvm", ".dll", ".so", ".dylib", ".exe", ".pk3", ".bsp", ".aas"}
STAMP = (2026, 1, 1, 0, 0, 0)


def files_of(src):
    out = []
    for dirpath, dirnames, filenames in os.walk(src):
        dirnames.sort()
        if os.path.relpath(dirpath, src).replace(os.sep, "/") == "models/players":
            # the player picker finds a model by its folder's own entry
            out += [("models/players/%s/" % d, None) for d in dirnames]
        for name in sorted(filenames):
            path = os.path.join(dirpath, name)
            if os.path.islink(path):
                sys.exit("pack-pk3: %s is a link; only real files are packed" % path)
            rel = os.path.relpath(path, src).replace(os.sep, "/")
            if os.path.splitext(name)[1].lower() in REFUSED:
                sys.exit("pack-pk3: refusing %s" % rel)
            out.append((rel, path))
    return out


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: pack-pk3.py <source folder> <output.pk3>")
    src, dst = sys.argv[1], sys.argv[2]
    refs = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tmp")
    real = os.path.realpath(src) + os.sep
    if os.path.isdir(refs):
        for name in os.listdir(refs):
            if real.startswith(os.path.realpath(os.path.join(refs, name)) + os.sep):
                sys.exit("pack-pk3: refusing to pack from the reference tmp/%s" % name)
    entries = files_of(src)
    if not entries:
        sys.exit("pack-pk3: %s is empty" % src)
    os.makedirs(os.path.dirname(dst) or ".", exist_ok=True)
    tmp = dst + ".part"
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for rel, path in entries:
            info = zipfile.ZipInfo(rel, STAMP)
            if path is None:
                info.external_attr = 0o40755 << 16 | 0x10
                z.writestr(info, b"")
                continue
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            with open(path, "rb") as f:
                z.writestr(info, f.read())
    os.replace(tmp, dst)


if __name__ == "__main__":
    main()
