// Runs the phone QML on a computer against a fake server: uitest QML_DIR TIMELINE.json IMAGE_DIR
#include <QBuffer>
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
#include "kuvavalitsin.h"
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
    QString poistettu;
    Q_INVOKABLE QString linkki() { return viimePolku.contains("max_id") ? "" : "<https://x.fi/api/v1/bookmarks?limit=20&max_id=555>; rel=\"next\", <https://x.fi/api/v1/bookmarks?min_id=9>; rel=\"prev\""; }
    Q_INVOKABLE void poista(const QString &t, const QString &, const QString &polku, const QString &) { poistettu = polku; vastaa(t, 200, json(julkaisu(0))); }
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
        else if (t == "profiili") {
            QJsonObject o = julkaisu(2)["account"].toObject();
            if (polku.contains("lookup")) o["acct"] = "mina";
            vastaa(t, 200, json(o));
        }
        else if (t == "suhde") vastaa(t, 200, "[{\"following\":false,\"followed_by\":true}]");
        else if (t == "haku") vastaa(t, 200, json(QJsonObject{{"accounts", QJsonArray{julkaisu(1)["account"]}},
            {"hashtags", QJsonArray{QJsonObject{{"name", "nokia"}}}}, {"statuses", QJsonArray{julkaisu(3)}}}));
        else if (t == "tilit") vastaa(t, 200, QString::fromUtf8("[{\"display_name\":\"Matti \xF0\x9F\x98\x80\",\"username\":\"m\",\"acct\":\"m@x.fi\"}]"));
        else vastaa(t, 200, aikajana);
    }
    Q_INVOKABLE void laheta(const QString &t, const QString &, const QString &polku, const QString &lomake,
                            const QString &avain = QString(), const QString &kerta = QString())
    {
        viimeLomake = lomake; viimePolku = polku; viimeAvain = avain; viimeKerta = kerta;
        QJsonObject o = julkaisu(0);
        if (polku.endsWith("/bookmark")) o["bookmarked"] = true;
        if (polku.endsWith("/favourite")) { o["favourited"] = true; o["favourites_count"] = 7; }
        vastaa(t, 200, t == "sovellus" ? "{\"client_id\":\"ID\",\"client_secret\":\"SAL\"}"
                     : t == "avain" ? "{\"access_token\":\"AVAIN\",\"scope\":\"read write:follows write:media write:bookmarks\"}" : t == "aani" ? "{\"id\":\"33\",\"voted\":true,\"own_votes\":[1],\"votes_count\":4,\"options\":[{\"title\":\"Joo\",\"votes_count\":1},{\"title\":\"Ei\",\"votes_count\":3}]}" : t == "seuraa" ? "{\"following\":true,\"followed_by\":true}" : t == "teko" || t == "julkaistu" ? json(o) : "{}");
    }
    QByteArray viimeKuva;
    Q_INVOKABLE bool lahetaKuva(const QString &t, const QString &, const QString &polku, const QString &tiedosto,
                                const QString &kuvaus, const QString &avain)
    {
        viimeKuva = Kuvavalitsin::valmistele(tiedosto); viimePolku = polku; viimeLomake = kuvaus; viimeAvain = avain;
        if (viimeKuva.isEmpty()) return false;
        vastaa(t, 202, "{\"id\":\"77\",\"url\":null}");
        return true;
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
    QFile f(v[2]); f.open(QIODevice::ReadOnly); {
        // The first post gets a custom emoji and a poll, and it is "mine".
        QJsonArray l = QJsonDocument::fromJson(f.readAll()).array();
        QJsonObject o = l[0].toObject(), t = o["account"].toObject();
        const QJsonArray h{QJsonObject{{"shortcode", "testi"}, {"static_url", l[1].toObject()["account"].toObject()["avatar_static"]}}};
        o["content"] = "<p>Hymi\xC3\xB6 :testi: ja :outo: t\xC3\xA4ss\xC3\xA4</p>"; o["emojis"] = h;
        o["content"] = o["content"].toString() + QString::fromUtf8("<p><a href=\"https://esimerkki.fi/pitka/polku?a=1&amp;b=2\" rel=\"nofollow noopener\"><span class=\"invisible\">https://</span><span class=\"ellipsis\">esimerkki.fi/pitka/pol</span><span class=\"invisible\">ku?a=1&amp;b=2</span></a> "
            "<a href=\"https://uutiset.fi/juttu\">uutiset.fi/juttu</a> <a href=\"https://x.fi/tags/a\" class=\"mention hashtag\" rel=\"tag\">#<span>a</span></a></p>");
        o["card"] = QJsonObject{{"url", "https://uutiset.fi/juttu"}, {"title", QString::fromUtf8("Uutisen otsikko, joka on sen verran pitk\xC3\xA4, ett\xC3\xA4 se jatkuu varmasti toiselle riville asti")}, {"image", h[0].toObject()["static_url"]}}; o["spoiler_text"] = ""; o["sensitive"] = false;
        o["poll"] = QJsonObject{{"id", "33"}, {"expired", false}, {"voted", false}, {"multiple", false}, {"votes_count", 3},
            {"options", QJsonArray{QJsonObject{{"title", "Joo"}, {"votes_count", 1}}, QJsonObject{{"title", "Ei"}, {"votes_count", 2}}}}};
        t["acct"] = "mina"; o["account"] = t; l[0] = o;
        tls.aikajana = QString::fromUtf8(QJsonDocument(l).toJson());
    }
    Kuuntelija kuuntelija;
    Kuvahaku kuvahaku(k.path() + "/kuvat");
    int haettu = 0, epaonnistui = 0;
    QObject::connect(&kuvahaku, &Kuvahaku::haettu, [&](const QString &o, const QString &t) {
        ++(t.isEmpty() ? epaonnistui : haettu); if (t.isEmpty()) printf("kuvaa ei saatu: %s\n", qPrintable(o)); });
    // Large image with EXIF orientation 6 (rotate 90 degrees clockwise): the left half is red.
    QDir().mkpath(k.path() + "/puhelin/Camera");
    {
        QImage i(2000, 1000, QImage::Format_RGB32); i.fill(Qt::blue);
        for (int y = 0; y < 1000; ++y) for (int x = 0; x < 1000; ++x) i.setPixel(x, y, 0xffff0000);
        QByteArray j; QBuffer b(&j); b.open(QIODevice::WriteOnly); i.save(&b, "JPG", 90);
        const QByteArray exif = QByteArray::fromHex("ffe1002245786966000049492a00080000000100120103000100000006000000000000000000").left(36);
        j.insert(2, exif);
        QFile w(k.path() + "/puhelin/Camera/\xC3\xA4 kuva.jpg"); w.open(QIODevice::WriteOnly); w.write(j); w.close();
        i.save(k.path() + "/puhelin/toinen.png");
        QFile rikki(k.path() + "/rikki.jpg"); rikki.open(QIODevice::WriteOnly); rikki.write("roskaa");
    }
    Kuvavalitsin valitsin(QStringList() << k.path() + "/puhelin" << "/olematon");
    QQuickView n;
    n.rootContext()->setContextProperty("valitsin", &valitsin);
    n.rootContext()->setContextProperty("kuuntelija", &kuuntelija);
    int varoituksia = 0;
    QObject::connect(n.engine(), &QQmlEngine::warnings, [&](const QList<QQmlError> &l) {
        for (const QQmlError &e : l) { if (e.description().contains("Implicitly defined onFoo")) continue; // Qt 4 needs this form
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
        // grabWindow() does not work offscreen without OpenGL.
        QSharedPointer<QQuickItemGrabResult> g = n.rootObject()->grabToImage();
        QEventLoop l;
        if (g) QObject::connect(g.data(), &QQuickItemGrabResult::ready, &l, &QEventLoop::quit);
        QTimer::singleShot(3000, &l, &QEventLoop::quit);
        l.exec();
        tarkista(g && g->saveToFile(QString(v[3]) + "/" + t + ".png"), qPrintable(t));
    };
    // No visible button may cross the screen edge.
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
        auto suomeksi = [&] { r->setProperty("kieli", "fi"); odota(60); const bool ok = mahtuu(n.rootObject()); r->setProperty("kieli", "en"); odota(60); return ok; };
        kaappaa(t); tarkista(mahtuu(n.rootObject()) && suomeksi(), "napit mahtuvat vaakaan");
        n.resize(360, 640); odota(250);
        tarkista(r->property("pysty").toBool() && mahtuu(n.rootObject()) && suomeksi(), "napit mahtuvat pystyyn");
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
    tarkista(haettu >= 3 && epaonnistui == 0, "kuvat latautuvat"); tarkista(kuvahaku.kattelyja() < haettu, "yhteytta kaytetaan uudelleen");
    kuva("3-koti");
    r->setProperty("lukematta", 150);
    for (const QSize &koko : {QSize(360, 640), QSize(640, 360)}) for (const char *kieli : {"en", "fi"}) {
        n.resize(koko); r->setProperty("kieli", kieli); odota(250);
        tarkista(js("palkki.height == 56 && logo.visible && logo.status == Image.Ready && !otsake.truncated").toBool(), "logo, otsikko ja napit samalla rivilla"); }
    kaappaa("3c-koti-99"); n.resize(360, 640); odota(250);
    kaappaa("3b-koti-pysty-99"); r->setProperty("kieli", "en"); r->setProperty("lukematta", 3); n.resize(640, 360); odota(100);
    js("julkaisut.setProperty(0,'varoitus','Testivaroitus')"); odota(); kuva("4-varoitus");
    js("vierita(aikajana,500)"); odota(); kuva("5-vieritetty");
    js("L.haeKoti(julkaisut.get(julkaisut.count-1).tunnus)"); odota();
    tarkista(js("julkaisut.count").toInt() == 2 * maara && tls.viimePolku.contains("max_id="), "vanhemmat lisataan loppuun");
    js("julkaisut.setProperty(0,'varoitus','')");
    js("juuri.avaa(julkaisut.get(0).tunnus)"); odota(300);
    tarkista(sivu() == "ketju" && js("ketju.count").toInt() == 4, "keskustelu avautuu"); odota(1500);
    tarkista(js("ketju.get(1).linkit").toString() == "https://esimerkki.fi/pitka/polku?a=1&b=2" && js("JSON.parse(ketju.get(1).kortti).osoite").toString() == "https://uutiset.fi/juttu", "linkit tunnistetaan");
    tarkista(js("ketju.get(1).sisalto").toString().endsWith("esimerkki.fi/pitka/pol... uutiset.fi/juttu #a"), "osoite lyhenee tekstissa");
    js("ketju.setProperty(1, 'kortti', JSON.stringify({ osoite: 'https://uutiset.fi/juttu', otsikko: 'Uutisen otsikko, joka on sen verran pitkä, että se jatkuu varmasti toiselle ja kolmannellekin riville asti', kuva: ketju.get(1).naama }))");
    js("keskustelu.positionViewAtIndex(1, 2)"); odota(1500); kuva("7b-linkit");
 kuva("7-ketju");
    js("var o = JSON.parse(julkaisut.get(0).kuvalista)[0]; juuri.naytaKuva(o.osoite, 'Kuvan kuvausteksti', o.iso || julkaisut.get(1).naama)"); odota(600);
    tarkista(sivu() == "kuva", "kuva avautuu");
    kuvahaku.asetaTallennuskansio(k.path() + "/galleria"); js("kuvasivu.tallenna()");
    for (int i = 0; i < 60 && js("kuvasivu.tallentaa").toBool(); ++i) odota(250);
    const QStringList tallessa = QDir(k.path() + "/galleria").entryList(QDir::Files);
    tarkista(tallessa.size() == 1 && r->property("ilmoitus").toString().startsWith("Image saved:") && !QImage(k.path() + "/galleria/" + tallessa.value(0)).isNull(), "kuva tallentuu galleriaan");
    kuva("10-kuva");
    js("kuvahaku.tallenna('https://mementomori.social/ei-ole.jpg', isokuva.osoite)"); odota(1500);
    tarkista(r->property("ilmoitus").toString().contains(QString::fromUtf8("smaller version")) && QDir(k.path() + "/galleria").entryList(QDir::Files).size() == 2, "esikatselukuva varalla");
    js("L.takaisin()"); tarkista(sivu() == "ketju", "kuvasta takaisin");
    js("juuri.toimi(julkaisut.get(0).tunnus,'favourite')"); odota();
    tarkista(js("ketju.get(1).tykatty && julkaisut.get(0).tykatty && ketju.get(1).tykkayksia == 7").toBool(), "tykkays paivittyy");
    tarkista(js("ketju.get(1).kysely").toString().contains("\"auki\":true"), "kysely on auki"); kuva("21-kysely");
    js("juuri.aanesta('33', ',1,')"); odota();
    tarkista(tls.viimePolku == "/api/v1/polls/33/votes" && tls.viimeLomake == "choices%5B%5D=1" && js("JSON.parse(ketju.get(1).kysely).vaihtoehdot[1].osuus").toInt() == 75
             && js("JSON.parse(julkaisut.get(0).kysely).auki").toBool() == false, "aanestaminen"); kuva("22-tulos");
    js("juuri.kirjanmerkki(ketju.get(1).tunnus, true)"); odota(); tarkista(js("ketju.get(1).merkitty").toBool() && tls.viimePolku.endsWith("/bookmark"), "kirjanmerkki");
    js("juuri.vastaa(0)"); tarkista(js("syotto.text").toString().startsWith("@"), "vastaus mainitsee kirjoittajan"); js("L.takaisin()");
    js("juuri.tilit('1','favourited_by')"); odota(); tarkista(sivu() == "tilit", "tykkaajat avautuvat"); kuva("8-tilit");
    js("L.takaisin()"); tarkista(sivu() == "ketju", "takaisin keskusteluun");
    js("juuri.vastaa(1)"); odota();
    const QString alku = js("syotto.text").toString();
    tarkista(sivu() == "kirjoita" && !alku.contains("@mina "), "itsea ei mainita vastauksessa");
    js("syotto.text = syotto.text + 'Hei & moi ä'"); kuva("9-vastaus");
    js("L.julkaise(syotto.text)"); odota(500);
    tarkista(sivu() == "ketju" && js("L.pino.length").toInt() == 1 && js("syotto.text").toString().isEmpty(), "vastaus julkaistaan");
    tarkista(tls.viimeLomake.contains("in_reply_to_id=") && tls.viimeLomake.contains("Hei%20%26%20moi%20%C3%A4") && tls.viimeKerta == "abc123", "vastauksen tiedot");
    js("L.takaisin()"); tarkista(sivu() == "koti" && !r->property("voiPalata").toBool(), "takaisin aikajanalle");
    tarkista(r->property("lukematta").toInt() == 3, "lukemattomat nakyvat"); kuva("11-koti");
    js("L.haeIlmoitukset('')"); odota(1500);
    tarkista(sivu() == "ilmoitukset" && js("ilmoitukset.count").toInt() == 5 && js("ilmoitukset.get(3).otsikko").toString() == "A poll has ended", "ilmoitukset nakyvat"); kuva("12-ilmoitukset");
    tarkista(r->property("lukematta").toInt() == 0 && tausta.viimeLomake == "notifications%5Blast_read_id%5D=900", "ilmoitukset merkitaan luetuiksi");
    js("L.haeIlmoitukset(ilmoitukset.get(4).rivi)"); odota(); tarkista(js("ilmoitukset.count").toInt() == 10 && tls.viimePolku.contains("max_id=896"), "vanhemmat ilmoitukset");
    js("juuri.avaa(ilmoitukset.get(0).julkaisu)"); odota(300); tarkista(sivu() == "ketju", "ilmoituksesta keskusteluun");
    js("L.takaisin()"); tarkista(sivu() == "ilmoitukset", "takaisin ilmoituksiin");
    js("aikajana.contentY = 120; L.takaisin()"); tarkista(sivu() == "koti", "ilmoituksista aikajanalle");
    odota(90); tarkista(js("aikajana.contentY").toInt() == 122, "lista piirretaan uudelleen"); odota(250); tarkista(js("aikajana.contentY").toInt() == 120, "lista palaa paikalleen"); js("aikajana.contentY = 0");
    js("L.kirjoita(null)"); js("L.julkaise('  ')"); tarkista(sivu() == "kirjoita" && !r->property("tyossa").toBool(), "tyhjaa ei julkaista");
    // Attaching an image
    js("L.valitseKuva()"); odota(600);
    tarkista(sivu() == "valitse" && js("kuvaruudukko.count").toInt() == 2, "puhelimen kuvat loytyvat"); kuva("13-valitse");
    js("liitesivu.tiedosto = valitsin.kuvat().filter(function(x) { return /jpg$/.test(x); })[0]; kuvaus.teksti = 'Kuvaus ä'; sivu = 'liite'"); odota(500); kuva("14-liite");
    js("liitenappi.painettu()"); odota(900);
    tarkista(sivu() == "kirjoita" && js("liitteet.count").toInt() == 1 && tls.viimeLomake == QString::fromUtf8("Kuvaus ä"), "kuva liitetaan");
    const QImage lahetetty = QImage::fromData(tls.viimeKuva);
    tarkista(lahetetty.size() == QSize(640, 1280) && qRed(lahetetty.pixel(320, 200)) > 200 && qBlue(lahetetty.pixel(320, 1100)) > 200, "kuva pienenee ja kaantyy oikein");
    tarkista(!tls.viimeKuva.contains("Exif"), "metatiedot poistuvat"); odota(300); kuva("15-liitetty");
    js("L.julkaise('')"); odota(500);
    tarkista(sivu() == "koti" && tls.viimeLomake.contains("media_ids%5B%5D=77") && js("liitteet.count").toInt() == 0, "kuva julkaistaan ilman tekstia");
    tarkista(Kuvavalitsin::valmistele(QUrl::fromLocalFile(k.path() + "/rikki.jpg").toString()).isEmpty(), "rikkinainen kuva torjutaan");
    // Local timeline, menu, profile, search and hashtag
    js("valikko.visible = true"); kuva("16-valikko");
    js("vaihdaKieli()"); odota(300); tarkista(apu.lue("kieli") == "fi" && js("julkaisut.get(1).aika").toString() != "" && js("tr('Menu')").toString() == "Valikko" && js("maara(1, 'reply', 'replies') + maara(2, 'reply', 'replies')").toString() == "1 vastaus2 vastausta", "kieli vaihtuu suomeksi"); kaappaa("26-valikko-suomi");
    js("valikko.visible = false; vaihdaTeema()"); odota(300); tarkista(apu.lue("teema") == "musta", "musta teema"); kuva("27-koti-musta");
    js("juuri.avaa(julkaisut.get(0).tunnus)"); odota(900); kuva("28-ketju-musta"); js("L.takaisin()");
    js("L.kirjoita(null); syotto.text = 'Hei'"); odota(); kuva("29-kirjoita-musta"); js("L.takaisin()");
    r->setProperty("kieli", "fi"); js("vaihdaKieli()"); odota(300); js("vaihdaTeema()"); tarkista(apu.lue("kieli") == "en" && apu.lue("teema").isEmpty(), "takaisin englantiin ja tummaan");
    apu.tallenna("kieli", "fi"); // must survive logging out
    js("L.haeAikajana('local','',true)"); odota();
    tarkista(tls.viimePolku.contains("public?local=true") && !r->property("voiPalata").toBool() && r->property("aikajananLaji") == "local", "paikallinen aikajana"); kuva("17-paikallinen");
    js("L.haeAikajana('home','',true)"); odota();
    js("juuri.avaaProfiili('5')"); odota(1500);
    tarkista(sivu() == "profiili" && js("profiilinakyma.seuranta").toString() == "ei" && js("profiilijulkaisut.count").toInt() == maara, "profiili avautuu");
    tarkista(js("profiilinakyma.ylaosa > 100 && profiilinakyma.contentY == -profiilinakyma.ylaosa").toBool(), "profiilin tiedot nakyvat ylhaalla");
    kuva("18-profiili");
    js("vierita(profiilinakyma, 200); vierita(profiilinakyma, -200); vierita(profiilinakyma, -200)");
    tarkista(js("profiilinakyma.contentY == -profiilinakyma.ylaosa").toBool(), "nappaimilla paasee takaisin ylos");
    js("L.seuraa()"); odota(); tarkista(js("profiilinakyma.seuranta").toString() == "seuraat" && tls.viimePolku.endsWith("/follow"), "seuraaminen");
    js("juuri.avaa(profiilijulkaisut.get(0).tunnus)"); odota(300); tarkista(sivu() == "ketju", "profiilista keskusteluun");
    js("L.takaisin()"); tarkista(sivu() == "profiili", "takaisin profiiliin");
    js("L.takaisin()"); tarkista(sivu() == "koti", "profiilista aikajanalle");
    js("L.avaaProfiili('oma')"); odota(300); tarkista(js("profiilinakyma.seuranta").toString().isEmpty(), "omaa profiilia ei voi seurata"); js("L.takaisin()");
    js("L.siirry('haku','')"); js("hakukentta.teksti = 'nokia'; L.haku(' nokia ä ')"); odota(1200);
    tarkista(js("hakutulokset.count").toInt() == 3 && tls.viimePolku.endsWith("q=nokia%20%C3%A4"), "haku"); kuva("19-haku");
    js("juuri.avaaAihe('#nokia')"); odota(); tarkista(sivu() == "koti" && tls.viimePolku.contains("tag/nokia?") && r->property("voiPalata").toBool(), "aihe avautuu"); kuva("20-aihe");
    js("L.takaisin()"); tarkista(sivu() == "haku", "aiheesta hakuun");
    js("L.takaisin()"); odota(); tarkista(sivu() == "koti" && r->property("aikajananLaji") == "home" && !r->property("voiPalata").toBool(), "hausta kotiaikajanalle");
    // Bookmarks, content warning and deleting
    js("L.haeAikajana('kirjanmerkit','',true)"); odota(); tarkista(tls.viimePolku == "/api/v1/bookmarks?limit=20" && !r->property("loppu").toBool(), "kirjanmerkit"); kuva("23-kirjanmerkit");
    js("L.haeKoti('x')"); odota(); tarkista(tls.viimePolku.endsWith("&max_id=555") && r->property("loppu").toBool(), "kirjanmerkkien sivutus");
    js("L.haeAikajana('home','',true)"); odota();
    js("L.kirjoita(null); editori.varoitetaan = true; varoituskentta.teksti = 'Ruoka'; syotto.text = 'Hei'"); odota(); kuva("24-varoitus");
    js("L.julkaise(syotto.text)"); odota(500); tarkista(tls.viimeLomake.contains("spoiler_text=Ruoka"), "sisaltovaroitus lahtee");
    js("L.kirjoita(null)"); tarkista(!js("editori.varoitetaan").toBool() && js("varoituskentta.teksti").toString().isEmpty(), "varoitus nollautuu"); js("L.takaisin()");
    js("juuri.avaa(julkaisut.get(0).tunnus)"); odota(300);
    tarkista(js("ketju.get(1).oma && !ketju.get(0).oma").toBool(), "vain omat voi poistaa");
    js("juuri.kysyPoisto(ketju.get(1).tunnus)"); kuva("25-poisto"); tarkista(tls.poistettu.isEmpty(), "poisto kysyy ensin"); js("vahvistus.visible = false");
    const QString pois = js("ketju.get(1).tunnus").toString();
    js("L.poistaJulkaisu(ketju.get(1).tunnus)"); odota(300);
    tarkista(tls.poistettu == "/api/v1/statuses/" + pois && sivu() == "koti" && js("julkaisut.count").toInt() == maara - 1, "julkaisu poistuu");
    // Old login without the newer scopes
    apu.tallenna("oikeudet", ""); js("L.kirjoita(null)"); js("L.valitseKuva()");
    tarkista(sivu() == "kirjoita" && r->property("ilmoitus").toString().contains("new login"), "vanha kirjautuminen ohjataan uusimaan");
    js("L.takaisin()");
    tls.vanhentunut = true; js("L.haeKoti('')"); odota();
    tarkista(sivu() == "alku" && apu.lue("avain").isEmpty(), "vanhentunut avain poistetaan"); tarkista(apu.lue("kieli") == "fi" && apu.lue("edellinen") == "mementomori.social", "asetukset sailyvat"); kuva("6-vanhentunut");
    tarkista(Apu::teksti("<p>a &amp;lt; b<br/>c&#39;d</p><p><a href=\"x\"><span>#</span>t</a> &#x1F600;</p>")
             == QString::fromUtf8("a &lt; b\nc'd\n\n#t \xF0\x9F\x98\x80"), "HTML tekstiksi");
    const QString e = Apu::emojit(QString::fromUtf8("a<b \xF0\x9F\x91\x8D\xF0\x9F\x8F\xBD \xF0\x9F\x87\xAB\xF0\x9F\x87\xAE \xE2\x9D\xA4\xEF\xB8\x8F 1"));
    tarkista(e.contains("a&lt;b") && e.contains("1f44d.png") && e.contains("1f1eb-1f1ee.png") && e.contains("2764.png") && !e.contains("1f3fd") && e.endsWith(" 1"), "emojit kuviksi");
    tarkista(Apu::emojit("Tavallinen 123 #teksti \xC3\xA4").isEmpty(), "tavallinen teksti ennallaan");
    tarkista(Apu::linkit("<a href=\"javascript:x\">a</a><a href=\"file:///c\">b</a><a class=\"u-url mention\" href=\"https://x.fi/@a\">c</a>").isEmpty(), "vain verkkolinkit");
    const QString om = Apu::emojit(":a: <b> :c: 12:30:45", "a file:///x/1\nc https://paha.fi/x");
    tarkista(om.startsWith("<img src=\"file:///x/1\"") && om.endsWith(" &lt;b&gt; :c: 12:30:45"), "omat hymiot kuviksi");
    tarkista(Apu::siivoa(QString::fromUtf8("\xF0\x9D\x97\xAF\xE2\x80\x8B!")) == "b!", "koristekirjaimet");
    for (const char *nimi : {"a", "b"}) {
        QFile w(QString(v[3]) + "/" + nimi + ".webp"); w.open(QIODevice::ReadOnly);
        const QImage i = QImage::fromData(Kuvahaku::muunna(w.readAll()));
        const QColor vari = i.pixelColor(30, 20);
        tarkista(i.size() == QSize(60, 40) && (*nimi == 'a' ? vari.red() > 240 && vari.blue() < 15 : vari.blue() > 240 && qAbs(vari.alpha() - 128) < 4), "WebP muuntuu");
    }
    // Settings of the old name E7don are taken over.
    qputenv("TMPDIR", k.path().toLocal8Bit());
    { Apu vanha(k.path() + "/e7don.ini"); vanha.tallenna("avain", "VANHA"); }
    { Apu uusi(Apu::oletustiedosto()); tarkista(uusi.lue("avain") == "VANHA" && QFile::exists(k.path() + "/nokidon.ini") && !QFile::exists(k.path() + "/e7don.ini"), "vanhat asetukset siirtyvat"); }
    tarkista(Kuvahaku::muunna("RIFFxxxxWEBProskaa").isEmpty() && Kuvahaku::muunna("<svg/>").isEmpty() && Kuvahaku::muunna("").isEmpty(), "viallinen kuva hylataan");
    tarkista(kuvahaku.hae("http://x.fi/a.png").isEmpty() && kuvahaku.hae("file:///etc/passwd").isEmpty(), "vain https-kuvat");
    tarkista(QDir(k.path() + "/kuvat").entryList(QDir::Files).isEmpty(), "uloskirjaus tyhjentaa kuvat");
    tarkista(varoituksia == 0, "ei QML-varoituksia");
    return virheita ? 1 : 0;
}
#include "main.moc"
