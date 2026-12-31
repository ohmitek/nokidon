#include "kuvavalitsin.h"
#include <QBuffer>
#include <QDateTime>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QMap>
#include <QPainter>
#include <QTransform>
#include <QUrl>

static const int kReuna = 1280;

Kuvavalitsin::Kuvavalitsin(const QStringList &kansiot, QObject *parent) : QObject(parent), m_kansiot(kansiot) {}

QStringList Kuvavalitsin::oletuskansiot()
{
    return QStringList() << QString::fromLatin1("E:/Images") << QString::fromLatin1("E:/DCIM")
        << QString::fromLatin1("F:/Images") << QString::fromLatin1("F:/DCIM") << QString::fromLatin1("C:/Data/Images");
}

QStringList Kuvavalitsin::kuvat() const
{
    const QStringList paatteet = QStringList() << QString::fromLatin1("*.jpg") << QString::fromLatin1("*.jpeg")
                                               << QString::fromLatin1("*.png");
    QMap<QString, QString> ajan; // aika + polku -> osoite, vanhin ensin
    for (int i = 0; i < m_kansiot.size(); ++i) {
        QDirIterator d(m_kansiot.at(i), paatteet, QDir::Files | QDir::Readable, QDirIterator::Subdirectories);
        while (d.hasNext() && ajan.size() < 3000) {
            const QString p = d.next();
            ajan.insert(d.fileInfo().lastModified().toString(QString::fromLatin1("yyyyMMddhhmmss")) + p,
                        QUrl::fromLocalFile(p).toString());
        }
    }
    const QStringList l = ajan.values();
    QStringList u;
    for (int i = l.size() - 1; i >= 0 && u.size() < 200; --i)
        u.append(l.at(i));
    return u;
}

// EXIF-suunta 1-8, tai 1 jos sita ei ole.
int Kuvavalitsin::suunta(const QByteArray &d)
{
    const uchar *b = reinterpret_cast<const uchar *>(d.constData());
    const int n = d.size();
    int p = 2;
    while (p + 4 <= n && b[p] == 0xff && b[p + 1] != 0xda) {
        const int koko = (b[p + 2] << 8) | b[p + 3];
        if (b[p + 1] == 0xe1 && d.mid(p + 4, 6) == QByteArray("Exif\0\0", 6)) {
            const int t = p + 10; // TIFF-otsikko
            const int loppu = qMin(n, p + 2 + koko);
            if (t + 8 > loppu)
                return 1;
            const bool pieni = b[t] == 'I';
#define LUE16(k) (pieni ? b[k] | (b[(k) + 1] << 8) : (b[k] << 8) | b[(k) + 1])
            const uint siirto = pieni ? b[t + 4] | (b[t + 5] << 8) | (b[t + 6] << 16) | (uint(b[t + 7]) << 24)
                                      : (uint(b[t + 4]) << 24) | (b[t + 5] << 16) | (b[t + 6] << 8) | b[t + 7];
            if (siirto > 65535 || t + int(siirto) + 2 > loppu)
                return 1;
            const int ifd = t + int(siirto);
            const int maara = LUE16(ifd);
            for (int i = 0; i < maara; ++i) {
                const int r = ifd + 2 + i * 12;
                if (r + 12 > loppu)
                    break;
                if (LUE16(r) == 0x0112) {
                    const int s = LUE16(r + 8);
                    return s >= 1 && s <= 8 ? s : 1;
                }
            }
#undef LUE16
            return 1;
        }
        p += 2 + koko;
    }
    return 1;
}

QByteArray Kuvavalitsin::valmistele(const QString &osoite)
{
    QFile f(QUrl(osoite).toLocalFile());
    if (!f.open(QIODevice::ReadOnly))
        return QByteArray();
    const int s = suunta(f.read(128 * 1024));
    f.seek(0);
    QImageReader r(&f);
#if QT_VERSION >= 0x050500
    r.setAutoTransform(false);
#endif
    QSize koko = r.size();
    if (!koko.isValid())
        return QByteArray();
    if (koko.width() > kReuna || koko.height() > kReuna) {
        koko.scale(kReuna, kReuna, Qt::KeepAspectRatio);
        r.setScaledSize(koko);
    }
    QImage k = r.read();
    if (k.isNull())
        return QByteArray();
    if (s > 1) {
        QTransform t;
        if (s == 5 || s == 6 || s == 7 || s == 8)
            t.rotate(s == 5 || s == 6 ? 90 : 270);
        else if (s == 3 || s == 4)
            t.rotate(180);
        k = k.transformed(t);
        if (s == 2 || s == 4 || s == 5 || s == 7)
            k = k.mirrored(true, false);
    }
    // Uusi kuva: lapinakyvyys valkoiseksi, eika alkuperaisia metatietoja jaa mukaan.
    QImage puhdas(k.size(), QImage::Format_RGB32);
    if (puhdas.isNull())
        return QByteArray();
    puhdas.fill(0xffffffff);
    QPainter m(&puhdas);
    m.drawImage(0, 0, k);
    m.end();
    QByteArray ulos;
    QBuffer b(&ulos);
    b.open(QIODevice::WriteOnly);
    return puhdas.save(&b, "JPG", 85) ? ulos : QByteArray();
}
