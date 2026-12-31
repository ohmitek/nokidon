#!/usr/bin/env python3
"""Writes app/roots.der from the Mozilla root list of this computer (needs p11-kit): ./roots.py

Roots that Mozilla is phasing out are skipped, because the app cannot check their cut-off dates."""
import pathlib
import re
import ssl
import subprocess
import tempfile

PEM = re.compile("-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----", re.S)
MOZILLA = pathlib.Path("/usr/share/ca-certificates/trust-source/mozilla.trust.p11-kit")

with tempfile.TemporaryDirectory() as t:
    subprocess.run(["trust", "extract", "--format=pem-bundle", "--filter=ca-anchors", "--purpose=server-auth",
                    t + "/roots.pem"], check=True)
    trusted = {ssl.PEM_cert_to_DER_cert(p) for p in PEM.findall(pathlib.Path(t, "roots.pem").read_text())}
mozilla = set()
for block in MOZILLA.read_text().split("[p11-kit-object-v1]"):
    pem = PEM.search(block)
    if pem and "nss-mozilla-ca-policy: true" in block and not re.search(r'nss-server-distrust-after: "\d', block):
        mozilla.add(ssl.PEM_cert_to_DER_cert(pem[0]))
roots = sorted(trusted & mozilla)  # leaves out roots added locally to this computer
assert len(roots) > 80 and all(r[:2] == b"\x30\x82" for r in roots)
(pathlib.Path(__file__).resolve().parent / "app/roots.der").write_bytes(b"".join(roots))
print(len(roots), "roots,", sum(map(len, roots)) // 1024, "kB")
