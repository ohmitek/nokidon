# E7don

Mastodon-sovellus Nokia E7:lle (Symbian Belle, Reborn). Kesken: nyt mukana on vain yhteystesti.

## Rakenne

- `testi/` – yhteystesti (Qt/QML, HTTPS: mbedTLS 3.6.8)
- `konetesti/` – samat verkkotestit tietokoneella
- `kaanna.sh` – kääntää `.sis`-paketin Dockerissa

## Toiminta

Testi hakee Mastodon-palvelimen tiedot HTTPS:llä ja tarkistaa, että virheellinen varmenne hylätään.

Kääntö: `./kaanna.sh testi` → `out/testi/E7donTesti.sis`
