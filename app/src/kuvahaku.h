#ifndef KUVAHAKU_H
#define KUVAHAKU_H
#include <QByteArray>
#include <QObject>
#include <QStringList>
#include "tlshaku.h"

// Fetches images into a cache folder, newest request first. The access token is never sent to image servers.
class Kuvahaku : public QObject
{
    Q_OBJECT
public:
    explicit Kuvahaku(const QString &kansio, QObject *parent = 0);
    static QString oletuskansio();
    // Returns the url of a cached file, or an empty string and later the haettu signal.
    Q_INVOKABLE QString hae(const QString &osoite);
    Q_INVOKABLE void tyhjenna();
    // Saves an image to the gallery of the phone. Falls back to the preview image.
    Q_INVOKABLE void tallenna(const QString &osoite, const QString &esikatselu);
    void asetaTallennuskansio(const QString &k) { m_galleria = k; }
    int kattelyja() const { return m_tls.kattelyja(); }
    // Checks an image and converts WebP to a format Qt can read. Empty if the image is unusable.
    static QByteArray muunna(const QByteArray &data);
signals:
    void tallennettu(bool onnistui, const QString &viesti, const QString &tallennettuTiedosto);
    void haettu(const QString &haettuOsoite, const QString &haettuTiedosto); // empty file = failed
private slots:
    void seuraava();
    void saapui(const QString &tunnus, int http);
    void lataus(const QString &tunnus, int http);
private:
    QString polku(const QString &osoite) const;
    void siivoa();
    static bool pyyda(TlsHaku *t, const QString &osoite);
    void kirjoita(const QByteArray &data, bool pieni);
    QString m_kansio, m_nyt, m_galleria, m_esikatselu;
    bool m_tallentaa;
    TlsHaku m_lataus;
    QStringList m_jono, m_vialliset;
    TlsHaku m_tls;
};
#endif
