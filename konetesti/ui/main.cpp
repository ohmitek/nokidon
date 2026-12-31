// Ajaa puhelimen QML:n tietokoneella valepalvelinta vasten: uitesti QML-KANSIO AIKAJANA.json KUVAKANSIO
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlError>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickView>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>
#include "apu.h"

class ValeTls : public QObject
{
    Q_OBJECT
public:
    QString aikajana, viimeAvain, viimeLomake, viimePolku;
    bool varmennusRikki = false, vanhentunut = false;
    Q_INVOKABLE void hae(const QString &t, const QString &, const QString &polku, const QString &avain = QString())
    { viimeAvain = avain; viimePolku = polku; vanhentunut ? vastaa(t, 401, "{\"error\":\"x\"}") : vastaa(t, 200, aikajana); }
    Q_INVOKABLE void laheta(const QString &t, const QString &, const QString &, const QString &lomake)
    {
        viimeLomake = lomake;
        vastaa(t, 200, t == "sovellus" ? "{\"client_id\":\"ID\",\"client_secret\":\"SAL\"}"
                     : t == "avain" ? "{\"access_token\":\"AVAIN\"}" : "{}");
    }
    Q_INVOKABLE void tarkistaVarmennus(const QString &t, const QString &)
    { varmennusRikki ? vastaa(t, 200, "{}") : vastaa(t, 0, "", "x", "ei luotettu"); }
signals:
    void valmis(const QString &tunnus, int http, const QString &virhe, const QString &varmenneVirhe,
                const QString &salaus, int ms, const QString &runko);
private:
    void vastaa(QString t, int http, QString runko, QString virhe = "", QString varm = "")
    { QTimer::singleShot(0, this, [=] { emit valmis(t, http, virhe, varm, "", 1, runko); }); }
};

static int virheita = 0;
static void tarkista(bool ok, const char *mita) { printf("%s %s\n", ok ? "PASS" : "FAIL", mita); virheita += !ok; }
static void odota(int ms = 150) { QEventLoop l; QTimer::singleShot(ms, &l, &QEventLoop::quit); l.exec(); }

int main(int c, char **v)
{
    QGuiApplication a(c, v);
    if (c != 4) return 2;
    QTemporaryDir k;
    Apu apu(k.path() + "/a.ini");
    ValeTls tls;
    QFile f(v[2]); f.open(QIODevice::ReadOnly); tls.aikajana = QString::fromUtf8(f.readAll());
    QQuickView n;
    int varoituksia = 0;
    QObject::connect(n.engine(), &QQmlEngine::warnings, [&](const QList<QQmlError> &l) {
        for (const QQmlError &e : l) { if (e.description().contains("Implicitly defined onFoo")) continue; // Qt 4 vaatii taman muodon
            printf("QML: %s\n", qPrintable(e.toString())); ++varoituksia; } });
    n.rootContext()->setContextProperty("apu", &apu);
    n.rootContext()->setContextProperty("tls", &tls);
    n.setResizeMode(QQuickView::SizeRootObjectToView);
    n.resize(640, 360);
    n.setSource(QUrl::fromLocalFile(QString(v[1]) + "/main.qml"));
    n.show(); odota();
    QObject *r = n.rootObject();
    if (!r) return 1;
    auto js = [&](const QString &s) { return QQmlExpression(QQmlEngine::contextForObject(r), r, s).evaluate(); };
    auto kuva = [&](const char *t) {
        // grabWindow() ei toimi offscreen-alustalla ilman OpenGL:aa.
        QSharedPointer<QQuickItemGrabResult> g = n.rootObject()->grabToImage();
        QEventLoop l;
        if (g) QObject::connect(g.data(), &QQuickItemGrabResult::ready, &l, &QEventLoop::quit);
        QTimer::singleShot(3000, &l, &QEventLoop::quit);
        l.exec();
        tarkista(g && g->saveToFile(QString(v[3]) + "/" + t + ".png"), t);
    };
    auto sivu = [&] { return r->property("sivu").toString(); };

    tarkista(sivu() == "alku", "kaynnistyy kirjautumissivulle"); kuva("1-alku");
    js("L.kirjaudu('ei kelpaa')"); tarkista(!r->property("tyossa").toBool(), "virheellinen palvelin torjutaan");
    tls.varmennusRikki = true; js("L.kirjaudu('mementomori.social')"); odota();
    tarkista(sivu() == "alku" && tls.viimeLomake.isEmpty(), "rikkinainen varmennus estaa kirjautumisen");
    tls.varmennusRikki = false; js("L.kirjaudu('https://Mementomori.social/')"); odota();
    tarkista(sivu() == "koodi", "sovellus rekisteroityy"); kuva("2-koodi");
    tarkista(js("L.valtuutus()").toString() == "https://mementomori.social/oauth/authorize?response_type=code&client_id=ID&redirect_uri=urn%3Aietf%3Awg%3Aoauth%3A2.0%3Aoob&scope=read%20write%3Astatuses%20write%3Afavourites", "valtuutusosoite");
    js("L.annaKoodi(' KOO DI ')"); odota();
    tarkista(tls.viimeLomake.contains("code=KOODI&") && apu.lue("avain") == "AVAIN", "koodi vaihtuu avaimeksi");
    tarkista(sivu() == "koti" && tls.viimeAvain == "AVAIN", "kotiaikajana haetaan avaimella");
    const int maara = js("julkaisut.count").toInt();
    tarkista(maara > 0, "julkaisut nakyvat"); kuva("3-koti");
    js("julkaisut.setProperty(0,'varoitus','Testivaroitus')"); odota(); kuva("4-varoitus");
    js("aikajana.vierita(500)"); odota(); kuva("5-vieritetty");
    js("L.haeKoti(julkaisut.get(julkaisut.count-1).tunnus)"); odota();
    tarkista(js("julkaisut.count").toInt() == 2 * maara && tls.viimePolku.contains("max_id="), "vanhemmat lisataan loppuun");
    tls.vanhentunut = true; js("L.haeKoti('')"); odota();
    tarkista(sivu() == "alku" && apu.lue("avain").isEmpty(), "vanhentunut avain poistetaan"); kuva("6-vanhentunut");
    tarkista(Apu::teksti("<p>a &amp;lt; b<br/>c&#39;d</p><p><a href=\"x\"><span>#</span>t</a> &#x1F600;</p>")
             == QString::fromUtf8("a &lt; b\nc'd\n\n#t \xF0\x9F\x98\x80"), "HTML tekstiksi");
    tarkista(varoituksia == 0, "ei QML-varoituksia");
    return virheita ? 1 : 0;
}
#include "main.moc"
