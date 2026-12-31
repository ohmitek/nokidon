// Ajaa saman verkkokoodin tietokoneella, haut peräkkäin:
// konetesti PALVELIN POLKU ok|varmenne|vaara|luvaton|kuva|linkki [...]
#include <QCoreApplication>
#include <cstdio>
#include "tlshaku.h"

int main(int c, char **v)
{
    QCoreApplication a(c, v);
    if (c < 4 || (c - 1) % 3)
        return 2;
    TlsHaku h;
    int i = 1, virheita = 0;
    auto aloita = [&] {
        if (QString(v[i + 2]) == "vaara")
            h.tarkistaVarmennus("t", v[i]);
        else if (QString(v[i + 2]) == "kuva") // POLKU on kuvatiedosto; vaara avain, joten odotus on 401
            h.lahetaKuva("t", v[i], "/api/v2/media", "file://" + QString(v[i + 1]), "testi", "vaara-avain");
        else
            h.hae("t", v[i], v[i + 1], QString(v[i + 2]) == "luvaton" ? "vaara-avain" : "");
    };
    QObject::connect(&h, &TlsHaku::valmis, [&](const QString &, int http, const QString &virhe,
            const QString &varm, const QString &salaus, int ms, const QString &runko) {
        const QString odotus = v[i + 2];
        const bool ok = odotus == "ok" ? http == 200 && !runko.isEmpty()
                      : odotus == "luvaton" || odotus == "kuva" ? http == 401
                      : odotus == "linkki" ? http == 200 && h.linkki().contains("rel=\"next\"") && h.linkki().contains("max_id=") : http == 0 && !varm.isEmpty();
        printf("%s %s: http=%d %s | %s | %s | %d ms | kattelyja %d\n", ok ? "PASS" : "FAIL", v[i], http,
               qPrintable(virhe), qPrintable(varm), qPrintable(salaus), ms, h.kattelyja());
        virheita += !ok;
        i += 3;
        if (i < c)
            aloita();
        else
            a.exit(virheita ? 1 : 0);
    });
    aloita();
    return a.exec();
}
