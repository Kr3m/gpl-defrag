#!/usr/bin/env python3
# gpl-defrag known-vulnerability check, from NOTQ3L's scripts/vuln-check.py. Copyright (C) 2026 Kevin Remisoski
# (Kr3m). GPL-2.0-or-later.
"""Look up every component of packaging/components.json in the NVD and hold each CVE against packaging/vex.json.

    scripts/vuln-check.py              # query the NVD (cached in build/vuln/ for a day), then check
    scripts/vuln-check.py --offline    # check against the cache only
    scripts/vuln-check.py --list       # print the CVEs that reach the versions in use, and check nothing

A component is looked up by every CVE the NVD files under the vendor and product of its `cpe` and of each entry of
`nvd_cpes` (other names the NVD gives the same code), and by keyword for `nvd_keywords` (CVEs not yet analysed).
A CVE whose affected versions all lie before the version in use is counted as fixed upstream; every other one,
and every one the NVD has not analysed, needs an entry in vex.json. A version of `*` in a cpe means the version
cannot be compared (a fork): every CVE of that product needs an entry.

Exit 1 when a CVE has no entry, or its entry's state is `exploitable` or `in_triage`. Only component names and
versions are sent; set NVD_API_KEY to be allowed more requests a minute.
"""
import argparse
import hashlib
import json
import os
import re
import sys
import time
import urllib.parse
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
TABLE = os.path.join(ROOT, "packaging", "components.json")
VEX = os.path.join(ROOT, "packaging", "vex.json")
CACHE = os.path.join(ROOT, "engine", "build", "vuln")
API = "https://services.nvd.nist.gov/rest/json/cves/2.0"
OPEN = ("exploitable", "in_triage")
DAY = 86400


def query(params, offline):
    tag = json.dumps(params, sort_keys=True)
    path = os.path.join(CACHE, hashlib.sha256(tag.encode()).hexdigest()[:24] + ".json")
    if os.path.exists(path) and (offline or time.time() - os.path.getmtime(path) < DAY):
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    if offline:
        raise SystemExit("vuln-check: no cached answer for %s; run without --offline" % tag)
    key = os.environ.get("NVD_API_KEY", "")
    rows, start = [], 0
    while True:
        q = urllib.parse.urlencode(dict(params, startIndex=start, resultsPerPage=2000))
        req = urllib.request.Request(API + "?" + q, headers={"User-Agent": "vuln-check", **({"apiKey": key} if key else {})})
        for attempt in range(5):
            try:
                with urllib.request.urlopen(req, timeout=60) as r:
                    page = json.load(r)
                break
            except OSError as e:
                if attempt == 4:
                    raise SystemExit("vuln-check: the NVD did not answer for %s: %s" % (tag, e))
                time.sleep(10 * (attempt + 1))
        time.sleep(0.8 if key else 6.5)
        rows += [v["cve"] for v in page.get("vulnerabilities", [])]
        start += page.get("resultsPerPage", 0)
        if not page.get("resultsPerPage") or start >= page.get("totalResults", 0):
            break
    os.makedirs(CACHE, exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(rows, f)
    return rows


def vkey(v):
    """'1.2.13' < '1.3' < '9c' < '9d' < '10'"""
    return [(0, int(t), "") if t.isdigit() else (1, 0, t) for t in re.findall(r"\d+|[a-z]+", v.lower())]


def within(ver, m):
    """does cpeMatch m cover version ver"""
    cv = m["criteria"].split(":")[5]
    if cv not in ("*", "-"):
        return vkey(cv) == vkey(ver)
    if cv == "-":
        return True
    k = vkey(ver)
    if "versionStartIncluding" in m and k < vkey(m["versionStartIncluding"]):
        return False
    if "versionStartExcluding" in m and k <= vkey(m["versionStartExcluding"]):
        return False
    if "versionEndIncluding" in m and k > vkey(m["versionEndIncluding"]):
        return False
    if "versionEndExcluding" in m and k >= vkey(m["versionEndExcluding"]):
        return False
    return True


def matches(cve, product):
    return [m for cf in cve.get("configurations", []) for n in cf.get("nodes", []) for m in n.get("cpeMatch", [])
            if m.get("vulnerable") and ":".join(m["criteria"].split(":")[3:5]) == product]


def reaches(cve, product, ver):
    """None: the NVD names other products only; else whether the version in use is affected"""
    ms = matches(cve, product)
    if not cve.get("configurations"):
        return True
    if not ms:
        return None
    return ver == "*" or any(within(ver, m) for m in ms)


def description(cve):
    return next((d["value"] for d in cve.get("descriptions", []) if d.get("lang") == "en"), "")


def main():
    ap = argparse.ArgumentParser(description="Check gpl-defrag's components against the NVD and packaging/vex.json.")
    ap.add_argument("--offline", action="store_true")
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args()
    with open(TABLE, encoding="utf-8") as f:
        comps = json.load(f)["components"]
    with open(VEX, encoding="utf-8") as f:
        vex = {(v["id"], v["component"]): v for v in json.load(f)["vulnerabilities"]}
    found, fixed = {}, set()
    for c in comps:
        for cpe in ([c["cpe"]] if c.get("cpe") else []) + c.get("nvd_cpes", []):
            parts = cpe.split(":")
            product, ver = ":".join(parts[3:5]), parts[5]
            for cve in query({"virtualMatchString": ":".join(parts[:5])}, a.offline):
                hit = reaches(cve, product, ver)
                if hit:
                    found.setdefault((cve["id"], c["name"]), cve)
                elif hit is False:
                    fixed.add((cve["id"], c["name"]))
        for word in c.get("nvd_keywords", []):
            for cve in query({"keywordSearch": word}, a.offline):
                if not cve.get("configurations"):
                    found.setdefault((cve["id"], c["name"]), cve)
    fixed -= set(found)
    if a.list:
        for (cve, name), row in sorted(found.items(), key=lambda kv: (kv[0][1], kv[0][0])):
            print("%-16s %-14s %s  %s" % (cve, name, row.get("published", "")[:10], description(row)[:400].replace("\n", " ")))
        print("%d reach the versions in use; %d more were fixed upstream before them" % (len(found), len(fixed)))
        return
    bad = 0
    for (cve, name), row in sorted(found.items(), key=lambda kv: (kv[0][1], kv[0][0])):
        v = vex.get((cve, name))
        state = v["state"] if v else "MISSING"
        bad += state in OPEN or not v
        print("%-16s %-14s %s" % (cve, name, state))
    for cve, name in sorted(k for k in vex if k not in found):
        print("%-16s %-14s %s (in vex.json, no longer reported)" % (cve, name, vex[(cve, name)]["state"]))
    print("vuln-check: %d CVEs reach the versions in use, %d open or unrecorded; %d older ones were fixed upstream"
          % (len(found), bad, len(fixed)))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
