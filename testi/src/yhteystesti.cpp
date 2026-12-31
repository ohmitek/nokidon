#include "yhteystesti.h"
#include <QNetworkRequest>
#include <QSslCipher>
#include <QSslConfiguration>
#include <QSslSocket>
#include <QUrl>

Yhteystesti::Yhteystesti(QObject *parent)
    : QObject(parent), m_vastaus(0), m_aikaLoppui(false)
{
    m_ajastin.setSingleShot(true);
    connect(&m_ajastin, SIGNAL(timeout()), this, SLOT(aikakatkaisu()));
}

QString Yhteystesti::ymparisto() const
{
    return QString::fromLatin1("Qt %1, SSL %2, CA-varmenteita %3")
        .arg(QString::fromLatin1(qVersion()))
        .arg(QString::fromLatin1(QSslSocket::supportsSsl() ? "on" : "EI"))
        .arg(QSslSocket::defaultCaCertificates().size());
}

void Yhteystesti::hae(const QString &tunnus, const QString &osoite)
{
    if (m_vastaus)
        return;
    m_tunnus = tunnus;
    m_ssl.clear();
    m_aikaLoppui = false;
    QNetworkRequest pyynto((QUrl(osoite)));
    pyynto.setRawHeader("User-Agent", "E7donTesti/0.1");
    pyynto.setRawHeader("Accept", "application/json");
    m_vastaus = m_nam.get(pyynto);
    connect(m_vastaus, SIGNAL(sslErrors(QList<QSslError>)), this, SLOT(sslVirhe(QList<QSslError>)));
    connect(m_vastaus, SIGNAL(finished()), this, SLOT(loppui()));
    m_ajastin.start(45000);
}

void Yhteystesti::sslVirhe(const QList<QSslError> &virheet)
{
    // Vain kirjataan: ilman ignoreSslErrors()-kutsua Qt katkaisee yhteyden.
    for (int i = 0; i < virheet.size(); ++i)
        m_ssl << virheet.at(i).errorString();
}

void Yhteystesti::aikakatkaisu()
{
    m_aikaLoppui = true;
    if (m_vastaus)
        m_vastaus->abort();
}

void Yhteystesti::loppui()
{
    m_ajastin.stop();
    QNetworkReply *v = m_vastaus;
    m_vastaus = 0;
    if (!v)
        return;
    const int http = v->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    QString virhe;
    if (m_aikaLoppui)
        virhe = QString::fromLatin1("Aikakatkaisu (45 s)");
    else if (v->error() != QNetworkReply::NoError)
        virhe = QString::fromLatin1("%1: %2").arg(int(v->error())).arg(v->errorString());
    const QSslCipher c = v->sslConfiguration().sessionCipher();
    const QString salaus = c.isNull() ? QString() : c.name();
    const QString runko = QString::fromUtf8(v->readAll());
    v->deleteLater();
    emit valmis(m_tunnus, http, virhe, m_ssl.join(QString::fromLatin1("; ")), salaus, runko);
}
