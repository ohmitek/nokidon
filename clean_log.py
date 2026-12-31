"""Removes terminal control characters from a build log: clean_log.py FILE"""
import re
import sys

polku = sys.argv[1]
t = open(polku, encoding="utf-8", errors="replace").read()
t = re.sub(r"\x1b\[(\d*)C", lambda m: " " * int(m[1] or 1), t)
t = re.sub(r"\x1b\[[0-9;?]*[A-Za-z]|\x1b\][^\x07]*\x07|[\x00-\x09\x0b-\x1f]", "", t)
open(polku, "w", encoding="utf-8").write(t)
