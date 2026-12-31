#include "apu.h"
#include <QDesktopServices>
#include <QDir>
#include <QFile>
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
    // Symbianissa C:\private\<UID>, johon muut sovellukset eivat paase.
    const QString k = QDesktopServices::storageLocation(QDesktopServices::DataLocation);
#else
    const QString k = QDir::tempPath();
#endif
    QDir().mkpath(k);
    return k + QString::fromLatin1("/e7don.ini");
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
    m_asetukset.clear();
    m_asetukset.sync();
}

void Apu::avaaSelain(const QString &osoite) const
{
    QDesktopServices::openUrl(QUrl::fromEncoded(osoite.toUtf8()));
}

QString Apu::tuoKirjautuminen() const
{
    const QStringList paikat = QStringList() << QString::fromLatin1("E:/Installs/e7don.txt")
        << QString::fromLatin1("E:/e7don.txt") << QString::fromLatin1("F:/e7don.txt");
    for (int i = 0; i < paikat.size(); ++i) {
        QFile f(paikat.at(i));
        if (f.size() > 4096 || !f.open(QIODevice::ReadOnly))
            continue;
        const QString t = QString::fromUtf8(f.readAll());
        f.close();
        f.remove(); // Tunnus ei saa jaada massamuistiin.
        return t;
    }
    return QString();
}

QString Apu::teksti(const QString &html)
{
    QString t = html;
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
    return t.trimmed();
}
