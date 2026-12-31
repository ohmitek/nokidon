#include "apu.h"
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QMap>
#include <QRegExp>
#include <QStringList>
#include <QUrl>

Apu::Apu(const QString &tiedosto, QObject *parent)
    : QObject(parent), m_asetukset(tiedosto, QSettings::IniFormat)
{
}

QString Apu::oletustiedosto()
{
#if QT_VERSION < 0x050000
    // On Symbian C:\private\<UID>, which other apps cannot read.
    const QString k = QDesktopServices::storageLocation(QDesktopServices::DataLocation);
#else
    const QString k = QDir::tempPath();
#endif
    QDir().mkpath(k);
    const QString uusi = k + QString::fromLatin1("/nokidon.ini");
    // Until 0.10 the app was called E7don: keep its login and settings.
    const QString vanha = k + QString::fromLatin1("/e7don.ini");
    if (!QFile::exists(uusi) && QFile::exists(vanha) && !QFile::rename(vanha, uusi))
        return vanha;
    return uusi;
}

QString Apu::lue(const QString &avain) const
{
    return m_asetukset.value(avain).toString();
}

bool Apu::tallenna(const QString &avain, const QString &arvo)
{
    m_asetukset.setValue(avain, arvo);
    m_asetukset.sync();
    return m_asetukset.status() == QSettings::NoError;
}

void Apu::unohdaKaikki()
{
    const char *const pysyvat[] = { "kieli", "teema", "edellinen" };
    QStringList arvot;
    for (int i = 0; i < 3; ++i)
        arvot.append(lue(QString::fromLatin1(pysyvat[i])));
    m_asetukset.clear();
    for (int i = 0; i < 3; ++i)
        if (!arvot.at(i).isEmpty())
            m_asetukset.setValue(QString::fromLatin1(pysyvat[i]), arvot.at(i));
    m_asetukset.sync();
}

void Apu::avaaSelain(const QString &osoite) const
{
    QDesktopServices::openUrl(QUrl::fromEncoded(osoite.toUtf8()));
}

QString Apu::tuoKirjautuminen() const
{
    const QStringList paikat = QStringList() << QString::fromLatin1("E:/Installs/nokidon.txt")
        << QString::fromLatin1("E:/nokidon.txt") << QString::fromLatin1("F:/nokidon.txt");
    for (int i = 0; i < paikat.size(); ++i) {
        QFile f(paikat.at(i));
        if (f.size() > 4096 || !f.open(QIODevice::ReadOnly))
            continue;
        const QString t = QString::fromUtf8(f.readAll());
        f.close();
        f.remove(); // The token must not stay on mass storage.
        return t;
    }
    return QString();
}

QString Apu::linkit(const QString &html)
{
    QStringList u;
    QRegExp a(QString::fromLatin1("<a\\s([^>]*)>"), Qt::CaseInsensitive);
    QRegExp osoite(QString::fromLatin1("href=\"([^\"]*)\""), Qt::CaseInsensitive);
    QRegExp ohita(QString::fromLatin1("class=\"[^\"]*(mention|hashtag)|rel=\"[^\"]*\\btag\\b"), Qt::CaseInsensitive);
    for (int p = 0; (p = a.indexIn(html, p)) >= 0; p += a.matchedLength()) {
        const QString m = a.cap(1);
        if (ohita.indexIn(m) >= 0 || osoite.indexIn(m) < 0)
            continue;
        QString o = osoite.cap(1);
        o.replace(QString::fromLatin1("&amp;"), QString::fromLatin1("&"));
        const bool verkko = o.startsWith(QString::fromLatin1("https://"), Qt::CaseInsensitive)
                         || o.startsWith(QString::fromLatin1("http://"), Qt::CaseInsensitive);
        if (verkko && !o.contains(QRegExp(QString::fromLatin1("\\s"))) && !u.contains(o))
            u.append(o);
    }
    return u.join(QString::fromLatin1("\n"));
}

QString Apu::teksti(const QString &html)
{
    QString t = html;
    // Mastodon marks the parts of a long address to hide.
    t.remove(QRegExp(QString::fromLatin1("<span class=\"invisible\">[^<]*</span>")));
    t.replace(QRegExp(QString::fromLatin1("<span class=\"ellipsis\">([^<]*)</span>")), QString::fromLatin1("\\1..."));
    t.replace(QRegExp(QString::fromLatin1("<br\\s*/?>"), Qt::CaseInsensitive), QString::fromLatin1("\n"));
    t.replace(QRegExp(QString::fromLatin1("</p>\\s*<p[^>]*>"), Qt::CaseInsensitive), QString::fromLatin1("\n\n"));
    t.replace(QRegExp(QString::fromLatin1("<li[^>]*>"), Qt::CaseInsensitive), QString::fromLatin1("\n- "));
    t.remove(QRegExp(QString::fromLatin1("<[^>]*>")));
    QRegExp numero(QString::fromLatin1("&#(x?)([0-9a-fA-F]{1,6});"));
    int p = 0;
    while ((p = numero.indexIn(t, p)) >= 0) {
        bool ok = false;
        const uint k = numero.cap(2).toUInt(&ok, numero.cap(1).isEmpty() ? 10 : 16);
        const QString m = ok && k >= 32 && k < 0x110000 ? QString::fromUcs4(&k, 1) : QString();
        t.replace(p, numero.matchedLength(), m);
        p += m.size();
    }
    t.replace(QString::fromLatin1("&lt;"), QString::fromLatin1("<"));
    t.replace(QString::fromLatin1("&gt;"), QString::fromLatin1(">"));
    t.replace(QString::fromLatin1("&quot;"), QString::fromLatin1("\""));
    t.replace(QString::fromLatin1("&apos;"), QString::fromLatin1("'"));
    t.replace(QString::fromLatin1("&nbsp;"), QString::fromLatin1(" "));
    t.replace(QString::fromLatin1("&amp;"), QString::fromLatin1("&"));
    return siivoa(t).trimmed();
}

static uint merkki(const QString &t, int i, int *pituus)
{
    if (t.at(i).isHighSurrogate() && i + 1 < t.size() && t.at(i + 1).isLowSurrogate()) {
        *pituus = 2;
        return QChar::surrogateToUcs4(t.at(i), t.at(i + 1));
    }
    *pituus = 1;
    return t.at(i).unicode();
}

QString Apu::siivoa(const QString &t)
{
    QString u;
    u.reserve(t.size());
    int n;
    for (int i = 0; i < t.size(); i += n) {
        const uint k = merkki(t, i, &n);
        if (k >= 0x1d400 && k <= 0x1d7ff)
            u += t.mid(i, n).normalized(QString::NormalizationForm_KC);
        else if (k == 0x200b || k == 0x200c || k == 0x200e || k == 0x200f || k == 0x2060 || k == 0xfeff
                 || (k >= 0x202a && k <= 0x202e) || (k >= 0x2066 && k <= 0x2069) || k == 0xfe0e)
            continue;
        else
            u += t.mid(i, n);
    }
    return u;
}

// Longest emoji at i: returns the image name and characters used.
static QString etsiEmoji(const QString &t, int i, int *kulutettu)
{
    int n;
    const uint eka = merkki(t, i, &n);
    const uint seuraava = i + n < t.size() ? t.at(i + n).unicode() : 0;
    const bool kuvana = seuraava == 0xfe0f;
    if (eka < 0x80 ? !(kuvana || seuraava == 0x20e3) : eka < 0x203c && !kuvana)
        return QString();
    QString nimi, paras;
    int p = i;
    for (int osa = 0; osa < 10 && p < t.size(); ++osa) {
        const uint k = merkki(t, p, &n);
        if (k < 0x80 && osa > 0)
            break;
        p += n;
        const bool savy = k >= 0x1f3fb && k <= 0x1f3ff && osa > 0;
        if (k != 0xfe0f && !savy)
            nimi += (nimi.isEmpty() ? QString() : QString(QLatin1Char('-'))) + QString::number(k, 16);
        if (QFile::exists(QString::fromLatin1(":/e/") + nimi + QString::fromLatin1(".png"))) {
            paras = nimi;
            *kulutettu = p - i;
        }
    }
    return paras;
}

QString Apu::emojit(const QString &t, const QString &hymiot)
{
    QMap<QString, QString> omat;
    const QStringList rivit = hymiot.split(QLatin1Char('\n'), QString::SkipEmptyParts);
    for (int i = 0; i < rivit.size(); ++i) {
        const int v = rivit.at(i).indexOf(QLatin1Char(' '));
        QString osoite = rivit.at(i).mid(v + 1);
        // Only cached files, no network addresses.
        if (v > 0 && osoite.startsWith(QString::fromLatin1("file:")))
            omat.insert(rivit.at(i).left(v), osoite.replace(QLatin1Char('"'), QString::fromLatin1("%22")));
    }
    QString u;
    bool loytyi = false;
    int n;
    for (int i = 0; i < t.size(); i += n) {
        if (!omat.isEmpty() && t.at(i) == QLatin1Char(':')) {
            const int l = t.indexOf(QLatin1Char(':'), i + 1);
            const QString osoite = l > i ? omat.value(t.mid(i + 1, l - i - 1)) : QString();
            if (!osoite.isEmpty()) {
                u += QString::fromLatin1("<img src=\"") + osoite + QString::fromLatin1("\" width=\"22\" height=\"22\">");
                n = l - i + 1;
                loytyi = true;
                continue;
            }
        }
        const QString e = etsiEmoji(t, i, &n);
        if (!e.isEmpty()) {
            u += QString::fromLatin1("<img src=\"qrc:/e/") + e + QString::fromLatin1(".png\" width=\"22\" height=\"22\">");
            loytyi = true;
            continue;
        }
        const uint k = merkki(t, i, &n);
        if (k == '<') u += QString::fromLatin1("&lt;");
        else if (k == '>') u += QString::fromLatin1("&gt;");
        else if (k == '&') u += QString::fromLatin1("&amp;");
        else if (k == '\n') u += QString::fromLatin1("<br>");
        else if (k == 0xfe0f || k == 0x200d) continue;
        else u += t.mid(i, n);
    }
    return loytyi ? u : QString();
}
