#!/usr/bin/env python3
"""Kirjaudu tietokoneella ja luo e7don.txt puhelimeen tuotavaksi: ./kirjaudu.py PALVELIN"""
import json
import os
import sys
import urllib.parse
import urllib.request
import webbrowser

OIKEUDET = "read write:statuses write:favourites write:media write:follows write:bookmarks"
OSOITE = "urn:ietf:wg:oauth:2.0:oob"


def laheta(palvelin, polku, **tiedot):
    p = urllib.request.Request(f"https://{palvelin}{polku}", urllib.parse.urlencode(tiedot).encode(),
                               {"User-Agent": "E7don/0.8"})
    with urllib.request.urlopen(p, timeout=30) as v:
        return json.load(v)


if len(sys.argv) != 2:
    sys.exit(__doc__)
palvelin = sys.argv[1]
s = laheta(palvelin, "/api/v1/apps", client_name="E7don", redirect_uris=OSOITE, scopes=OIKEUDET,
           website="https://github.com/ohmitek/e7don")
osoite = f"https://{palvelin}/oauth/authorize?" + urllib.parse.urlencode(
    dict(response_type="code", client_id=s["client_id"], redirect_uri=OSOITE, scope=OIKEUDET))
print("Hyväksy E7don selaimessa:\n" + osoite)
webbrowser.open(osoite)
koodi = input("Koodi: ").strip()
t = laheta(palvelin, "/oauth/token", grant_type="authorization_code", client_id=s["client_id"],
           client_secret=s["client_secret"], redirect_uri=OSOITE, code=koodi, scope=OIKEUDET)
tiedosto = os.path.expanduser("~/e7don.txt")
if os.path.exists(tiedosto):
    os.remove(tiedosto)
with os.fdopen(os.open(tiedosto, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w") as f:
    json.dump(dict(palvelin=palvelin, id=s["client_id"], salaisuus=s["client_secret"], avain=t["access_token"],
                   oikeudet=t.get("scope", OIKEUDET)), f)
print(f"Siirrä {tiedosto} puhelimen Installs-kansioon ja poista se sitten tietokoneelta.")
