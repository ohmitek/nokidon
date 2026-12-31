#!/usr/bin/env python3
"""Log in on a computer and create nokidon.txt for the phone: ./login.py SERVER"""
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
                               {"User-Agent": "Nokidon/0.11"})
    with urllib.request.urlopen(p, timeout=30) as v:
        return json.load(v)


if len(sys.argv) != 2:
    sys.exit(__doc__)
palvelin = sys.argv[1]
s = laheta(palvelin, "/api/v1/apps", client_name="Nokidon", redirect_uris=OSOITE, scopes=OIKEUDET,
           website="https://github.com/ohmitek/nokidon")
osoite = f"https://{palvelin}/oauth/authorize?" + urllib.parse.urlencode(
    dict(response_type="code", client_id=s["client_id"], redirect_uri=OSOITE, scope=OIKEUDET))
print("Approve Nokidon in the browser:\n" + osoite)
webbrowser.open(osoite)
koodi = input("Code: ").strip()
t = laheta(palvelin, "/oauth/token", grant_type="authorization_code", client_id=s["client_id"],
           client_secret=s["client_secret"], redirect_uri=OSOITE, code=koodi, scope=OIKEUDET)
tiedosto = os.path.expanduser("~/nokidon.txt")
if os.path.exists(tiedosto):
    os.remove(tiedosto)
with os.fdopen(os.open(tiedosto, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w") as f:
    json.dump(dict(palvelin=palvelin, id=s["client_id"], salaisuus=s["client_secret"], avain=t["access_token"],
                   oikeudet=t.get("scope", OIKEUDET)), f)
print(f"Move {tiedosto} to the Installs folder of the phone, then delete it from the computer.")
