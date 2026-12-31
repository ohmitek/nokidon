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
#include <functional>
#include "apu.h"
#include "kuuntelija.h"
#include "kuvahaku.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>
#include <QUrlQuery>

class ValeTls : public QObject
{
    Q_OBJECT
public:
    QString aikajana, viimeAvain, viimeLomake, viimePolku;
    bool varmennusRikki = false, vanhentunut = false;
    QString viimeKerta;
    QJsonObject julkaisu(int i) const { return QJsonDocument::fromJson(aikajana.toUtf8()).array().at(i).toObject(); }
    static QString json(const QJsonObject &o) { return QString::fromUtf8(QJsonDocument(o).toJson()); }
    Q_INVOKABLE void peru() {}
    Q_INVOKABLE QString satunnainen() { return "abc123"; }
    Q_INVOKABLE void hae(const QString &t, const QString &, const QString &polku, const QString &avain = QString())
    {
        viimeAvain = avain; viimePolku = polku;
        if (vanhentunut) vastaa(t, 401, "{\"error\":\"x\"}");
        else if (t == "tili") vastaa(t, 200, "{\"acct\":\"mina\"}");
        else if (t == "julkaisu") vastaa(t, 200, json(julkaisu(0)));
        else if (t == "ketju") vastaa(t, 200, json(QJsonObject{{"ancestors", QJsonArray{julkaisu(1)}}, {"descendants", QJsonArray{julkaisu(2), julkaisu(3)}}}));
        else if (t == "luku") vastaa(t, 200, "{\"count\":3}");
        else if (t.startsWith("ilmoitu")) {
            QJsonArray l;
            const char *lajit[] = {"favourite", "mention", "follow", "poll", "outo"};
            for (int i = 0; i < 5; ++i) {
                QJsonObject n{{"id", QString::number(900 - i)}, {"type", lajit[i]}, {"created_at", "2026-12-31T08:00:00.000Z"}, {"account", julkaisu(i)["account"]}};
                if (i != 2 && i != 4) n["status"] = julkaisu(i);
                l.append(n);
            }
            vastaa(t, 200, QString::fromUtf8(QJsonDocument(l).toJson()));
        }
        else if (t == "tilit") vastaa(t, 200, QString::fromUtf8("[{\"display_name\":\"Matti \xF0\x9F\x98\x80\",\"username\":\"m\",\"acct\":\"m@x.fi\"}]"));
        else vastaa(t, 200, aikajana);
    }
    Q_INVOKABLE void laheta(const QString &t, const QString &, const QString &polku, const QString &lomake,
                            const QString &avain = QString(), const QString &kerta = QString())
    {
        viimeLomake = lomake; viimePolku = polku; viimeAvain = avain; viimeKerta = kerta;
        QJsonObject o = julkaisu(0);
        if (polku.endsWith("/favourite")) { o["favourited"] = true; o["favourites_count"] = 7; }
        vastaa(t, 200, t == "sovellus" ? "{\"client_id\":\"ID\",\"client_secret\":\"SAL\"}"
                     : t == "avain" ? "{\"access_token\":\"AVAIN\"}" : t == "teko" || t == "julkaistu" ? json(o) : "{}");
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
    ValeTls tls, tausta;
    QFile f(v[2]); f.open(QIODevice::ReadOnly); tls.aikajana = QString::fromUtf8(f.readAll());
    Kuuntelija kuuntelija;
    Kuvahaku kuvahaku(k.path() + "/kuvat");
    int haettu = 0, epaonnistui = 0;
    QObject::connect(&kuvahaku, &Kuvahaku::haettu, [&](const QString &o, const QString &t) {
        ++(t.isEmpty() ? epaonnistui : haettu); if (t.isEmpty()) printf("kuvaa ei saatu: %s\n", qPrintable(o)); });
    QQuickView n;
    n.rootContext()->setContextProperty("kuuntelija", &kuuntelija);
    int varoituksia = 0;
    QObject::connect(n.engine(), &QQmlEngine::warnings, [&](const QList<QQmlError> &l) {
        for (const QQmlError &e : l) { if (e.description().contains("Implicitly defined onFoo")) continue; // Qt 4 vaatii taman muodon
            printf("QML: %s\n", qPrintable(e.toString())); ++varoituksia; } });
    n.rootContext()->setContextProperty("apu", &apu);
    n.rootContext()->setContextProperty("kuvahaku", &kuvahaku);
    n.rootContext()->setContextProperty("tls", &tls);
    n.rootContext()->setContextProperty("tausta", &tausta);
    n.setResizeMode(QQuickView::SizeRootObjectToView);
    n.resize(640, 360);
    n.setSource(QUrl::fromLocalFile(QString(v[1]) + "/main.qml"));
    n.show(); odota();
    QObject *r = n.rootObject();
    if (!r) return 1;
    auto js = [&](const QString &s) { return QQmlExpression(QQmlEngine::contextForObject(r), r, s).evaluate(); };
    auto kaappaa = [&](const QString &t) {
        // grabWindow() ei toimi offscreen-alustalla ilman OpenGL:aa.
        QSharedPointer<QQuickItemGrabResult> g = n.rootObject()->grabToImage();
        QEventLoop l;
        if (g) QObject::connect(g.data(), &QQuickItemGrabResult::ready, &l, &QEventLoop::quit);
        QTimer::singleShot(3000, &l, &QEventLoop::quit);
        l.exec();
        tarkista(g && g->saveToFile(QString(v[3]) + "/" + t + ".png"), qPrintable(t));
    };
    // Mikaan nakyva nappi ei saa menna reunan yli eika toisen napin paalle samassa rivissa.
    std::function<bool(QQuickItem *)> mahtuu = [&](QQuickItem *i) {
        if (!i->isVisible()) return true;
        if (QString(i->metaObject()->className()).startsWith("Nappi_")) {
            const QRectF a = i->mapRectToItem(n.rootObject(), QRectF(0, 0, i->width(), i->height()));
            if (a.left() < 0 || a.right() > n.rootObject()->width() + 0.5) {
                printf("reunan yli: %s %g-%g\n", qPrintable(i->property("teksti").toString()), a.left(), a.right());
                return false;
            }
        }
        bool ok = true;
        for (QQuickItem *l : i->childItems()) ok = mahtuu(l) && ok;
        return ok;
    };
    auto kuva = [&](const char *t) {
        kaappaa(t); tarkista(mahtuu(n.rootObject()), "napit mahtuvat vaakaan");
        n.resize(360, 640); odota(250);
        tarkista(r->property("pysty").toBool() && mahtuu(n.rootObject()), "napit mahtuvat pystyyn");
        kaappaa(QString(t) + "-pysty");
        n.resize(640, 360); odota(100);
    };
    auto sivu = [&] { return r->property("sivu").toString(); };

    tarkista(sivu() == "alku", "kaynnistyy kirjautumissivulle"); kuva("1-alku");
    js("L.kirjaudu('ei kelpaa')"); tarkista(!r->property("tyossa").toBool(), "virheellinen palvelin torjutaan");
    tls.varmennusRikki = true; js("L.kirjaudu('mementomori.social')"); odota();
    tarkista(sivu() == "alku" && tls.viimeLomake.isEmpty(), "rikkinainen varmennus estaa kirjautumisen");
    tls.varmennusRikki = false; js("L.kirjaudu('https://Mementomori.social/')"); odota();
    tarkista(sivu() == "koodi", "sovellus rekisteroityy");
    tarkista(js("selainnappi.visible").toBool(), "Avaa selain -nappi nakyy"); kuva("2-koodi");
    const QUrl os(js("L.valtuutus(paluuosoite)").toString());
    const QUrl paluu(QUrlQuery(os).queryItemValue("redirect_uri", QUrl::FullyDecoded));
    tarkista(os.host() == "mementomori.social" && paluu.host() == "127.0.0.1" && tls.viimeLomake.contains("127.0.0.1"), "valtuutusosoite");
    auto selain = [&](const QByteArray &kysely) {
        QTcpSocket s; s.connectToHost(paluu.host(), paluu.port()); s.waitForConnected(1000);
        s.write("GET /?" + kysely + " HTTP/1.1\r\nHost: x\r\n\r\n"); odota(200); return s.readAll(); };
    tarkista(selain("code=KOODI&state=vaara").contains("404") && sivu() == "koodi", "vaara tila torjutaan");
    tarkista(selain("code=KOODI&state=abc123").contains("Valmis"), "selain palauttaa koodin"); odota(300);
    tarkista(apu.lue("avain") == "AVAIN" && apu.lue("tili") == "mina", "koodi vaihtuu avaimeksi");
    tarkista(sivu() == "koti" && tls.viimeAvain == "AVAIN", "kotiaikajana haetaan avaimella");
    const int maara = js("julkaisut.count").toInt();
    tarkista(maara > 0, "julkaisut nakyvat");
    for (int i = 0; i < 40 && haettu < 4; ++i) odota(250);
    odota(400);
    printf("kuvia %d, epaonnistui %d, kattelyja %d\n", haettu, epaonnistui, kuvahaku.kattelyja());
    tarkista(haettu >= 4, "kuvat latautuvat"); tarkista(kuvahaku.kattelyja() < haettu, "yhteytta kaytetaan uudelleen");
    kuva("3-koti");
    js("julkaisut.setProperty(0,'varoitus','Testivaroitus')"); odota(); kuva("4-varoitus");
    js("vierita(aikajana,500)"); odota(); kuva("5-vieritetty");
    js("L.haeKoti(julkaisut.get(julkaisut.count-1).tunnus)"); odota();
    tarkista(js("julkaisut.count").toInt() == 2 * maara && tls.viimePolku.contains("max_id="), "vanhemmat lisataan loppuun");
    js("julkaisut.setProperty(0,'varoitus','')");
    js("juuri.avaa(julkaisut.get(0).tunnus)"); odota(300);
    tarkista(sivu() == "ketju" && js("ketju.count").toInt() == 4, "keskustelu avautuu"); odota(1500); kuva("7-ketju");
    js("var o = JSON.parse(julkaisut.get(0).kuvalista)[0]; juuri.naytaKuva(o.osoite, 'Kuvan kuvausteksti')"); odota(600);
    tarkista(sivu() == "kuva", "kuva avautuu"); kuva("10-kuva");
    js("L.takaisin()"); tarkista(sivu() == "ketju", "kuvasta takaisin");
    js("juuri.toimi(julkaisut.get(0).tunnus,'favourite')"); odota();
    tarkista(js("ketju.get(1).tykatty && julkaisut.get(0).tykatty && ketju.get(1).tykkayksia == 7").toBool(), "tykkays paivittyy");
    js("juuri.tilit('1','favourited_by')"); odota(); tarkista(sivu() == "tilit", "tykkaajat avautuvat"); kuva("8-tilit");
    js("L.takaisin()"); tarkista(sivu() == "ketju", "takaisin keskusteluun");
    js("juuri.vastaa(1)"); odota();
    const QString alku = js("syotto.text").toString();
    tarkista(sivu() == "kirjoita" && alku.startsWith("@") && !alku.contains("@mina "), "vastaus mainitsee kirjoittajan");
    js("syotto.text = syotto.text + 'Hei & moi ä'"); kuva("9-vastaus");
    js("L.julkaise(syotto.text)"); odota(500);
    tarkista(sivu() == "ketju" && js("L.polku.length").toInt() == 1 && js("syotto.text").toString().isEmpty(), "vastaus julkaistaan");
    tarkista(tls.viimeLomake.contains("in_reply_to_id=") && tls.viimeLomake.contains("Hei%20%26%20moi%20%C3%A4") && tls.viimeKerta == "abc123", "vastauksen tiedot");
    js("L.takaisin()"); tarkista(sivu() == "koti", "takaisin aikajanalle");
    tarkista(r->property("lukematta").toInt() == 3, "lukemattomat nakyvat"); kuva("11-koti");
    js("L.haeIlmoitukset('')"); odota(1500);
    tarkista(sivu() == "ilmoitukset" && js("ilmoitukset.count").toInt() == 5 && js("ilmoitukset.get(3).otsikko").toString() == QString::fromUtf8("Kysely päättyi"), "ilmoitukset nakyvat"); kuva("12-ilmoitukset");
    tarkista(r->property("lukematta").toInt() == 0 && tausta.viimeLomake == "notifications%5Blast_read_id%5D=900", "ilmoitukset merkitaan luetuiksi");
    js("L.haeIlmoitukset(ilmoitukset.get(4).rivi)"); odota(); tarkista(js("ilmoitukset.count").toInt() == 10 && tls.viimePolku.contains("max_id=896"), "vanhemmat ilmoitukset");
    js("juuri.avaa(ilmoitukset.get(0).julkaisu)"); odota(300); tarkista(sivu() == "ketju", "ilmoituksesta keskusteluun");
    js("L.takaisin()"); tarkista(sivu() == "ilmoitukset", "takaisin ilmoituksiin");
    js("L.takaisin()"); tarkista(sivu() == "koti", "ilmoituksista aikajanalle");
    js("L.kirjoita(null)"); js("L.julkaise('  ')"); tarkista(sivu() == "kirjoita" && !r->property("tyossa").toBool(), "tyhjaa ei julkaista");
    js("L.takaisin()");
    tls.vanhentunut = true; js("L.haeKoti('')"); odota();
    tarkista(sivu() == "alku" && apu.lue("avain").isEmpty(), "vanhentunut avain poistetaan"); kuva("6-vanhentunut");
    tarkista(Apu::teksti("<p>a &amp;lt; b<br/>c&#39;d</p><p><a href=\"x\"><span>#</span>t</a> &#x1F600;</p>")
             == QString::fromUtf8("a &lt; b\nc'd\n\n#t \xF0\x9F\x98\x80"), "HTML tekstiksi");
    const QString e = Apu::emojit(QString::fromUtf8("a<b \xF0\x9F\x91\x8D\xF0\x9F\x8F\xBD \xF0\x9F\x87\xAB\xF0\x9F\x87\xAE \xE2\x9D\xA4\xEF\xB8\x8F 1"));
    tarkista(e.contains("a&lt;b") && e.contains("1f44d.png") && e.contains("1f1eb-1f1ee.png") && e.contains("2764.png") && !e.contains("1f3fd") && e.endsWith(" 1"), "emojit kuviksi");
    tarkista(Apu::emojit("Tavallinen 123 #teksti \xC3\xA4").isEmpty(), "tavallinen teksti ennallaan");
    tarkista(Apu::siivoa(QString::fromUtf8("\xF0\x9D\x97\xAF\xE2\x80\x8B!")) == "b!", "koristekirjaimet");
    for (const char *nimi : {"a", "b"}) {
        QFile w(QString(v[3]) + "/" + nimi + ".webp"); w.open(QIODevice::ReadOnly);
        const QImage i = QImage::fromData(Kuvahaku::muunna(w.readAll()));
        const QColor vari = i.pixelColor(30, 20);
        tarkista(i.size() == QSize(60, 40) && (*nimi == 'a' ? vari.red() > 240 && vari.blue() < 15 : vari.blue() > 240 && qAbs(vari.alpha() - 128) < 4), "WebP muuntuu");
    }
    tarkista(Kuvahaku::muunna("RIFFxxxxWEBProskaa").isEmpty() && Kuvahaku::muunna("<svg/>").isEmpty() && Kuvahaku::muunna("").isEmpty(), "viallinen kuva hylataan");
    tarkista(kuvahaku.hae("http://x.fi/a.png").isEmpty() && kuvahaku.hae("file:///etc/passwd").isEmpty(), "vain https-kuvat");
    tarkista(QDir(k.path() + "/kuvat").entryList(QDir::Files).isEmpty(), "uloskirjaus tyhjentaa kuvat");
    tarkista(varoituksia == 0, "ei QML-varoituksia");
    return virheita ? 1 : 0;
}
#include "main.moc"
