// Mastodon-rajapinnan kutsut. Yksi pyynto kerrallaan.
var OIKEUDET = "read write:statuses write:favourites write:media write:follows";
var OSOITE = "urn:ietf:wg:oauth:2.0:oob";
var uusi = null; // kesken oleva kirjautuminen
// Palaaminen: pinossa ovat edelliset sivut, nykyinen kertoo mita kullakin sivulla on ladattuna.
var pino = [], nykyinen = { koti: "home" }, palaava = null, juurena = false, haettava = "home";
var vastattava = "", kertatunnus = "", kohde = "", avattava = null, suhde = null;

function lomake(o) {
    var r = [];
    for (var k in o) {
        var a = o[k] instanceof Array ? o[k] : [o[k]];
        for (var i = 0; i < a.length; ++i) r.push(encodeURIComponent(k) + "=" + encodeURIComponent(a[i]));
    }
    return r.join("&");
}

function aloita() {
    if (!apu.lue("avain")) return;
    sivu = "koti";
    if (apu.lue("tili")) { haeKoti(""); return; }
    tyossa = true; ilmoitus = "Haetaan...";
    tls.hae("tili", apu.lue("palvelin"), "/api/v1/accounts/verify_credentials", apu.lue("avain"));
}

function virhe(t) {
    if (palaava) { pino.push(palaava); palaava = null; voiPalata = true; }
    juurena = false; tyossa = false; ilmoitus = t;
}

// Kutsutaan, kun uuden sivun sisalto on valmis.
function siirry(s, t) {
    if (juurena) pino = [];
    else if (!palaava && !(sivu == s && nykyinen[s] == t)) pino.push({ sivu: sivu, tunnus: nykyinen[sivu] || "" });
    juurena = false; palaava = null;
    nykyinen[s] = t; sivu = s;
    voiPalata = pino.length > 0;
}

function takaisin() {
    if (tyossa) {
        if (sivu == "kirjoita" || sivu == "liite") return;
        tls.peru(); tyossa = false; juurena = false;
    }
    ilmoitus = ""; palaava = null;
    if (sivu == "kuva") { sivu = kuvasivu.paluu; return; }
    if (sivu == "valitse") { sivu = "kirjoita"; return; }
    if (sivu == "liite") { sivu = "valitse"; return; }
    var e = pino.pop() || { sivu: "koti", tunnus: "home" };
    voiPalata = pino.length > 0;
    if ((e.sivu != "koti" && e.sivu != "ketju" && e.sivu != "profiili") || nykyinen[e.sivu] == e.tunnus) { sivu = e.sivu; return; }
    if (e.sivu == "koti") haeAikajana(e.tunnus, "");
    else if (e.sivu == "ketju") avaa(e.tunnus);
    else avaaProfiili(e.tunnus);
    palaava = e;
}

// Vanhalla kirjautumisella ei ole uusia oikeuksia.
function saako(oikeus) {
    if ((" " + apu.lue("oikeudet") + " ").indexOf(" " + oikeus + " ") >= 0) return true;
    ilmoitus = "Tämä vaatii uuden kirjautumisen: Valikko, Kirjaudu ulos ja kirjaudu uudelleen.";
    return false;
}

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

function valtuutus(paluu) {
    uusi.paluu = paluu;
    return "https://" + uusi.palvelin + "/oauth/authorize?" + lomake({ response_type: "code",
        client_id: uusi.id, redirect_uri: paluu, scope: OIKEUDET, state: uusi.tila });
}

function annaKoodi(koodi) {
    var k = koodi.replace(/\s/g, "");
    if (!k) { ilmoitus = "Kirjoita selaimen näyttämä koodi."; return; }
    tyossa = true; ilmoitus = "Kirjaudutaan...";
    tls.laheta("avain", uusi.palvelin, "/oauth/token", lomake({ grant_type: "authorization_code",
        client_id: uusi.id, client_secret: uusi.salaisuus, redirect_uri: uusi.paluu || OSOITE, code: k, scope: OIKEUDET }));
}

function tallenna() {
    var ok = true, k = ["palvelin", "id", "salaisuus", "avain", "oikeudet"];
    for (var i = 0; i < k.length; ++i) ok = apu.tallenna(k[i], uusi[k[i]] || "") && ok;
    uusi = null;
    kuuntelija.lopeta();
    if (!ok) { apu.unohdaKaikki(); virhe("Kirjautumista ei voitu tallentaa."); return; }
    aloita();
}

// laji: home, local tai #aihe
function haeAikajana(laji, vanhemmat, juureksi) {
    haettava = laji; juurena = !!juureksi;
    tyossa = true; ilmoitus = "Haetaan...";
    var o = laji == "home" ? "home?" : laji == "local" ? "public?local=true&" : "tag/" + encodeURIComponent(laji.substr(1)) + "?";
    tls.hae(vanhemmat ? "lisaa" : "koti", apu.lue("palvelin"), "/api/v1/timelines/" + o + "limit=20"
            + (vanhemmat ? "&max_id=" + encodeURIComponent(vanhemmat) : ""), apu.lue("avain"));
}

function haeKoti(vanhemmat) { haeAikajana(nykyinen.koti, vanhemmat); }

function kirjauduUlos() {
    tyossa = true; ilmoitus = "Kirjaudutaan ulos...";
    tls.laheta("ulos", apu.lue("palvelin"), "/oauth/revoke", lomake({ client_id: apu.lue("id"),
        client_secret: apu.lue("salaisuus"), token: apu.lue("avain") }));
}

function nollaa(t) {
    tausta.peru(); lukematta = 0; ilmoitukset.clear();
    apu.unohdaKaikki(); kuvahaku.tyhjenna(); julkaisut.clear(); ketju.clear(); tililuettelo.clear();
    profiilijulkaisut.clear(); hakutulokset.clear(); liitteet.clear();
    pino = []; nykyinen = { koti: "home" }; palaava = null; juurena = false; voiPalata = false; aikajananLaji = "home"; tyossa = false; sivu = "alku"; ilmoitus = t;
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
    var j = s.reblog || s, liite = [], kuvat = [], maininnat = [], i;
    for (i = 0; i < j.media_attachments.length; ++i) {
        var m = j.media_attachments[i], pieni = m.meta && m.meta.small ? m.meta.small : {};
        if (m.preview_url && (m.type == "image" || m.type == "gifv" || m.type == "video")) {
            kuvat.push({ osoite: m.preview_url, teksti: apu.siivoa(m.description || ""),
                         suhde: pieni.width && pieni.height ? pieni.width / pieni.height : 1.6, video: m.type != "image" });
            continue;
        }
        liite.push((m.type == "image" ? "[Kuva" : m.type == "audio" ? "[Ääni" : "[Video")
                   + (m.description ? ": " + m.description : "") + "]");
    }
    if (j.poll) for (i = 0; i < j.poll.options.length; ++i) liite.push("( ) " + j.poll.options[i].title);
    for (i = 0; i < j.mentions.length; ++i) maininnat.push(j.mentions[i].acct);
    return { rivi: s.id, tunnus: j.id, tehostaja: s.reblog ? apu.siivoa(nimi(s.account)) + " tehosti" : "",
             nimi: apu.siivoa(nimi(j.account)), tili: "@" + j.account.acct, tiliId: j.account.id, aika: aika(j.created_at),
             varoitus: apu.siivoa(j.spoiler_text) || (j.sensitive && (liite.length || kuvat.length) ? "Arkaluonteista sisältöä" : ""),
             sisalto: apu.teksti(j.content), liitteet: apu.siivoa(liite.join("\n")), auki: false,
             kuvalista: kuvat.length ? JSON.stringify(kuvat) : "", naama: j.account.avatar_static || "",
             osoite: j.url && /^https:/.test(j.url) ? j.url : "", nakyvyys: j.visibility,
             maininnat: maininnat.join(" "), otsikko: j.spoiler_text || "",
             vastauksia: j.replies_count, tehostuksia: j.reblogs_count, tykkayksia: j.favourites_count,
             tykatty: !!j.favourited, tehostettu: !!j.reblogged };
}

function pyyda(tunnus, osoite) {
    tyossa = true; ilmoitus = "Haetaan...";
    tls.hae(tunnus, apu.lue("palvelin"), "/api/v1/statuses/" + encodeURIComponent(kohde) + osoite, apu.lue("avain"));
}

function avaa(tunnus) {
    kohde = tunnus;
    pyyda("julkaisu", "");
}

function tilit(tunnus, luettelo) {
    tililuettelo.clear();
    kohde = tunnus; haettava = tunnus + luettelo;
    tilinakyma.otsikko = luettelo == "favourited_by" ? "Tykkääjät" : "Tehostajat";
    pyyda("tilit", "/" + luettelo + "?limit=80");
}

function haeIlmoitukset(vanhemmat) {
    tyossa = true; ilmoitus = "Haetaan...";
    tls.hae(vanhemmat ? "ilmoituksiaLisaa" : "ilmoitukset", apu.lue("palvelin"),
            "/api/v1/notifications?limit=20" + (vanhemmat ? "&max_id=" + encodeURIComponent(vanhemmat) : ""), apu.lue("avain"));
}

// Taustahaut: lukemattomien maara ja luetuksi merkitseminen.
function haeLuku() {
    if (apu.lue("avain")) tausta.hae("luku", apu.lue("palvelin"), "/api/v1/notifications/unread_count", apu.lue("avain"));
}

function merkitseLuetuksi(tunnus) {
    tausta.peru();
    lukematta = 0;
    tausta.laheta("merkki", apu.lue("palvelin"), "/api/v1/markers",
                  lomake({ "notifications[last_read_id]": tunnus }), apu.lue("avain"));
}

function taustaValmis(tunnus, http, runko) {
    if (tunnus != "luku" || http != 200) return;
    try { lukematta = JSON.parse(runko).count || 0; } catch (e) { }
}

var TEOT = { mention: "mainitsi sinut", favourite: "tykkäsi julkaisustasi", reblog: "tehosti julkaisuasi",
             follow: "alkoi seurata sinua", follow_request: "haluaa seurata sinua", poll: "Kysely päättyi",
             status: "julkaisi", update: "muokkasi julkaisua", quote: "lainasi julkaisuasi" };

function ilmoitusrivi(n) {
    var s = n.status, t = n.account, laji = n.type;
    if (laji == "mention" && s && s.in_reply_to_id && s.in_reply_to_account_id) laji = "vastaus";
    var teko = laji == "vastaus" ? "vastasi" : TEOT[laji] || "Ilmoitus: " + laji;
    return { rivi: n.id, aihe: "", tiliId: t ? t.id : "", julkaisu: s ? s.id : "", osoite: t && /^https:/.test(t.url || "") ? t.url : "",
             otsikko: laji == "poll" || !t ? teko : apu.siivoa(nimi(t)) + " " + teko,
             naama: t ? t.avatar_static || "" : "", aika: aika(n.created_at),
             ote: s ? apu.siivoa(s.spoiler_text) || apu.teksti(s.content).replace(/\s+/g, " ").substr(0, 200) : t ? "@" + t.acct : "" };
}

function toimi(tunnus, teko) {
    tyossa = true; ilmoitus = "Lähetetään...";
    tls.laheta("teko", apu.lue("palvelin"), "/api/v1/statuses/" + encodeURIComponent(tunnus) + "/" + teko, "", apu.lue("avain"));
}

function avaaProfiili(tunnus) {
    tyossa = true; ilmoitus = "Haetaan...";
    tls.hae("profiili", apu.lue("palvelin"), "/api/v1/accounts/" + (tunnus == "oma"
            ? "lookup?acct=" + encodeURIComponent(apu.lue("tili")) : encodeURIComponent(tunnus)), apu.lue("avain"));
}

function haeProfiilijulkaisut(tunnus, vanhemmat) {
    tyossa = true; ilmoitus = "Haetaan...";
    tls.hae(vanhemmat ? "profiiliLisaa" : "profiilijulkaisut", apu.lue("palvelin"), "/api/v1/accounts/" + encodeURIComponent(tunnus)
            + "/statuses?exclude_replies=true&limit=20" + (vanhemmat ? "&max_id=" + encodeURIComponent(vanhemmat) : ""), apu.lue("avain"));
}

function asetaSuhde(r) {
    profiilinakyma.seuranta = r.following ? "seuraat" : r.requested ? "pyydetty" : "ei";
    profiilinakyma.seuraaSinua = !!r.followed_by;
}

function seuraa() {
    if (!saako("write:follows")) return;
    tyossa = true; ilmoitus = "Lähetetään...";
    tls.laheta("seuraa", apu.lue("palvelin"), "/api/v1/accounts/" + encodeURIComponent(profiilinakyma.tunnus)
               + (profiilinakyma.seuranta == "ei" ? "/follow" : "/unfollow"), "", apu.lue("avain"));
}

function haku(t) {
    var q = t.replace(/^\s+|\s+$/g, "");
    if (!q) { ilmoitus = "Kirjoita hakusana."; return; }
    tyossa = true; ilmoitus = "Haetaan...";
    tls.hae("haku", apu.lue("palvelin"), "/api/v2/search?resolve=true&limit=15&q=" + encodeURIComponent(q), apu.lue("avain"));
}

function valitseKuva() {
    if (!saako("write:media")) return;
    if (liitteet.count >= 4) { ilmoitus = "Julkaisuun mahtuu neljä kuvaa."; return; }
    kuvaruudukko.model = valitsin.kuvat();
    ilmoitus = kuvaruudukko.count ? "" : "Kuvia ei löytynyt.";
    sivu = "valitse";
}

function lahetaKuva() {
    if (!tls.lahetaKuva("media", apu.lue("palvelin"), "/api/v2/media", liitesivu.tiedosto, kuvaus.teksti, apu.lue("avain")))
        virhe("Kuvaa ei voitu lukea.");
    else ilmoitus = "Lähetetään kuvaa...";
}

function kirjoita(r) {
    var alku = "", oma = apu.lue("tili");
    vastattava = r ? r.tunnus : "";
    if (r) {
        var m = [r.tili.substr(1)].concat(r.maininnat ? r.maininnat.split(" ") : []), nahty = {};
        for (var i = 0; i < m.length; ++i)
            if (m[i] != oma && !nahty[m[i]]) { nahty[m[i]] = true; alku += "@" + m[i] + " "; }
    }
    kertatunnus = tls.satunnainen();
    editori.varoitus = r ? r.otsikko : "";
    editori.vastausTeksti = r ? "Vastaus: " + r.nimi : "Uusi julkaisu";
    editori.nakyvyys = r ? r.nakyvyys : "public";
    editori.alusta(alku);
    liitteet.clear();
    ilmoitus = ""; siirry("kirjoita", "");
}

function julkaise(t) {
    if (!t.replace(/\s/g, "") && !liitteet.count) { ilmoitus = "Kirjoita ensin jotain."; return; }
    var o = { status: t, visibility: editori.nakyvyys };
    if (vastattava) o.in_reply_to_id = vastattava;
    if (editori.varoitus) o.spoiler_text = editori.varoitus;
    if (liitteet.count) {
        o["media_ids[]"] = [];
        for (var i = 0; i < liitteet.count; ++i) o["media_ids[]"].push(liitteet.get(i).tunnus);
    }
    tyossa = true; ilmoitus = "Julkaistaan...";
    tls.laheta("julkaistu", apu.lue("palvelin"), "/api/v1/statuses", lomake(o), apu.lue("avain"), kertatunnus);
}

// Paivittaa saman julkaisun kaikissa luetteloissa.
function paivita(s) {
    var u = rivi(s), l = [julkaisut, ketju, profiilijulkaisut], k = ["tykatty", "tehostettu", "vastauksia", "tehostuksia", "tykkayksia"];
    for (var a = 0; a < l.length; ++a)
        for (var i = 0; i < l[a].count; ++i)
            if (l[a].get(i).tunnus == u.tunnus)
                for (var b = 0; b < k.length; ++b) l[a].setProperty(i, k[b], u[k[b]]);
}

function valmis(tunnus, http, vika, varmenneVirhe, runko) {
    var d = null;
    if (tunnus == "suojaus") {
        if (http > 0 || (!varmenneVirhe && !vika)) { uusi = null; virhe("Varmenteiden tarkistus ei toimi. Kirjautuminen estettiin."); return; }
        if (!varmenneVirhe) { virhe("Yhteys ei onnistunut: " + vika); return; }
        if (uusi.avain) { tallenna(); return; }
        ilmoitus = "Rekisteröidään sovellus...";
        uusi.tila = tls.satunnainen();
        paluuosoite = kuuntelija.aloita(uusi.tila);
        tls.laheta("sovellus", uusi.palvelin, "/api/v1/apps", lomake({ client_name: "E7don",
            redirect_uris: (paluuosoite ? paluuosoite + "\n" : "") + OSOITE, scopes: OIKEUDET, website: "https://github.com/ohmitek/e7don" }));
        return;
    }
    if (tunnus == "ulos") {
        if (http == 200) nollaa("Kirjauduit ulos.");
        else nollaa("Tunnus poistettiin puhelimesta, mutta palvelin ei vahvistanut uloskirjausta. Poista E7don myös palvelimen asetuksista.");
        return;
    }
    if (vika) { virhe(varmenneVirhe ? "Varmenne hylättiin: " + varmenneVirhe : vika); return; }
    if (http == 401 && sivu != "alku" && sivu != "koodi") { nollaa("Kirjautuminen on vanhentunut. Kirjaudu uudelleen."); return; }
    try { d = JSON.parse(runko); } catch (e) { }
    if (tunnus == "tili") {
        // Oman tilin nimi tarvitaan vain vastausten mainintoihin; virhe ei haittaa.
        if (http == 200 && d) apu.tallenna("tili", d.acct);
        haeKoti("");
        return;
    }
    if (http != 200 && !(tunnus == "media" && http == 202) || !d) {
        virhe("Palvelin vastasi " + http + (d && (d.error_description || d.error) ? ": " + (d.error_description || d.error) : ""));
        return;
    }
    if (tunnus == "sovellus") {
        uusi.id = d.client_id; uusi.salaisuus = d.client_secret;
        tyossa = false; ilmoitus = ""; sivu = "koodi";
    } else if (tunnus == "avain") {
        uusi.avain = d.access_token; uusi.oikeudet = d.scope || OIKEUDET;
        tallenna();
    } else if (tunnus == "julkaisu") {
        avattava = d;
        pyyda("ketju", "/context");
    } else if (tunnus == "ketju") {
        ketju.clear();
        var kaikki = d.ancestors.concat([avattava], d.descendants);
        for (var n = 0; n < kaikki.length && n < 100; ++n) ketju.append(rivi(kaikki[n]));
        keskustelu.avattu = avattava.id;
        tyossa = false; ilmoitus = ""; siirry("ketju", avattava.id);
        keskustelu.positionViewAtIndex(Math.min(d.ancestors.length, ketju.count - 1), ListView.Beginning);
    } else if (tunnus == "tilit") {
        for (var t = 0; t < d.length; ++t)
            tililuettelo.append({ tiliId: d[t].id, nimi: apu.siivoa(nimi(d[t])), tili: "@" + d[t].acct });
        tyossa = false; ilmoitus = d.length ? "" : "Luettelo on tyhjä."; siirry("tilit", haettava);
    } else if (tunnus == "ilmoitukset" || tunnus == "ilmoituksiaLisaa") {
        if (tunnus == "ilmoitukset") {
            ilmoitukset.clear(); ilmoituslista.positionViewAtIndex(0, ListView.Beginning);
            if (d.length) merkitseLuetuksi(d[0].id);
        }
        for (var q = 0; q < d.length; ++q) ilmoitukset.append(ilmoitusrivi(d[q]));
        ilmoituslista.loppu = d.length == 0;
        tyossa = false; ilmoitus = ilmoitukset.count ? "" : "Ei ilmoituksia."; siirry("ilmoitukset", "");
    } else if (tunnus == "teko") {
        paivita(d);
        tyossa = false; ilmoitus = "";
    } else if (tunnus == "julkaistu") {
        editori.alusta(""); liitteet.clear();
        tyossa = false;
        // Haetaan edellinen sivu uudelleen, jotta uusi julkaisu nakyy.
        if (vastattava) { nykyinen.ketju = ""; takaisin(); }
        else { takaisin(); haeKoti(""); }
    } else if (tunnus == "media") {
        liitteet.append({ tunnus: d.id, tiedosto: liitesivu.tiedosto });
        tyossa = false; ilmoitus = ""; sivu = "kirjoita";
    } else if (tunnus == "profiili") {
        avattava = d;
        if (d.acct == apu.lue("tili")) { suhde = null; haeProfiilijulkaisut(d.id, ""); return; }
        tls.hae("suhde", apu.lue("palvelin"), "/api/v1/accounts/relationships?id[]=" + encodeURIComponent(d.id), apu.lue("avain"));
    } else if (tunnus == "suhde") {
        suhde = d[0] || {};
        haeProfiilijulkaisut(avattava.id, "");
    } else if (tunnus == "seuraa") {
        asetaSuhde(d);
        tyossa = false; ilmoitus = "";
    } else if (tunnus == "profiilijulkaisut" || tunnus == "profiiliLisaa") {
        if (tunnus == "profiilijulkaisut") {
            var p = avattava, v = profiilinakyma;
            profiilijulkaisut.clear();
            v.tunnus = p.id; v.nimi = apu.siivoa(nimi(p)); v.tili = "@" + p.acct; v.naama = p.avatar_static || "";
            v.esittely = apu.teksti(p.note || ""); v.osoite = /^https:/.test(p.url || "") ? p.url : "";
            v.luvut = p.statuses_count + " julkaisua   " + p.following_count + " seurattua   " + p.followers_count + " seuraajaa";
            if (suhde) asetaSuhde(suhde); else { v.seuranta = ""; v.seuraaSinua = false; }
        }
        for (var c = 0; c < d.length; ++c) profiilijulkaisut.append(rivi(d[c]));
        profiilinakyma.loppu = d.length == 0;
        tyossa = false; ilmoitus = ""; siirry("profiili", profiilinakyma.tunnus);
        if (tunnus == "profiilijulkaisut") { profiilinakyma.alussa = true; ylosajastin.start(); }
    } else if (tunnus == "haku") {
        hakutulokset.clear();
        var x;
        for (x = 0; x < d.accounts.length; ++x)
            hakutulokset.append({ rivi: "", aihe: "", tiliId: d.accounts[x].id, julkaisu: "", osoite: "", aika: "",
                otsikko: apu.siivoa(nimi(d.accounts[x])), naama: d.accounts[x].avatar_static || "", ote: "@" + d.accounts[x].acct });
        for (x = 0; x < d.hashtags.length; ++x)
            hakutulokset.append({ rivi: "", aihe: "#" + d.hashtags[x].name, tiliId: "", julkaisu: "", osoite: "", aika: "",
                otsikko: "#" + d.hashtags[x].name, naama: "", ote: "" });
        for (x = 0; x < d.statuses.length; ++x) {
            var h = d.statuses[x];
            hakutulokset.append({ rivi: "", aihe: "", tiliId: h.account.id, julkaisu: h.id, osoite: "", aika: aika(h.created_at),
                otsikko: apu.siivoa(nimi(h.account)), naama: h.account.avatar_static || "",
                ote: apu.siivoa(h.spoiler_text) || apu.teksti(h.content).replace(/\s+/g, " ").substr(0, 200) });
        }
        tyossa = false; ilmoitus = hakutulokset.count ? "" : "Ei tuloksia.";
    } else {
        if (tunnus == "koti") { julkaisut.clear(); lista.positionViewAtBeginning(); aikajananLaji = haettava; siirry("koti", haettava); }
        for (var i = 0; i < d.length; ++i) julkaisut.append(rivi(d[i]));
        loppu = d.length == 0;
        tyossa = false; ilmoitus = julkaisut.count ? "" : "Aikajana on tyhjä.";
        if (tunnus == "koti") haeLuku();
    }
}
