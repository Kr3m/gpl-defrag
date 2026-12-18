#!/usr/bin/env python3
# DeFRaG cvar parity: builds the reference table from a DeFRaG cvarlist dump, and compares gpl-defrag's dump with it.
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
#
#   cvars.py reference <defrag console log> <zz-defrag_vm_191.pk3>      > defrag-1.91.31.tsv
#   cvars.py compare <defrag-1.91.31.tsv> <gpl-defrag console log> <report.md>
#
# The console logs come from tests/cvars/run-cvarlist.sh (cvarlist, then cvar_modified for the real defaults).
# A cvar belongs to a DeFRaG module when its name is a string in that module's QVM; the rest are the engine's.

import re
import struct
import sys
import zipfile

FLAG_COLUMNS = "SsURIALC?"
MODULES = ("cgame", "qagame", "ui")
MAX_LOG = 16 << 20
MAX_QVM = 16 << 20


def parse_log(path):
	"""Returns {name: (flags, default)} from a console log with cvarlist and cvar_modified output."""
	with open(path, "rb") as f:
		text = f.read(MAX_LOG).decode("latin-1")
	cvars, defaults = {}, {}
	for line in text.split("\n"):
		line = line.rstrip("\r")
		m = re.match(r'^(.{9}) (\S+) "(.*)", default "(.*)"$', line)
		if m and set(m.group(1)) <= set(" " + FLAG_COLUMNS):
			defaults[m.group(2)] = m.group(4)
			continue
		m = re.match(r'^(.{9}) (\S+) "(.*)"$', line)
		if m and set(m.group(1)) <= set(" " + FLAG_COLUMNS):
			cvars[m.group(2)] = ("".join(c for c in m.group(1) if c != " "), m.group(3))
	return {name: (flags, defaults.get(name, value)) for name, (flags, value) in cvars.items()}


def qvm_strings(pk3, module):
	"""Every printable string of 2+ characters in the data and literal segments of vm/<module>.qvm."""
	with zipfile.ZipFile(pk3) as z:
		info = z.getinfo("vm/%s.qvm" % module)
		if info.file_size > MAX_QVM:
			raise ValueError("%s: QVM too large" % module)
		data = z.read(info)
	if len(data) < 32:
		raise ValueError("%s: not a QVM" % module)
	magic, _, _, _, data_ofs, data_len, lit_len, _ = struct.unpack("<8i", data[:32])
	if magic not in (0x12721444, 0x12721445) or data_ofs < 32 or data_ofs + data_len + lit_len > len(data):
		raise ValueError("%s: bad QVM header" % module)
	segment = data[data_ofs:data_ofs + data_len + lit_len]
	return {s.decode("latin-1").lower() for s in re.findall(rb"[\x20-\x7e]{2,}", segment)}


def clean(value):
	if "\t" in value or "\n" in value:
		value = value.replace("\t", " ").replace("\n", " ")
	if re.match(r"^(/[^/\s]+/\S*|[A-Za-z]:\\.*)$", value):
		return "<path>"
	return value


def reference(log, pk3):
	cvars = parse_log(log)
	strings = {m: qvm_strings(pk3, m) for m in MODULES}
	print("# DeFRaG 1.91.31 cvars: cvarlist of the test-only oDFe running base DeFRaG (tests/cvars/make-reference.sh).")
	print("# name\tflags\tdefault\tmodules (the DeFRaG QVMs that name it, or engine)")
	for name in sorted(cvars, key=str.lower):
		flags, default = cvars[name]
		owners = [m for m in MODULES if name.lower() in strings[m]] or ["engine"]
		print("%s\t%s\t%s\t%s" % (name, flags or "-", clean(default), ",".join(owners)))


def load_reference(path):
	ref = {}
	for line in open(path, encoding="latin-1"):
		if line.startswith("#") or not line.strip():
			continue
		name, flags, default, owners = line.rstrip("\n").split("\t")
		ref[name] = (flags.replace("-", ""), default, owners)
	return ref


def family(name):
	parts = name.split("_")
	return "_".join(parts[:2]) if parts[0] in ("df", "mdd") and len(parts) > 2 else parts[0]


def compare(ref_path, log, report):
	ref = load_reference(ref_path)
	ours = {name.lower(): (name, flags, default) for name, (flags, default) in parse_log(log).items()}
	mod = [n for n in sorted(ref, key=str.lower) if ref[n][2] != "engine"]
	eng = [n for n in sorted(ref, key=str.lower) if ref[n][2] == "engine"]
	missing = [n for n in mod if n.lower() not in ours]
	present = [n for n in mod if n.lower() in ours]
	defaults = [n for n in present if ref[n][1] != "<path>" and ours[n.lower()][2] != ref[n][1]]
	flags = [n for n in present if set(ref[n][0]) - {"?"} != set(ours[n.lower()][1]) - {"?"}]
	eng_missing = [n for n in eng if n.lower() not in ours]

	out = ["# Cvar parity with DeFRaG 1.91.31", ""]
	out.append("DeFRaG's modules name %d cvars: %d are in gpl-defrag, %d missing; of those present, %d have another "
		"default and %d other flags. The engine has %d more, %d of them missing here." % (
		len(mod), len(present), len(missing), len(defaults), len(flags), len(eng), len(eng_missing)))
	out += ["", "## Missing (%d)" % len(missing), ""]
	groups = {}
	for n in missing:
		groups.setdefault(family(n), []).append(n)
	for fam in sorted(groups, key=lambda f: (-len(groups[f]), f)):
		out.append("- **%s** (%d): %s" % (fam, len(groups[fam]), ", ".join("`%s`" % n for n in groups[fam])))
	out += ["", "## Another default (%d)" % len(defaults), "", "| Cvar | DeFRaG | gpl-defrag |", "|---|---|---|"]
	out += ["| `%s` | `%s` | `%s` |" % (n, ref[n][1], ours[n.lower()][2]) for n in defaults]
	out += ["", "## Other flags (%d)" % len(flags), "", "| Cvar | DeFRaG | gpl-defrag |", "|---|---|---|"]
	out += ["| `%s` | %s | %s |" % (n, ref[n][0] or "-", ours[n.lower()][1] or "-") for n in flags]
	out += ["", "## Engine cvars missing here (%d, for information)" % len(eng_missing), ""]
	out.append(", ".join("`%s`" % n for n in eng_missing))
	with open(report, "w") as f:
		f.write("\n".join(out) + "\n")
	print(out[2])
	return 0 if not (missing or defaults or flags) else 1


def main(argv):
	if len(argv) == 4 and argv[1] == "reference":
		reference(argv[2], argv[3])
		return 0
	if len(argv) == 5 and argv[1] == "compare":
		return compare(argv[2], argv[3], argv[4])
	sys.stderr.write(__doc__ or "usage: cvars.py reference <log> <pk3> | compare <tsv> <log> <report.md>\n")
	return 2


if __name__ == "__main__":
	sys.exit(main(sys.argv))
