// Mastodon-rajapinnan kutsut. Yksi pyynto kerrallaan.
var OIKEUDET = "read write:statuses write:favourites";
var OSOITE = "urn:ietf:wg:oauth:2.0:oob";
var uusi = null; // kesken oleva kirjautuminen
var juurisivu = "koti"; // sivu, jolle keskustelusta palataan
var polku = [];  // avattujen keskustelujen tunnukset
var vastattava = "", kertatunnus = "", kohde = "", avattava = null;

function lomake(o) {
    var r = [];
    for (var k in o) r.push(encodeURIComponent(k) + "=" + encodeURIComponent(o[k]));
    return r.join("&");
}

function aloita() {
    if (!apu.lue("avain")) return;
    sivu = "koti";
    if (apu.lue("tili")) { haeKoti(""); return; }
    tyossa = true; ilmoitus = "Haetaan...";
    tls.hae("tili", apu.lue("palvelin"), "/api/v1/accounts/verify_credentials", apu.lue("avain"));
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
    var ok = true, k = ["palvelin", "id", "salaisuus", "avain"];
    for (var i = 0; i < k.length; ++i) ok = apu.tallenna(k[i], uusi[k[i]] || "") && ok;
    uusi = null;
    kuuntelija.lopeta();
    if (!ok) { apu.unohdaKaikki(); virhe("Kirjautumista ei voitu tallentaa."); return; }
    aloita();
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
    tausta.peru(); lukematta = 0; ilmoitukset.clear();
    apu.unohdaKaikki(); kuvahaku.tyhjenna(); julkaisut.clear(); ketju.clear(); tililuettelo.clear(); polku = []; tyossa = false; sivu = "alku"; ilmoitus = t;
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
             nimi: apu.siivoa(nimi(j.account)), tili: "@" + j.account.acct, aika: aika(j.created_at),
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
    if (sivu == "koti" || sivu == "ilmoitukset") { polku = []; juurisivu = sivu; }
    if (polku[polku.length - 1] != tunnus) polku.push(tunnus);
    kohde = tunnus;
    pyyda("julkaisu", "");
}

function tilit(tunnus, luettelo) {
    tililuettelo.clear();
    kohde = tunnus;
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
    return { rivi: n.id, julkaisu: s ? s.id : "", osoite: t && /^https:/.test(t.url || "") ? t.url : "",
             otsikko: laji == "poll" || !t ? teko : apu.siivoa(nimi(t)) + " " + teko,
             naama: t ? t.avatar_static || "" : "", aika: aika(n.created_at),
             ote: s ? apu.siivoa(s.spoiler_text) || apu.teksti(s.content).replace(/\s+/g, " ").substr(0, 200) : t ? "@" + t.acct : "" };
}

function toimi(tunnus, teko) {
    tyossa = true; ilmoitus = "Lähetetään...";
    tls.laheta("teko", apu.lue("palvelin"), "/api/v1/statuses/" + encodeURIComponent(tunnus) + "/" + teko, "", apu.lue("avain"));
}

function takaisin() {
    if (tyossa) { if (sivu == "kirjoita") return; tls.peru(); tyossa = false; }
    ilmoitus = "";
    if (sivu == "ilmoitukset") sivu = "koti";
    else if (sivu == "kuva") sivu = kuvasivu.paluu;
    else if (sivu == "tilit") sivu = "ketju";
    else if (sivu == "kirjoita") sivu = vastattava ? "ketju" : "koti";
    else {
        polku.pop();
        if (polku.length) avaa(polku[polku.length - 1]);
        else { ketju.clear(); sivu = juurisivu; }
    }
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
    ilmoitus = ""; sivu = "kirjoita";
}

function julkaise(t) {
    if (!t.replace(/\s/g, "")) { ilmoitus = "Kirjoita ensin jotain."; return; }
    var o = { status: t, visibility: editori.nakyvyys };
    if (vastattava) o.in_reply_to_id = vastattava;
    if (editori.varoitus) o.spoiler_text = editori.varoitus;
    tyossa = true; ilmoitus = "Julkaistaan...";
    tls.laheta("julkaistu", apu.lue("palvelin"), "/api/v1/statuses", lomake(o), apu.lue("avain"), kertatunnus);
}

// Paivittaa saman julkaisun kaikissa luetteloissa.
function paivita(s) {
    var u = rivi(s), l = [julkaisut, ketju], k = ["tykatty", "tehostettu", "vastauksia", "tehostuksia", "tykkayksia"];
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
    if (http != 200 || !d) {
        virhe("Palvelin vastasi " + http + (d && (d.error_description || d.error) ? ": " + (d.error_description || d.error) : ""));
        return;
    }
    if (tunnus == "sovellus") {
        uusi.id = d.client_id; uusi.salaisuus = d.client_secret;
        tyossa = false; ilmoitus = ""; sivu = "koodi";
    } else if (tunnus == "avain") {
        uusi.avain = d.access_token;
        tallenna();
    } else if (tunnus == "julkaisu") {
        avattava = d;
        pyyda("ketju", "/context");
    } else if (tunnus == "ketju") {
        ketju.clear();
        var kaikki = d.ancestors.concat([avattava], d.descendants);
        for (var n = 0; n < kaikki.length && n < 100; ++n) ketju.append(rivi(kaikki[n]));
        keskustelu.avattu = avattava.id;
        tyossa = false; ilmoitus = ""; sivu = "ketju";
        keskustelu.positionViewAtIndex(Math.min(d.ancestors.length, ketju.count - 1), ListView.Beginning);
    } else if (tunnus == "tilit") {
        for (var t = 0; t < d.length; ++t)
            tililuettelo.append({ nimi: apu.siivoa(nimi(d[t])), tili: "@" + d[t].acct });
        tyossa = false; ilmoitus = d.length ? "" : "Luettelo on tyhjä."; sivu = "tilit";
    } else if (tunnus == "ilmoitukset" || tunnus == "ilmoituksiaLisaa") {
        if (tunnus == "ilmoitukset") {
            ilmoitukset.clear(); ilmoituslista.positionViewAtIndex(0, ListView.Beginning);
            if (d.length) merkitseLuetuksi(d[0].id);
        }
        for (var q = 0; q < d.length; ++q) ilmoitukset.append(ilmoitusrivi(d[q]));
        ilmoituslista.loppu = d.length == 0;
        tyossa = false; ilmoitus = ilmoitukset.count ? "" : "Ei ilmoituksia."; sivu = "ilmoitukset";
    } else if (tunnus == "teko") {
        paivita(d);
        tyossa = false; ilmoitus = "";
    } else if (tunnus == "julkaistu") {
        editori.alusta("");
        if (vastattava) avaa(vastattava);
        else { sivu = "koti"; haeKoti(""); }
    } else {
        if (tunnus == "koti") { julkaisut.clear(); lista.positionViewAtBeginning(); }
        for (var i = 0; i < d.length; ++i) julkaisut.append(rivi(d[i]));
        loppu = d.length == 0;
        tyossa = false; ilmoitus = julkaisut.count ? "" : "Aikajana on tyhjä.";
        if (tunnus == "koti") haeLuku();
    }
}
