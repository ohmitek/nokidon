#include "kuvahaku.h"
#include <QBuffer>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QTimer>
#include <QUrl>
#include "src/webp/decode.h"

static const int kMaxPikselit = 2500000;
static const qint64 kMaxValimuisti = 25 * 1024 * 1024;

Kuvahaku::Kuvahaku(const QString &kansio, QObject *parent) : QObject(parent), m_kansio(kansio), m_tallentaa(false)
{
    m_lataus.asetaEnimmaiskoko(10 * 1024 * 1024);
    connect(&m_lataus, SIGNAL(valmis(QString,int,QString,QString,QString,int,QString)), this, SLOT(lataus(QString,int)));
    QDir().mkpath(m_kansio);
    siivoa();
    connect(&m_tls, SIGNAL(valmis(QString,int,QString,QString,QString,int,QString)), this, SLOT(saapui(QString,int)));
}

QString Kuvahaku::oletuskansio()
{
#if QT_VERSION < 0x050000
    return QDesktopServices::storageLocation(QDesktopServices::DataLocation) + QString::fromLatin1("/kuvat");
#else
    return QDir::tempPath() + QString::fromLatin1("/e7don-kuvat");
#endif
}

QString Kuvahaku::polku(const QString &osoite) const
{
    return m_kansio + QLatin1Char('/') + QString::fromLatin1(
        QCryptographicHash::hash(osoite.toUtf8(), QCryptographicHash::Sha1).toHex());
}

// Poistaa vanhimmat kuvat, kun valimuisti on liian suuri.
void Kuvahaku::siivoa()
{
    const QFileInfoList l = QDir(m_kansio).entryInfoList(QDir::Files, QDir::Time);
    qint64 koko = 0;
    for (int i = 0; i < l.size(); ++i) {
        koko += l.at(i).size();
        if (koko > kMaxValimuisti)
            QFile::remove(l.at(i).filePath());
    }
}

void Kuvahaku::tyhjenna()
{
    m_jono.clear();
    m_vialliset.clear();
    m_nyt.clear();
    m_tls.peru();
    const QFileInfoList l = QDir(m_kansio).entryInfoList(QDir::Files);
    for (int i = 0; i < l.size(); ++i)
        QFile::remove(l.at(i).filePath());
}

QString Kuvahaku::hae(const QString &osoite)
{
    if (!osoite.startsWith(QString::fromLatin1("https://")) || m_vialliset.contains(osoite))
        return QString();
    const QString p = polku(osoite);
    if (QFile::exists(p))
        return QUrl::fromLocalFile(p).toString();
    if (osoite != m_nyt) {
        m_jono.removeAll(osoite);
        m_jono.append(osoite);
        if (m_jono.size() > 120)
            m_jono.removeFirst();
        QTimer::singleShot(0, this, SLOT(seuraava()));
    }
    return QString();
}

void Kuvahaku::seuraava()
{
    if (!m_nyt.isEmpty() || m_jono.isEmpty())
        return;
    m_nyt = m_jono.takeLast();
    if (!pyyda(&m_tls, m_nyt))
        saapui(m_nyt, 0);
}

bool Kuvahaku::pyyda(TlsHaku *t, const QString &osoite)
{
    const QUrl u = QUrl::fromEncoded(osoite.toUtf8());
    const int alku = osoite.indexOf(QLatin1Char('/'), 8);
    if (!osoite.startsWith(QString::fromLatin1("https://")) || u.host().isEmpty() || alku < 0
        || (u.port() != -1 && u.port() != 443))
        return false;
    t->hae(osoite, u.host(), QString::fromLatin1(osoite.mid(alku).toUtf8().toPercentEncoding("/?&=%+:;,@!$'()*~")));
    return true;
}

void Kuvahaku::tallenna(const QString &osoite, const QString &esikatselu)
{
    if (m_tallentaa)
        return;
    m_tallentaa = true;
    m_esikatselu = esikatselu;
    if (!pyyda(&m_lataus, osoite))
        lataus(osoite, 0);
}

void Kuvahaku::lataus(const QString &, int http)
{
    const QByteArray d = m_lataus.viimeRunko();
    if (http == 200) {
        if (d.startsWith("\xff\xd8\xff") || d.startsWith("\x89PNG") || d.startsWith("GIF8")) {
            kirjoita(d, false);
            return;
        }
        const QByteArray m = muunna(d); // WebP galleriaan sopivaksi
        if (!m.isEmpty()) {
            kirjoita(m, false);
            return;
        }
    }
    QFile f(polku(m_esikatselu));
    const QByteArray pieni = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    if (!pieni.isEmpty()) {
        kirjoita(pieni, true);
        return;
    }
    m_tallentaa = false;
    emit tallennettu(false, QString::fromUtf8("Kuvaa ei saatu ladattua."));
}

void Kuvahaku::kirjoita(const QByteArray &d, bool pieni)
{
    m_tallentaa = false;
    QString k = m_galleria;
    if (k.isEmpty())
        k = QString::fromLatin1(QDir(QString::fromLatin1("E:/")).exists() ? "E:/Images/E7don" : "C:/Data/Images/E7don");
    QDir().mkpath(k);
    const QString paate = QString::fromLatin1(d.startsWith("\x89PNG") ? ".png" : d.startsWith("GIF8") ? ".gif" : ".jpg");
    const QString alku = k + QDateTime::currentDateTime().toString(QString::fromLatin1("/'E7don-'yyyyMMdd-hhmmss"));
    QString nimi = alku + paate;
    for (int i = 2; QFile::exists(nimi); ++i)
        nimi = alku + QString::fromLatin1("-%1").arg(i) + paate;
    QFile f(nimi);
    bool ok = f.open(QIODevice::WriteOnly) && f.write(d) == d.size() && f.flush();
    f.close();
    if (!ok)
        f.remove();
    emit tallennettu(ok, ok ? QString::fromUtf8(pieni ? "Tallennettiin pienempi versio: " : "Kuva tallennettiin: ") + nimi
                            : QString::fromUtf8("Tallennus ei onnistunut. Onko muisti täynnä?"));
}

void Kuvahaku::saapui(const QString &osoite, int http)
{
    if (osoite != m_nyt)
        return;
    m_nyt.clear();
    QString tulos;
    if (http == 200) {
        const QByteArray d = muunna(m_tls.viimeRunko());
        QFile f(polku(osoite));
        if (!d.isEmpty() && f.open(QIODevice::WriteOnly)) {
            const bool ok = f.write(d) == d.size();
            f.close();
            if (ok)
                tulos = QUrl::fromLocalFile(f.fileName()).toString();
            else
                f.remove();
        }
    }
    // Pysyvasti vialliset jatetaan valiin; verkkovirhe (http 0) saa yrittaa myohemmin uudelleen.
    if (tulos.isEmpty() && http != 0)
        m_vialliset.append(osoite);
    emit haettu(osoite, tulos);
    QTimer::singleShot(0, this, SLOT(seuraava()));
}

QByteArray Kuvahaku::muunna(const QByteArray &data)
{
    if (data.startsWith("RIFF") && data.mid(8, 4) == "WEBP") {
        const uint8_t *p = reinterpret_cast<const uint8_t *>(data.constData());
        WebPBitstreamFeatures o;
        if (WebPGetFeatures(p, data.size(), &o) != VP8_STATUS_OK || o.has_animation
            || o.width * o.height > kMaxPikselit)
            return QByteArray();
        QImage k(o.width, o.height, o.has_alpha ? QImage::Format_ARGB32_Premultiplied : QImage::Format_RGB32);
        if (k.isNull())
            return QByteArray();
        k.fill(0xff000000);
        WebPDecoderConfig a;
        if (!WebPInitDecoderConfig(&a))
            return QByteArray();
        a.output.colorspace = o.has_alpha ? MODE_bgrA : MODE_BGRA; // vahapaajarjestys: QImagen ARGB32
        a.output.is_external_memory = 1;
        a.output.u.RGBA.rgba = k.bits();
        a.output.u.RGBA.stride = k.bytesPerLine();
        a.output.u.RGBA.size = size_t(k.bytesPerLine()) * k.height();
        if (WebPDecode(p, data.size(), &a) != VP8_STATUS_OK)
            return QByteArray();
        QByteArray ulos;
        QBuffer b(&ulos);
        b.open(QIODevice::WriteOnly);
        const bool ok = o.has_alpha ? k.save(&b, "PNG", 80) : k.save(&b, "JPG", 85);
        return ok ? ulos : QByteArray();
    }
    QByteArray kopio = data;
    QBuffer b(&kopio);
    b.open(QIODevice::ReadOnly);
    QImageReader r(&b);
    const QByteArray muoto = r.format();
    const QSize koko = r.size();
    if ((muoto != "jpeg" && muoto != "png" && muoto != "gif") || !koko.isValid()
        || qint64(koko.width()) * koko.height() > kMaxPikselit)
        return QByteArray();
    return data;
}
