#ifndef YHTEYSTESTI_H
#define YHTEYSTESTI_H
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSslError>
#include <QStringList>
#include <QTimer>

// Hakee yhden osoitteen kerrallaan. SSL-virheita ei koskaan ohiteta.
class Yhteystesti : public QObject
{
    Q_OBJECT
public:
    explicit Yhteystesti(QObject *parent = 0);
    Q_INVOKABLE QString ymparisto() const;
    Q_INVOKABLE void hae(const QString &tunnus, const QString &osoite);
signals:
    void valmis(const QString &tunnus, int http, const QString &virhe,
                const QString &sslVirheet, const QString &salaus, const QString &runko);
private slots:
    void sslVirhe(const QList<QSslError> &virheet);
    void loppui();
    void aikakatkaisu();
private:
    QNetworkAccessManager m_nam;
    QNetworkReply *m_vastaus;
    QTimer m_ajastin;
    QString m_tunnus;
    QStringList m_ssl;
    bool m_aikaLoppui;
};
#endif
