// Mastodon-rajapinnan kutsut. Yksi pyynto kerrallaan.
var OIKEUDET = "read write:statuses write:favourites";
var OSOITE = "urn:ietf:wg:oauth:2.0:oob";
var uusi = null; // kesken oleva kirjautuminen

function lomake(o) {
    var r = [];
    for (var k in o) r.push(encodeURIComponent(k) + "=" + encodeURIComponent(o[k]));
    return r.join("&");
}

function aloita() {
    if (apu.lue("avain")) { sivu = "koti"; haeKoti(""); }
}

function virhe(t) { tyossa = false; ilmoitus = t; }

function kirjaudu(palvelin) {
    var p = palvelin.replace(/^\s*(https?:\/\/)?/i, "").replace(/[\/\s].*$/, "").toLowerCase();
    if (!/^[a-z0-9-]+(\.[a-z0-9-]+)+$/.test(p)) { ilmoitus = "Tarkista palvelimen osoite."; return; }
    uusi = { palvelin: p };
    tyossa = true; ilmoitus = "Tarkistetaan suojaus...";
    tls.tarkistaVarmennus("suojaus", p);
}

function tuo() {
    var t = apu.tuoKirjautuminen(), d = null;
    if (!t) { ilmoitus = "Tiedostoa e7don.txt ei löytynyt Installs-kansiosta."; return; }
    try { d = JSON.parse(t); } catch (e) { }
    if (!d || !d.palvelin || !d.avain) { ilmoitus = "Tiedosto e7don.txt on virheellinen."; return; }
    uusi = d;
    tyossa = true; ilmoitus = "Tarkistetaan suojaus...";
    tls.tarkistaVarmennus("suojaus", d.palvelin);
}

function valtuutus() {
    return "https://" + uusi.palvelin + "/oauth/authorize?" + lomake({ response_type: "code",
        client_id: uusi.id, redirect_uri: OSOITE, scope: OIKEUDET });
}

function annaKoodi(koodi) {
    var k = koodi.replace(/\s/g, "");
    if (!k) { ilmoitus = "Kirjoita selaimen näyttämä koodi."; return; }
    tyossa = true; ilmoitus = "Kirjaudutaan...";
    tls.laheta("avain", uusi.palvelin, "/oauth/token", lomake({ grant_type: "authorization_code",
        client_id: uusi.id, client_secret: uusi.salaisuus, redirect_uri: OSOITE, code: k, scope: OIKEUDET }));
}

function tallenna() {
    var ok = true, k = ["palvelin", "id", "salaisuus", "avain"];
    for (var i = 0; i < k.length; ++i) ok = apu.tallenna(k[i], uusi[k[i]] || "") && ok;
    uusi = null;
    if (!ok) { apu.unohdaKaikki(); virhe("Kirjautumista ei voitu tallentaa."); return; }
    sivu = "koti";
    haeKoti("");
}

function haeKoti(vanhemmat) {
    tyossa = true; ilmoitus = "Haetaan...";
    tls.hae(vanhemmat ? "lisaa" : "koti", apu.lue("palvelin"),
            "/api/v1/timelines/home?limit=20" + (vanhemmat ? "&max_id=" + encodeURIComponent(vanhemmat) : ""),
            apu.lue("avain"));
}

function kirjauduUlos() {
    tyossa = true; ilmoitus = "Kirjaudutaan ulos...";
    tls.laheta("ulos", apu.lue("palvelin"), "/oauth/revoke", lomake({ client_id: apu.lue("id"),
        client_secret: apu.lue("salaisuus"), token: apu.lue("avain") }));
}

function nollaa(t) {
    apu.unohdaKaikki(); julkaisut.clear(); tyossa = false; sivu = "alku"; ilmoitus = t;
}

function aika(iso) {
    var m = /^(\d+)-(\d+)-(\d+)T(\d+):(\d+):(\d+)/.exec(iso);
    if (!m) return "";
    var s = (new Date().getTime() - Date.UTC(m[1], m[2] - 1, m[3], m[4], m[5], m[6])) / 1000;
    if (s < 60) return "nyt";
    if (s < 3600) return Math.floor(s / 60) + " min";
    if (s < 86400) return Math.floor(s / 3600) + " t";
    return Math.floor(s / 86400) + " pv";
}

function nimi(tili) { return tili.display_name || tili.username; }

function rivi(s) {
    var j = s.reblog || s, liite = [], i;
    for (i = 0; i < j.media_attachments.length; ++i) {
        var m = j.media_attachments[i];
        liite.push((m.type == "image" ? "[Kuva" : m.type == "audio" ? "[Ääni" : "[Video")
                   + (m.description ? ": " + m.description : "") + "]");
    }
    if (j.poll) for (i = 0; i < j.poll.options.length; ++i) liite.push("( ) " + j.poll.options[i].title);
    return { tunnus: s.id, tehostaja: s.reblog ? nimi(s.account) + " tehosti" : "",
             nimi: nimi(j.account), tili: "@" + j.account.acct, aika: aika(j.created_at),
             varoitus: j.spoiler_text || (j.sensitive && liite.length ? "Arkaluonteista sisältöä" : ""),
             sisalto: apu.teksti(j.content), liitteet: liite.join("\n"), auki: false,
             luvut: j.replies_count + " vastausta   " + j.reblogs_count + " tehostusta   "
                    + j.favourites_count + " tykkäystä" };
}

function valmis(tunnus, http, vika, varmenneVirhe, runko) {
    var d = null;
    if (tunnus == "suojaus") {
        if (http > 0 || (!varmenneVirhe && !vika)) { uusi = null; virhe("Varmenteiden tarkistus ei toimi. Kirjautuminen estettiin."); return; }
        if (!varmenneVirhe) { virhe("Yhteys ei onnistunut: " + vika); return; }
        if (uusi.avain) { tallenna(); return; }
        ilmoitus = "Rekisteröidään sovellus...";
        tls.laheta("sovellus", uusi.palvelin, "/api/v1/apps", lomake({ client_name: "E7don",
            redirect_uris: OSOITE, scopes: OIKEUDET, website: "https://github.com/ohmitek/e7don" }));
        return;
    }
    if (tunnus == "ulos") {
        if (http == 200) nollaa("Kirjauduit ulos.");
        else nollaa("Tunnus poistettiin puhelimesta, mutta palvelin ei vahvistanut uloskirjausta. Poista E7don myös palvelimen asetuksista.");
        return;
    }
    if (vika) { virhe(varmenneVirhe ? "Varmenne hylättiin: " + varmenneVirhe : vika); return; }
    if (http == 401 && (tunnus == "koti" || tunnus == "lisaa")) { nollaa("Kirjautuminen on vanhentunut. Kirjaudu uudelleen."); return; }
    try { d = JSON.parse(runko); } catch (e) { }
    if (http != 200 || !d) {
        virhe("Palvelin vastasi " + http + (d && (d.error_description || d.error) ? ": " + (d.error_description || d.error) : ""));
        return;
    }
    if (tunnus == "sovellus") {
        uusi = { palvelin: uusi.palvelin, id: d.client_id, salaisuus: d.client_secret };
        tyossa = false; ilmoitus = ""; sivu = "koodi";
    } else if (tunnus == "avain") {
        uusi = { palvelin: uusi.palvelin, id: uusi.id, salaisuus: uusi.salaisuus, avain: d.access_token };
        tallenna();
    } else {
        if (tunnus == "koti") { julkaisut.clear(); lista.positionViewAtBeginning(); }
        for (var i = 0; i < d.length; ++i) julkaisut.append(rivi(d[i]));
        loppu = d.length == 0;
        tyossa = false; ilmoitus = julkaisut.count ? "" : "Aikajana on tyhjä.";
    }
}
