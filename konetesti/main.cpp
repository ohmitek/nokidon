// Ajaa saman verkkokoodin tietokoneella, haut peräkkäin:
// konetesti PALVELIN POLKU ok|varmenne [PALVELIN POLKU ok|varmenne ...]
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
    QObject::connect(&h, &TlsHaku::valmis, [&](const QString &, int http, const QString &virhe,
            const QString &varm, const QString &salaus, int ms, const QString &runko) {
        const bool ok = QString(v[i + 2]) == "ok" ? http == 200 && !runko.isEmpty()
                                                  : http == 0 && !varm.isEmpty();
        printf("%s %s: http=%d %s | %s | %s | %d ms\n", ok ? "PASS" : "FAIL", v[i], http,
               qPrintable(virhe), qPrintable(varm), qPrintable(salaus), ms);
        virheita += !ok;
        i += 3;
        if (i < c)
            h.hae("t", v[i], v[i + 1]);
        else
            a.exit(virheita ? 1 : 0);
    });
    h.hae("t", v[1], v[2]);
    return a.exec();
}
