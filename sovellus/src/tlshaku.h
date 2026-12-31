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

// HTTPS-pyynnot mbedTLS:lla, yksi haku kerrallaan. Varmenne tarkistetaan aina.
class TlsHaku : public QObject
{
    Q_OBJECT
public:
    explicit TlsHaku(QObject *parent = 0);
    ~TlsHaku();
    Q_INVOKABLE QString ymparisto() const;
    Q_INVOKABLE void hae(const QString &tunnus, const QString &palvelin, const QString &polku,
                         const QString &avain = QString());
    Q_INVOKABLE void laheta(const QString &tunnus, const QString &palvelin, const QString &polku,
                            const QString &lomake, const QString &avain = QString(),
                            const QString &kertatunnus = QString());
    Q_INVOKABLE void peru(); // hylkaa kesken olevan haun ilman signaalia
    Q_INVOKABLE QString satunnainen();
    QByteArray viimeRunko() const { return m_runko; } // kuvia varten, voimassa valmis-signaalin ajan
    void asetaEnimmaiskoko(int tavua) { m_enintaan = tavua; }
    int kattelyja() const { return m_kattelyja; }
    Q_INVOKABLE void poista(const QString &tunnus, const QString &palvelin, const QString &polku, const QString &avain);
    // Viimeisen vastauksen Link-otsake (seuraavan sivun osoite).
    Q_INVOKABLE QString linkki() const { return m_linkki; }
    // Pienentaa ja lahettaa kuvatiedoston. Palauttaa false, jos kuvaa ei voi lukea.
    Q_INVOKABLE bool lahetaKuva(const QString &tunnus, const QString &palvelin, const QString &polku,
                                const QString &tiedosto, const QString &kuvaus, const QString &avain);
    // Hakee ilman palvelimen oikeaa juurivarmennetta: yhteyden PITAA epaonnistua varmenteeseen.
    Q_INVOKABLE void tarkistaVarmennus(const QString &tunnus, const QString &palvelin);
signals:
    // varmenneVirhe on tyhja, jos vika ei ollut varmenteessa.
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
    mbedtls_x509_crt m_juuret, m_vaara;
    mbedtls_ssl_config m_asetukset;
    mbedtls_ssl_context m_ssl;
    int m_alustus;
    int m_juuria;
    bool m_kaynnissa, m_tls, m_katelty, m_luota;
    QTcpSocket m_socket;
    QTimer m_ajastin;
    QTime m_kello;
    QString m_tunnus, m_palvelin, m_linkki;
    QByteArray m_pyynto, m_data, m_runko;
    bool m_auki;          // edellisen haun yhteys on yha kaytettavissa
    bool m_uudelleen;     // tama haku kayttaa vanhaa yhteytta
    int m_kattelyja;
    int m_enintaan;
    int m_lahetetty;
#ifdef Q_OS_SYMBIAN
    QNetworkSession *m_istunto;
#endif
};
#endif
