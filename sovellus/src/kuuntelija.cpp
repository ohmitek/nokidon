#include "kuuntelija.h"
#include <QHostAddress>
#include <QList>

Kuuntelija::Kuuntelija(QObject *parent) : QObject(parent)
#ifndef E7DON_KONETESTI
    , m_ikkuna(0)
#endif
{
    connect(&m_palvelin, SIGNAL(newConnection()), this, SLOT(yhteys()));
}

QString Kuuntelija::aloita(const QString &tila)
{
    m_palvelin.close();
    m_tila = tila.toLatin1();
    if (m_tila.isEmpty() || !m_palvelin.listen(QHostAddress(QHostAddress::LocalHost), 0))
        return QString();
    return QString::fromLatin1("http://127.0.0.1:%1/").arg(m_palvelin.serverPort());
}

void Kuuntelija::lopeta()
{
    m_palvelin.close();
    m_tila.clear();
}

void Kuuntelija::yhteys()
{
    while (QTcpSocket *s = m_palvelin.nextPendingConnection()) {
        connect(s, SIGNAL(readyRead()), this, SLOT(data()));
        connect(s, SIGNAL(disconnected()), s, SLOT(deleteLater()));
    }
}

void Kuuntelija::data()
{
    QTcpSocket *s = qobject_cast<QTcpSocket *>(sender());
    if (!s || (!s->canReadLine() && s->bytesAvailable() < 8192))
        return;
    const QByteArray rivi = s->readLine(8192);
    disconnect(s, SIGNAL(readyRead()), this, SLOT(data()));
    QByteArray saatu, tila;
    const QList<QByteArray> osat = rivi.split(' ');
    const int k = osat.size() > 1 ? osat.at(1).indexOf('?') : -1;
    if (k >= 0) {
        const QList<QByteArray> parit = osat.at(1).mid(k + 1).split('&');
        for (int i = 0; i < parit.size(); ++i) {
            if (parit.at(i).startsWith("code="))
                saatu = QByteArray::fromPercentEncoding(parit.at(i).mid(5));
            else if (parit.at(i).startsWith("state="))
                tila = parit.at(i).mid(6);
        }
    }
    const bool ok = !saatu.isEmpty() && !m_tila.isEmpty() && tila == m_tila;
    s->write(QByteArray("HTTP/1.1 ") + (ok ? "200 OK" : "404 Not Found")
             + "\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n\r\n<h1>"
             + (ok ? "Valmis. Palaa E7don-sovellukseen." : "Kirjautuminen ei onnistunut.") + "</h1>");
    s->disconnectFromHost();
    if (!ok)
        return;
    lopeta();
#ifndef E7DON_KONETESTI
    if (m_ikkuna) {
        m_ikkuna->raise();
        m_ikkuna->activateWindow();
    }
#endif
    emit koodi(QString::fromLatin1(saatu));
}
