#!/usr/bin/env python3
"""Checks that every text of the app has a Finnish translation and that no translation is unused."""
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent / "app"
qml = {p.name: p.read_text() for p in (root / "qml").iterdir()}
finnish = set(re.findall(r'^    "(.*?)": "', qml.pop("suomi.js"), re.M))
code = "\n".join(qml.values())
used = set(re.findall(r'\btr\("(.*?)"\)', code))
for pair in re.findall(r'\bmaara\([^"]*"(.*?)", "(.*?)"\)', code):
    used |= set(pair)
used |= set(re.findall(r'"(.*?)"', re.search(r"var TEOT = .*", code)[0]))
cpp = "\n".join((root / "src" / f).read_text() for f in ("tlshaku.cpp", "kuvahaku.cpp"))
headers = ("Content", "Host", "User", "Idempotency", "Authorization")
used |= {t.strip() for t in re.findall(r'"([A-Z][a-z][^"]*)"', cpp) if " " in t.strip() or t.strip() in finnish
         if not t.startswith(headers)}
left = [l.strip()[:90] for l in code.splitlines() if re.search(r'"[^"]*[äöÄÖ][^"]*"', l)]
print("missing:", sorted(used - finnish), "unused:", sorted(finnish - used), "not translated:", left)
sys.exit(bool(used - finnish or finnish - used or left))
