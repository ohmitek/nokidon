#include "tlshaku.h"
#include "kuvavalitsin.h"
#include <QDateTime>
#include <QFile>
#include <QList>
#include "mbedtls/error.h"
#include "mbedtls/platform_time.h"
#include "mbedtls/platform_util.h"
#ifdef Q_OS_SYMBIAN
#include <QNetworkConfigurationManager>
#include <e32std.h>
#include <random.h>
#else
#include <sys/random.h>
#endif

static const int kEnintaan = 2 * 1024 * 1024;

extern "C" int mbedtls_hardware_poll(void *, unsigned char *ulos, size_t n, size_t *saatu)
{
    *saatu = 0;
#ifdef Q_OS_SYMBIAN
    // System random numbers; fails if there is not enough entropy.
    TPtr8 p(ulos, TInt(n), TInt(n));
    TRAPD(e, TRandom::SecureRandomL(p));
    if (e != KErrNone)
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
#else
    if (getrandom(ulos, n, 0) != ssize_t(n))
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
#endif
    *saatu = n;
    return 0;
}

extern "C" void mbedtls_platform_zeroize(void *p, size_t n)
{
    // volatile keeps the compiler from removing this.
    volatile unsigned char *v = static_cast<volatile unsigned char *>(p);
    while (n--)
        *v++ = 0;
}

extern "C" mbedtls_ms_time_t mbedtls_ms_time(void)
{
    return QDateTime::currentMSecsSinceEpoch();
}

// Reads concatenated DER certificates. If this fails, the list is empty and nothing is trusted.
static mbedtls_x509_crt *lataa(const char *nimi)
{
    mbedtls_x509_crt *l = new mbedtls_x509_crt;
    mbedtls_x509_crt_init(l);
    QFile f(QString::fromLatin1(nimi));
    const QByteArray d = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    const unsigned char *p = reinterpret_cast<const unsigned char *>(d.constData());
    for (int i = 0; i + 4 <= d.size() && p[i] == 0x30 && p[i + 1] == 0x82;) {
        const int n = 4 + (p[i + 2] << 8 | p[i + 3]);
        if (n > d.size() - i)
            break;
        mbedtls_x509_crt_parse_der(l, p + i, n);
        i += n;
    }
    return l;
}

// Shared by all instances and kept until the app exits.
static mbedtls_x509_crt *juuret()
{
    static mbedtls_x509_crt *l = lataa(":/roots.der");
    return l;
}

// A root made for this check only. Its key was thrown away, so no server can use it.
static mbedtls_x509_crt *vaaraJuuri()
{
    static mbedtls_x509_crt *l = lataa(":/wrong.der");
    return l;
}

int TlsHaku::juuria()
{
    int n = 0;
    for (const mbedtls_x509_crt *c = juuret(); c && c->version; c = c->next)
        ++n;
    return n;
}

TlsHaku::TlsHaku(QObject *parent)
    : QObject(parent), m_alustus(0), m_kaynnissa(false), m_tls(false),
      m_katelty(false), m_luota(true), m_auki(false),
      m_uudelleen(false), m_kattelyja(0), m_enintaan(kEnintaan), m_lahetetty(0)
#ifdef Q_OS_SYMBIAN
    , m_istunto(0)
#endif
{
    mbedtls_entropy_init(&m_entropia);
    mbedtls_ctr_drbg_init(&m_satunnainen);
    mbedtls_ssl_config_init(&m_asetukset);
    mbedtls_ssl_init(&m_ssl);

    m_alustus = mbedtls_ctr_drbg_seed(&m_satunnainen, mbedtls_entropy_func, &m_entropia, 0, 0);
    if (!m_alustus)
        m_alustus = mbedtls_ssl_config_defaults(&m_asetukset, MBEDTLS_SSL_IS_CLIENT,
                        MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
    mbedtls_ssl_conf_authmode(&m_asetukset, MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_rng(&m_asetukset, mbedtls_ctr_drbg_random, &m_satunnainen);

    m_ajastin.setSingleShot(true);
    connect(&m_ajastin, SIGNAL(timeout()), this, SLOT(aikakatkaisu()));
    connect(&m_socket, SIGNAL(connected()), this, SLOT(yhdistetty()));
    connect(&m_socket, SIGNAL(readyRead()), this, SLOT(jatka()));
    connect(&m_socket, SIGNAL(disconnected()), this, SLOT(jatka()));
    connect(&m_socket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(socketVirhe()));
}

TlsHaku::~TlsHaku()
{
    m_socket.disconnect(this);
    m_socket.abort();
    mbedtls_ssl_free(&m_ssl);
    mbedtls_ssl_config_free(&m_asetukset);
    mbedtls_ctr_drbg_free(&m_satunnainen);
    mbedtls_entropy_free(&m_entropia);
}

QString TlsHaku::virheteksti(int r)
{
    char b[160];
    mbedtls_strerror(r, b, sizeof b);
    return QString::fromLatin1("%1 (-0x%2)").arg(QString::fromLatin1(b)).arg(-r, 0, 16);
}

// Prevents injecting extra headers into the request.
static QByteArray siisti(const QString &t)
{
    const QByteArray b = t.toUtf8();
    QByteArray u;
    for (int i = 0; i < b.size(); ++i)
        if (b.at(i) > 0x20 && b.at(i) < 0x7f)
            u.append(b.at(i));
    return u;
}

static QByteArray otsakkeet(const char *metodi, const QString &palvelin, const QString &polku)
{
    return QByteArray(metodi) + ' ' + siisti(polku) + " HTTP/1.1\r\nHost: " + siisti(palvelin)
         + "\r\nUser-Agent: Nokidon/0.11\r\nAccept: application/json\r\nConnection: keep-alive\r\n";
}

void TlsHaku::hae(const QString &tunnus, const QString &palvelin, const QString &polku, const QString &avain)
{
    QByteArray p = otsakkeet("GET", palvelin, polku);
    if (!avain.isEmpty())
        p += "Authorization: Bearer " + siisti(avain) + "\r\n";
    aloita(tunnus, palvelin, p + "\r\n", true);
}

void TlsHaku::laheta(const QString &tunnus, const QString &palvelin, const QString &polku, const QString &lomake,
                     const QString &avain, const QString &kertatunnus)
{
    const QByteArray d = siisti(lomake);
    QByteArray p = otsakkeet("POST", palvelin, polku);
    if (!avain.isEmpty())
        p += "Authorization: Bearer " + siisti(avain) + "\r\n";
    if (!kertatunnus.isEmpty()) // a retry does not create the same post twice
        p += "Idempotency-Key: " + siisti(kertatunnus) + "\r\n";
    aloita(tunnus, palvelin, p + "Content-Type: application/x-www-form-urlencoded\r\nContent-Length: "
           + QByteArray::number(d.size()) + "\r\n\r\n" + d, true);
}

void TlsHaku::poista(const QString &tunnus, const QString &palvelin, const QString &polku, const QString &avain)
{
    aloita(tunnus, palvelin, otsakkeet("DELETE", palvelin, polku) + "Authorization: Bearer " + siisti(avain) + "\r\n\r\n", true);
}

bool TlsHaku::lahetaKuva(const QString &tunnus, const QString &palvelin, const QString &polku,
                         const QString &tiedosto, const QString &kuvaus, const QString &avain)
{
    const QByteArray kuva = Kuvavalitsin::valmistele(tiedosto);
    if (kuva.isEmpty() || m_kaynnissa)
        return false;
    const QByteArray raja = "Nokidon" + satunnainen().toLatin1();
    QByteArray d;
    if (!kuvaus.isEmpty())
        d += "--" + raja + "\r\nContent-Disposition: form-data; name=\"description\"\r\n\r\n" + kuvaus.toUtf8() + "\r\n";
    d += "--" + raja + "\r\nContent-Disposition: form-data; name=\"file\"; filename=\"kuva.jpg\"\r\n"
         "Content-Type: image/jpeg\r\n\r\n" + kuva + "\r\n--" + raja + "--\r\n";
    aloita(tunnus, palvelin, otsakkeet("POST", palvelin, polku) + "Authorization: Bearer " + siisti(avain)
           + "\r\nContent-Type: multipart/form-data; boundary=" + raja + "\r\nContent-Length: "
           + QByteArray::number(d.size()) + "\r\n\r\n" + d, true);
    return true;
}

void TlsHaku::peru()
{
    if (!m_kaynnissa)
        return;
    blockSignals(true);
    lopeta(0, QString());
    blockSignals(false);
}

QString TlsHaku::satunnainen()
{
    unsigned char b[16];
    if (m_alustus || mbedtls_ctr_drbg_random(&m_satunnainen, b, sizeof b))
        return QString();
    return QString::fromLatin1(QByteArray(reinterpret_cast<char *>(b), sizeof b).toHex());
}

void TlsHaku::tarkistaVarmennus(const QString &tunnus, const QString &palvelin)
{
    aloita(tunnus, palvelin, otsakkeet("GET", palvelin, QString::fromLatin1("/api/v2/instance")) + "\r\n", false);
}

void TlsHaku::aloita(const QString &tunnus, const QString &palvelin, const QByteArray &pyynto, bool luota)
{
    if (m_kaynnissa)
        return;
    m_kaynnissa = true;
    // Only GET reuses a connection: it is safe to retry.
    m_uudelleen = m_auki && luota && m_luota && palvelin == m_palvelin && pyynto.startsWith("GET ")
                && m_socket.state() == QAbstractSocket::ConnectedState;
    if (!m_uudelleen)
        sulje();
    m_auki = false;
    m_tunnus = tunnus;
    m_palvelin = palvelin;
    m_pyynto = pyynto;
    m_luota = luota;
    m_lahetetty = 0;
    m_data.clear();
    m_runko.clear();
    m_linkki.clear();
    m_kello.start();
    m_ajastin.start(45000 + m_pyynto.size() / 5); // more time for a large image
    if (m_alustus) {
        lopeta(0, virheteksti(m_alustus));
        return;
    }
    if (m_uudelleen) {
        QTimer::singleShot(0, this, SLOT(jatka()));
        return;
    }
#ifdef Q_OS_SYMBIAN
    if (!m_istunto) {
        QNetworkConfigurationManager h;
        m_istunto = new QNetworkSession(h.defaultConfiguration(), this);
        connect(m_istunto, SIGNAL(opened()), this, SLOT(istuntoAuki()));
        connect(m_istunto, SIGNAL(error(QNetworkSession::SessionError)), this, SLOT(istuntoVirhe()));
    }
    if (!m_istunto->isOpen()) {
        m_istunto->open();
        return;
    }
#endif
    // On the next loop: the caller may still be inside the previous signal.
    QTimer::singleShot(0, this, SLOT(istuntoAuki()));
}

void TlsHaku::sulje()
{
    m_auki = m_tls = m_katelty = false;
    m_socket.abort();
    mbedtls_ssl_free(&m_ssl);
    mbedtls_ssl_init(&m_ssl);
}

// The server may have closed the old connection: open a new one once if no response had arrived.
bool TlsHaku::yritaUudelleen()
{
    if (!m_uudelleen || !m_data.isEmpty())
        return false;
    m_uudelleen = false;
    sulje();
    m_lahetetty = 0;
    QTimer::singleShot(0, this, SLOT(istuntoAuki()));
    return true;
}

void TlsHaku::istuntoAuki()
{
    // A queued call of a cancelled request must not connect twice.
    if (m_kaynnissa && m_socket.state() == QAbstractSocket::UnconnectedState)
        avaa();
}

void TlsHaku::istuntoVirhe()
{
#ifdef Q_OS_SYMBIAN
    if (m_kaynnissa)
        lopeta(0, QString::fromLatin1("Network: ") + m_istunto->errorString());
#endif
}

void TlsHaku::avaa()
{
    m_socket.connectToHost(m_palvelin, 443);
}

void TlsHaku::yhdistetty()
{
    if (!m_kaynnissa)
        return;
    mbedtls_ssl_conf_ca_chain(&m_asetukset, m_luota ? juuret() : vaaraJuuri(), 0);
    int r = mbedtls_ssl_setup(&m_ssl, &m_asetukset);
    // Sets both SNI and the name the certificate is checked against.
    if (!r)
        r = mbedtls_ssl_set_hostname(&m_ssl, m_palvelin.toLatin1().constData());
    if (r) {
        lopeta(0, virheteksti(r));
        return;
    }
    mbedtls_ssl_set_bio(&m_ssl, this, kirjoita, vastaanota, 0);
    m_tls = true;
    jatka();
}

int TlsHaku::kirjoita(void *o, const unsigned char *d, size_t n)
{
    const qint64 r = static_cast<TlsHaku *>(o)->m_socket.write(reinterpret_cast<const char *>(d), n);
    return r < 0 ? MBEDTLS_ERR_SSL_INTERNAL_ERROR : int(r);
}

int TlsHaku::vastaanota(void *o, unsigned char *d, size_t n)
{
    QTcpSocket &s = static_cast<TlsHaku *>(o)->m_socket;
    if (s.bytesAvailable() <= 0)
        return s.state() == QAbstractSocket::ConnectedState ? MBEDTLS_ERR_SSL_WANT_READ : 0;
    const qint64 r = s.read(reinterpret_cast<char *>(d), n);
    return r < 0 ? MBEDTLS_ERR_SSL_INTERNAL_ERROR : int(r);
}

void TlsHaku::jatka()
{
    if (!m_kaynnissa || !m_tls)
        return;
    if (!m_katelty) {
        const int r = mbedtls_ssl_handshake(&m_ssl);
        if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE)
            return;
        if (r) {
            QString v;
            if (r == MBEDTLS_ERR_X509_CERT_VERIFY_FAILED) {
                char b[512];
                mbedtls_x509_crt_verify_info(b, sizeof b, "", mbedtls_ssl_get_verify_result(&m_ssl));
                v = QString::fromLatin1(b).simplified();
            }
            lopeta(0, virheteksti(r), v);
            return;
        }
        m_katelty = true;
        ++m_kattelyja;
    }
    while (m_lahetetty < m_pyynto.size()) {
        const int r = mbedtls_ssl_write(&m_ssl,
            reinterpret_cast<const unsigned char *>(m_pyynto.constData()) + m_lahetetty,
            m_pyynto.size() - m_lahetetty);
        if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE)
            return;
        if (r < 0) {
            if (!yritaUudelleen())
                lopeta(0, virheteksti(r));
            return;
        }
        m_lahetetty += r;
    }
    unsigned char b[4096];
    for (;;) {
        const int r = mbedtls_ssl_read(&m_ssl, b, sizeof b);
        if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE)
            break;
        const bool suljettu = r == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY;
        if (r <= 0 && yritaUudelleen())
            return;
        if (r <= 0 && !suljettu) {
            lopeta(0, r ? virheteksti(r) : QString::fromLatin1("Connection lost"));
            return;
        }
        if (r > 0) {
            m_data.append(reinterpret_cast<const char *>(b), r);
            m_ajastin.start(45000); // times out only when no data arrives
        }
        if (m_data.size() > m_enintaan) {
            lopeta(0, QString::fromLatin1("Response is too large"));
            return;
        }
        if (suljettu || mbedtls_ssl_get_bytes_avail(&m_ssl) == 0) {
            int http = 0;
            QByteArray runko;
            QString virhe;
            bool pysyy = false;
            if (pura(suljettu, &http, &runko, &virhe, &pysyy)) {
                const QList<QByteArray> rivit = m_data.left(m_data.indexOf("\r\n\r\n")).split('\n');
                for (int i = 1; i < rivit.size(); ++i)
                    if (rivit.at(i).left(5).toLower() == "link:")
                        m_linkki = QString::fromLatin1(rivit.at(i).mid(5).trimmed());
                lopeta(http, virhe, QString(), runko, pysyy && !suljettu);
                return;
            }
        }
    }
}

// Returns true when the response is complete or invalid.
bool TlsHaku::pura(bool suljettu, int *http, QByteArray *runko, QString *virhe, bool *pysyy) const
{
    const QString vajaa = QString::fromLatin1("Incomplete response");
    const int loppu = m_data.indexOf("\r\n\r\n");
    if (loppu < 0) {
        *virhe = vajaa;
        return suljettu;
    }
    const QList<QByteArray> rivit = m_data.left(loppu).split('\n');
    const QList<QByteArray> tila = rivit.at(0).trimmed().split(' ');
    const int koodi = tila.size() > 1 ? tila.at(1).toInt() : 0;
    if (!rivit.at(0).startsWith("HTTP/1.") || koodi < 200) {
        *virhe = QString::fromLatin1("Invalid HTTP response");
        return true;
    }
    int pituus = -1;
    bool palat = false;
    bool jaaAuki = rivit.at(0).startsWith("HTTP/1.1");
    for (int i = 1; i < rivit.size(); ++i) {
        const int k = rivit.at(i).indexOf(':');
        const QByteArray nimi = rivit.at(i).left(k).trimmed().toLower();
        const QByteArray arvo = rivit.at(i).mid(k + 1).trimmed().toLower();
        if (nimi == "content-length")
            pituus = arvo.toInt();
        else if (nimi == "transfer-encoding" && arvo.contains("chunked"))
            palat = true;
        else if (nimi == "connection" && arvo.contains("close"))
            jaaAuki = false;
    }
    int p = loppu + 4;
    if (palat) {
        QByteArray koottu;
        for (;;) {
            const int r = m_data.indexOf("\r\n", p);
            if (r < 0)
                break;
            bool ok = false;
            const int n = m_data.mid(p, r - p).split(';').at(0).trimmed().toInt(&ok, 16);
            if (!ok || n < 0 || n > m_enintaan) {
                *virhe = QString::fromLatin1("Invalid HTTP response");
                return true;
            }
            if (n == 0) {
                if (m_data.size() < r + 4 && !suljettu)
                    break;
                *pysyy = jaaAuki && m_data.size() == r + 4 && m_data.endsWith("\r\n\r\n");
                *http = koodi;
                *runko = koottu;
                return true;
            }
            if (m_data.size() < r + 2 + n + 2)
                break;
            koottu.append(m_data.mid(r + 2, n));
            p = r + 2 + n + 2;
        }
    } else if (pituus >= 0 ? m_data.size() - p >= pituus : suljettu) {
        *http = koodi;
        *runko = pituus >= 0 ? m_data.mid(p, pituus) : m_data.mid(p);
        *pysyy = jaaAuki && pituus >= 0 && m_data.size() == p + pituus;
        return true;
    }
    *virhe = vajaa;
    return suljettu;
}

void TlsHaku::socketVirhe()
{
    // Closing by the server is handled in jatka().
    if (m_kaynnissa && m_socket.error() != QAbstractSocket::RemoteHostClosedError && !yritaUudelleen())
        lopeta(0, QString::fromLatin1("Connection: ") + m_socket.errorString());
}

void TlsHaku::aikakatkaisu()
{
    if (m_kaynnissa)
        lopeta(0, QString::fromLatin1("Timed out"));
}

void TlsHaku::lopeta(int http, const QString &virhe, const QString &varmenneVirhe, const QByteArray &runko, bool pysyy)
{
    if (!m_kaynnissa)
        return;
    const QString salaus = m_katelty
        ? QString::fromLatin1(mbedtls_ssl_get_ciphersuite(&m_ssl)) : QString();
    m_kaynnissa = false;
    m_ajastin.stop();
    if (pysyy)
        m_auki = true;
    else
        sulje();
    m_data.clear();
    m_runko = runko;
    emit valmis(m_tunnus, http, virhe, varmenneVirhe, salaus, m_kello.elapsed(), QString::fromUtf8(runko));
}
