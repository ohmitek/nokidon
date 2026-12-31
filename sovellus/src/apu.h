#ifndef APU_H
#define APU_H
#include <QObject>
#include <QSettings>
#include <QString>

// Asetukset sovelluksen yksityisessa kansiossa seka pienet apufunktiot QML:lle.
class Apu : public QObject
{
    Q_OBJECT
public:
    explicit Apu(const QString &asetustiedosto, QObject *parent = 0);
    static QString oletustiedosto();
    Q_INVOKABLE QString lue(const QString &avain) const;
    Q_INVOKABLE bool tallenna(const QString &avain, const QString &arvo);
    Q_INVOKABLE void unohdaKaikki();
    Q_INVOKABLE void avaaSelain(const QString &osoite) const;
    Q_INVOKABLE QString tuoKirjautuminen() const;
    Q_INVOKABLE static QString teksti(const QString &html);
    // Julkaisun linkkien osoitteet riveittain, ilman mainintoja ja aihetunnisteita.
    Q_INVOKABLE static QString linkit(const QString &html);
    // Poistaa nakymattomat merkit ja muuttaa koristekirjaimet tavallisiksi.
    Q_INVOKABLE static QString siivoa(const QString &t);
    // HTML, jossa emojit ovat kuvina. Tyhja, jos tekstissa ei ole emojeja.
    // hymiot: riveja "koodi tiedosto-osoite" palvelinten omille hymioille.
    Q_INVOKABLE static QString emojit(const QString &t, const QString &hymiot = QString());
private:
    QSettings m_asetukset;
};
#endif
