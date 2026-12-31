// Runs the network code of the app on a computer, requests in sequence:
// nettest SERVER PATH ok|varmenne|vaara|luvaton|kuva|linkki [...]
#include <QCoreApplication>
#include <QFile>
#include <cstdio>
#include "tlshaku.h"

int main(int c, char **v)
{
    QCoreApplication a(c, v);
    if (c < 4 || (c - 1) % 3)
        return 2;
    TlsHaku h;
    int i = 1, virheita = 0;
    QFile f(":/roots.der"); f.open(QIODevice::ReadOnly); const QByteArray d = f.readAll();
    int n = 0;
    for (int p = 0; p + 4 <= d.size(); ++n) p += 4 + (uchar(d[p + 2]) << 8 | uchar(d[p + 3]));
    printf("%s %d of %d root certificates\n", n > 80 && TlsHaku::juuria() == n ? "PASS" : "FAIL", TlsHaku::juuria(), n);
    virheita += n <= 80 || TlsHaku::juuria() != n;
    auto aloita = [&] {
        if (QString(v[i + 2]) == "vaara")
            h.tarkistaVarmennus("t", v[i]);
        else if (QString(v[i + 2]) == "kuva") // PATH is an image file; wrong token, so 401 is expected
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
