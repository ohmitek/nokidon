#ifndef KUVAHAKU_H
#define KUVAHAKU_H
#include <QByteArray>
#include <QObject>
#include <QStringList>
#include "tlshaku.h"

// Hakee kuvat valimuistikansioon, uusin pyynto ensin. Kirjautumisavainta ei laheteta kuvapalvelimelle.
class Kuvahaku : public QObject
{
    Q_OBJECT
public:
    explicit Kuvahaku(const QString &kansio, QObject *parent = 0);
    static QString oletuskansio();
    // Palauttaa valmiin tiedoston osoitteen tai tyhjan ja ilmoittaa myohemmin haettu-signaalilla.
    Q_INVOKABLE QString hae(const QString &osoite);
    Q_INVOKABLE void tyhjenna();
    int kattelyja() const { return m_tls.kattelyja(); }
    // Tarkistaa kuvan ja muuttaa WebP:n muotoon, jonka Qt osaa. Tyhja, jos kuva ei kelpaa.
    static QByteArray muunna(const QByteArray &data);
signals:
    void haettu(const QString &haettuOsoite, const QString &haettuTiedosto); // tyhja tiedosto = ei onnistunut
private slots:
    void seuraava();
    void saapui(const QString &tunnus, int http);
private:
    QString polku(const QString &osoite) const;
    void siivoa();
    QString m_kansio, m_nyt;
    QStringList m_jono, m_vialliset;
    TlsHaku m_tls;
};
#endif
