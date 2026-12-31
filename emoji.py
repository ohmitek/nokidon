#!/usr/bin/env python3
"""Makes small emojis from Twemoji images: ./emoji.py TWEMOJI/assets/72x72 (needs ImageMagick)"""
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

lahde = pathlib.Path(sys.argv[1])
kohde = pathlib.Path(__file__).resolve().parent / "app" / "e"
shutil.rmtree(kohde, ignore_errors=True)
kohde.mkdir()
with tempfile.TemporaryDirectory() as t:
    for f in lahde.glob("*.png"):
        osat = f.stem.split("-")
        if any(re.fullmatch("1f3f[b-f]", o) for o in osat) and len(osat) > 1:
            continue  # skin tones are shown as the base version
        shutil.copy(f, pathlib.Path(t) / ("-".join(o for o in osat if o != "fe0f") + ".png"))
    kuvat = sorted(str(p) for p in pathlib.Path(t).glob("*.png"))
    subprocess.run(["magick", "mogrify", "-path", str(kohde), "-resize", "22x22", "-strip", "-colors", "48",
                    "-define", "png:compression-level=9", "-format", "png", *kuvat], check=True)
nimet = sorted(p.name for p in kohde.glob("*.png"))
(kohde.parent / "emojit.qrc").write_text('<RCC><qresource prefix="/">\n' + "".join(f"<file>e/{n}</file>\n" for n in nimet) + "</qresource></RCC>\n")
print(len(nimet), "emojis,", sum((kohde / n).stat().st_size for n in nimet) // 1024, "kB")
