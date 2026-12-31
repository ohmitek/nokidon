#ifndef TLSHAKU_H
#define TLSHAKU_H
#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QTime>
#include <QTimer>
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#ifdef Q_OS_SYMBIAN
#include <QNetworkSession>
#endif

// HTTPS requests with mbedTLS, one at a time. The certificate is always verified.
class TlsHaku : public QObject
{
    Q_OBJECT
public:
    explicit TlsHaku(QObject *parent = 0);
    ~TlsHaku();
    static int juuria(); // number of usable root certificates
    Q_INVOKABLE void hae(const QString &tunnus, const QString &palvelin, const QString &polku,
                         const QString &avain = QString());
    Q_INVOKABLE void laheta(const QString &tunnus, const QString &palvelin, const QString &polku,
                            const QString &lomake, const QString &avain = QString(),
                            const QString &kertatunnus = QString());
    Q_INVOKABLE void peru(); // drops the current request without a signal
    Q_INVOKABLE QString satunnainen();
    QByteArray viimeRunko() const { return m_runko; } // for images, valid during the valmis signal
    void asetaEnimmaiskoko(int tavua) { m_enintaan = tavua; }
    int kattelyja() const { return m_kattelyja; }
    Q_INVOKABLE void poista(const QString &tunnus, const QString &palvelin, const QString &polku, const QString &avain);
    // Link header of the last response (address of the next page).
    Q_INVOKABLE QString linkki() const { return m_linkki; }
    // Shrinks and sends an image file. Returns false if the image cannot be read.
    Q_INVOKABLE bool lahetaKuva(const QString &tunnus, const QString &palvelin, const QString &polku,
                                const QString &tiedosto, const QString &kuvaus, const QString &avain);
    // Connects trusting only a wrong root: the connection MUST fail with a certificate error.
    Q_INVOKABLE void tarkistaVarmennus(const QString &tunnus, const QString &palvelin);
signals:
    // varmenneVirhe is empty if the certificate was not the problem.
    void valmis(const QString &tunnus, int http, const QString &virhe,
                const QString &varmenneVirhe, const QString &salaus, int ms, const QString &runko);
private slots:
    void istuntoAuki();
    void istuntoVirhe();
    void yhdistetty();
    void jatka();
    void socketVirhe();
    void aikakatkaisu();
private:
    static int kirjoita(void *o, const unsigned char *d, size_t n);
    static int vastaanota(void *o, unsigned char *d, size_t n);
    void aloita(const QString &tunnus, const QString &palvelin, const QByteArray &pyynto, bool luota);
    void avaa();
    void sulje();
    bool yritaUudelleen();
    bool pura(bool suljettu, int *http, QByteArray *runko, QString *virhe, bool *pysyy) const;
    void lopeta(int http, const QString &virhe, const QString &varmenneVirhe = QString(),
                const QByteArray &runko = QByteArray(), bool pysyy = false);
    static QString virheteksti(int r);

    mbedtls_entropy_context m_entropia;
    mbedtls_ctr_drbg_context m_satunnainen;
    mbedtls_ssl_config m_asetukset;
    mbedtls_ssl_context m_ssl;
    int m_alustus;
    bool m_kaynnissa, m_tls, m_katelty, m_luota;
    QTcpSocket m_socket;
    QTimer m_ajastin;
    QTime m_kello;
    QString m_tunnus, m_palvelin, m_linkki;
    QByteArray m_pyynto, m_data, m_runko;
    bool m_auki;          // connection of the previous request is still usable
    bool m_uudelleen;     // this request reuses it
    int m_kattelyja;
    int m_enintaan;
    int m_lahetetty;
#ifdef Q_OS_SYMBIAN
    QNetworkSession *m_istunto;
#endif
};
#endif
