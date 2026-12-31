# E7don

Mastodon-sovellus Nokia E7:lle (Symbian Belle, Reborn).

## Rakenne

- `sovellus/` – sovellus (Qt/QML, HTTPS: mbedTLS 3.6.8, WebP: libwebp 1.6.0)
- `konetesti/` – testit tietokoneella: `./konetesti/aja.sh KANSIO`
- `kaanna.sh` – kääntää `.sis`-paketin Dockerissa: `./kaanna.sh sovellus`
- `emojit.py` – tekee emojikuvat
- `kirjaudu.py` – kirjautuminen tietokoneella

## Toiminta

Aikajanat, kuvat, ilmoitukset, keskustelut, profiilit, haku, kyselyt, kirjanmerkit, julkaiseminen kuvineen, vastaukset, tykkäykset ja tehostukset.

Näppäimet: ylös/alas vierittää, R päivittää, N kirjoittaa, I avaa ilmoitukset, H hakee, S tallentaa avatun kuvan, askelpalautin palaa.

Emojit: [Twemoji](https://github.com/jdecked/twemoji), CC-BY 4.0.
