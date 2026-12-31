#ifndef KUVAVALITSIN_H
#define KUVAVALITSIN_H
#include <QByteArray>
#include <QObject>
#include <QStringList>

// Luettelee puhelimen kuvat ja pienentaa valitun kuvan lahetysta varten.
class Kuvavalitsin : public QObject
{
    Q_OBJECT
public:
    explicit Kuvavalitsin(const QStringList &kansiot, QObject *parent = 0);
    static QStringList oletuskansiot();
    Q_INVOKABLE QStringList kuvat() const; // file-osoitteet, uusin ensin
    // JPEG ilman EXIF-tietoja (myos sijainti jaa pois), oikein pain. Tyhja, jos ei onnistu.
    static QByteArray valmistele(const QString &osoite);
    static int suunta(const QByteArray &jpeg);
private:
    QStringList m_kansiot;
};
#endif
