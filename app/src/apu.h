#ifndef APU_H
#define APU_H
#include <QObject>
#include <QSettings>
#include <QString>

// Settings in the private folder of the app, and small helpers for QML.
class Apu : public QObject
{
    Q_OBJECT
public:
    explicit Apu(const QString &asetustiedosto, QObject *parent = 0);
    static QString oletustiedosto();
    Q_INVOKABLE QString lue(const QString &avain) const;
    Q_INVOKABLE bool tallenna(const QString &avain, const QString &arvo);
    Q_INVOKABLE void unohdaKaikki(); // keeps the language, theme and server name
    Q_INVOKABLE void avaaSelain(const QString &osoite) const;
    Q_INVOKABLE QString tuoKirjautuminen() const;
    Q_INVOKABLE static QString teksti(const QString &html);
    // Links of a post, one per line, without mentions and hashtags.
    Q_INVOKABLE static QString linkit(const QString &html);
    // Removes invisible characters and turns fancy letters into plain ones.
    Q_INVOKABLE static QString siivoa(const QString &t);
    // HTML with emojis as images. Empty if the text has no emojis.
    // hymiot: lines of "code file-url" for custom emojis.
    Q_INVOKABLE static QString emojit(const QString &t, const QString &hymiot = QString());
private:
    QSettings m_asetukset;
};
#endif
