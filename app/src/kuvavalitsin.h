#ifndef KUVAVALITSIN_H
#define KUVAVALITSIN_H
#include <QByteArray>
#include <QObject>
#include <QStringList>

// Lists the images on the phone and shrinks the chosen one for sending.
class Kuvavalitsin : public QObject
{
    Q_OBJECT
public:
    explicit Kuvavalitsin(const QStringList &kansiot, QObject *parent = 0);
    static QStringList oletuskansiot();
    Q_INVOKABLE QStringList kuvat() const; // file urls, newest first
    // JPEG without EXIF data (also no location), the right way up. Empty on failure.
    static QByteArray valmistele(const QString &osoite);
    static int suunta(const QByteArray &jpeg);
private:
    QStringList m_kansiot;
};
#endif
