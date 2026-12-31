# E7don

Mastodon-sovellus Nokia E7:lle (Symbian Belle, Reborn).

## Rakenne

- `sovellus/` – sovellus (Qt/QML, HTTPS: mbedTLS 3.6.8)
- `konetesti/` – testit tietokoneella: `./konetesti/aja.sh KANSIO`
- `kaanna.sh` – kääntää `.sis`-paketin Dockerissa: `./kaanna.sh sovellus`
- `kirjaudu.py` – kirjautuminen tietokoneella

## Toiminta

Kirjautuminen ja kotiaikajanan lukeminen. Ylös/alas vierittää, R päivittää.
