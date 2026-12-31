import QtQuick 1.0
import "logiikka.js" as L

Rectangle {
    id: juuri
    width: 640; height: 360
    color: "#16161f"
    focus: true
    property string sivu: "alku"
    property string ilmoitus: ""
    property bool tyossa: false
    property bool loppu: false
    property int lukematta: 0
    property bool pysty: width < height
    property string paluuosoite: "" // selain palauttaa koodin tahan
    property alias lista: aikajana

    property bool voiPalata: false
    property string aikajananLaji: "home"
    onSivuChanged: {
        if (sivu == "kirjoita") syotto.forceActiveFocus();
        else if (sivu == "haku") hakukentta.kohdista();
        else if (sivu == "liite") kuvaus.kohdista();
        else juuri.forceActiveFocus();
    }
    Component.onCompleted: L.aloita()
    Connections { target: tls; onValmis: L.valmis(tunnus, http, virhe, varmenneVirhe, runko) }
    Connections { target: kuuntelija; onKoodi: if (sivu == "koodi" && !tyossa) L.annaKoodi(koodi) }
    Connections { target: tausta; onValmis: L.taustaValmis(tunnus, http, runko) }
    Timer { interval: 180000; repeat: true; running: sivu != "alku" && sivu != "koodi"; onTriggered: L.haeLuku() }
    ListModel { id: julkaisut }
    ListModel { id: ilmoitukset }
    ListModel { id: ketju }
    ListModel { id: tililuettelo }
    ListModel { id: profiilijulkaisut }
    ListModel { id: hakutulokset }
    ListModel { id: liitteet }
    // Viive, jotta ilmoitus ehtii nakya ennen kuvan pienentamista.
    Timer { id: ylosajastin; interval: 20; onTriggered: if (profiilinakyma.alussa) profiilinakyma.positionViewAtBeginning() }
    Timer { id: kuvaviive; interval: 80; onTriggered: L.lahetaKuva() }

    function avaa(tunnus) { L.avaa(tunnus); }
    function tilit(tunnus, luettelo) { L.tilit(tunnus, luettelo); }
    function toimi(tunnus, teko) { L.toimi(tunnus, teko); }
    function naytaKuva(osoite, teksti, iso) {
        if (tyossa) return;
        kuvasivu.paluu = sivu; kuvasivu.iso = iso; ilmoitus = ""; isokuva.osoite = osoite; kuvateksti.raaka = teksti; sivu = "kuva";
    }
    function avaaProfiili(tunnus) { L.avaaProfiili(tunnus); }
    function avaaAihe(aihe) { L.haeAikajana(aihe, ""); }
    function aanesta(tunnus, valitut) { L.aanesta(tunnus, valitut); }
    function kirjanmerkki(tunnus, lisaa) { L.kirjanmerkki(tunnus, lisaa); }
    function kysyPoisto(tunnus) { vahvistus.poistettava = tunnus; vahvistus.visible = true; }
    function vastaa(i) { L.kirjoita(ketju.get(i)); }

    Keys.onPressed: {
        var l = sivu == "koti" ? aikajana : sivu == "ketju" ? keskustelu : sivu == "tilit" ? tilinakyma : sivu == "ilmoitukset" ? ilmoituslista : sivu == "profiili" ? profiilinakyma : sivu == "haku" ? hakulista : null;
        if ((sivu == "kuva" || sivu == "valitse") && event.key == Qt.Key_Backspace) { L.takaisin(); event.accepted = true; }
        if (sivu == "kuva" && event.key == Qt.Key_S) { kuvasivu.tallenna(); event.accepted = true; }
        if (!l) return;
        if (event.key == Qt.Key_Down || event.key == Qt.Key_Space) vierita(l, 200);
        else if (event.key == Qt.Key_Up) vierita(l, -200);
        else if (event.key == Qt.Key_Backspace && voiPalata) L.takaisin();
        else if (event.key == Qt.Key_R && sivu == "koti" && !tyossa) L.haeKoti("");
        else if (event.key == Qt.Key_R && sivu == "ilmoitukset" && !tyossa) L.haeIlmoitukset("");
        else if (event.key == Qt.Key_I && sivu == "koti" && !tyossa) L.haeIlmoitukset("");
        else if (event.key == Qt.Key_H && sivu == "koti" && !tyossa) L.siirry("haku", "");
        else if (event.key == Qt.Key_N && sivu == "koti" && !tyossa) L.kirjoita(null);
        else return;
        event.accepted = true;
    }
    // Listan ylatunniste on nollakohdan ylapuolella, siksi ylaosa.
    function vierita(l, d) {
        profiilinakyma.alussa = false;
        var y = l.contentY + d, yla = -(l.ylaosa || 0);
        l.contentY = Math.max(yla, Math.min(y, Math.max(yla, l.contentHeight + yla - l.height)));
    }

    Rectangle {
        id: palkki
        width: parent.width; height: Math.max(56, napit.height + 8); color: "#23232f"; z: 2
        Text { visible: !napit.koko; anchors { left: parent.left; leftMargin: 14; verticalCenter: parent.verticalCenter } width: parent.width - napit.width - 24; elide: Text.ElideRight; textFormat: Text.PlainText; text: sivu == "ilmoitukset" ? "Ilmoitukset" : sivu == "profiili" ? "Profiili" : sivu == "haku" ? "Haku" : sivu == "koti" && aikajananLaji != "home" ? (aikajananLaji == "local" ? "Paikallinen" : aikajananLaji == "kirjanmerkit" ? "Kirjanmerkit" : aikajananLaji) : "E7don"; color: "white"; font.pixelSize: 24 }
        // Pystyasennossa napit vievat koko leveyden ja rivittyvat tarvittaessa.
        Flow {
            id: napit
            property bool koko: pysty && sivu == "koti" && !voiPalata
            anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
            width: koko ? parent.width - 8 : Math.min(parent.width - 8, rivinLeveys())
            spacing: koko ? 4 : 6
            function rivinLeveys() {
                var l = 0;
                for (var i = 0; i < children.length; ++i) if (children[i].visible) l += children[i].width + 6;
                return Math.max(0, l - 6);
            }
            Nappi { tiivis: pysty; teksti: "Tallenna"; korostettu: true; visible: sivu == "kuva" && kuvasivu.iso != ""; kaytossa: !kuvasivu.tallentaa; onPainettu: kuvasivu.tallenna() }
            Nappi { tiivis: pysty; teksti: "Takaisin"; visible: voiPalata || sivu == "kuva"; kaytossa: !(tyossa && (sivu == "kirjoita" || sivu == "liite")); onPainettu: L.takaisin() }
            Nappi { tiivis: pysty; teksti: lukematta ? "Ilmoitukset " + (lukematta > 99 ? "99+" : lukematta) : "Ilmoitukset"; korostettu: lukematta > 0; visible: sivu == "koti" && !voiPalata; kaytossa: !tyossa; onPainettu: L.haeIlmoitukset("") }
            Nappi { tiivis: pysty; teksti: "Kirjoita"; visible: sivu == "koti" && !voiPalata; kaytossa: !tyossa; onPainettu: L.kirjoita(null) }
            Nappi { tiivis: pysty; teksti: "Päivitä"; korostettu: true; visible: sivu == "koti"; kaytossa: !tyossa; onPainettu: L.haeKoti("") }
            Nappi { tiivis: pysty; teksti: "Valikko"; visible: sivu == "koti" && !voiPalata; onPainettu: valikko.visible = true }
            Nappi { tiivis: pysty; teksti: "Sulje"; visible: sivu == "alku" || sivu == "koodi"; onPainettu: Qt.quit() }
        }
    }

    Rectangle {
        id: tila
        anchors.top: palkki.bottom
        width: parent.width; height: ilmoitus ? tilateksti.height + 12 : 0
        color: "#33334a"; clip: true; z: 1
        Text { id: tilateksti; x: 14; y: 6; width: parent.width - 28; wrapMode: Text.Wrap; textFormat: Text.PlainText; text: ilmoitus; color: "white"; font.pixelSize: 17 }
    }

    Column {
        visible: sivu == "alku"
        anchors { top: tila.bottom; left: parent.left; right: parent.right; margins: 14 }
        spacing: 12
        Text { text: "Mastodon-palvelin"; color: "white"; font.pixelSize: 20 }
        Kentta { id: palvelin; width: parent.width; teksti: "mementomori.social"; onHyvaksytty: if (!tyossa) L.kirjaudu(teksti) }
        Flow {
            width: parent.width; spacing: 10
            Nappi { teksti: "Kirjaudu"; korostettu: true; kaytossa: !tyossa; onPainettu: L.kirjaudu(palvelin.teksti) }
            Nappi { teksti: "Tuo tiedostosta"; kaytossa: !tyossa; onPainettu: L.tuo() }
        }
    }

    Column {
        visible: sivu == "koodi"
        anchors { top: tila.bottom; left: parent.left; right: parent.right; margins: 14 }
        spacing: 12
        Text { width: parent.width; wrapMode: Text.Wrap; color: "white"; font.pixelSize: 18; text: "Avaa selain ja hyväksy E7don. Kirjautuminen jatkuu itsestään. Jos se ei onnistu, valitse Näytä koodi ja kirjoita koodi tähän." }
        Kentta { id: koodi; width: parent.width; onHyvaksytty: if (!tyossa) L.annaKoodi(teksti) }
        Flow {
            width: parent.width; spacing: 10
            Nappi { id: selainnappi; teksti: "Avaa selain"; kaytossa: !tyossa; korostettu: true; visible: paluuosoite != ""; onPainettu: apu.avaaSelain(L.valtuutus(paluuosoite)) }
            Nappi { teksti: "Näytä koodi"; kaytossa: !tyossa; onPainettu: apu.avaaSelain(L.valtuutus(L.OSOITE)) }
            Nappi { teksti: "Valmis"; kaytossa: !tyossa; onPainettu: L.annaKoodi(koodi.teksti) }
            Nappi { teksti: "Takaisin"; kaytossa: !tyossa; onPainettu: { ilmoitus = ""; sivu = "alku"; } }
        }
    }

    ListView {
        id: aikajana
        visible: sivu == "koti"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        clip: true; model: julkaisut; cacheBuffer: 400
        property string avattu: ""
        delegate: Julkaisu { }
        footer: Item {
            width: aikajana.width; height: julkaisut.count && !loppu ? 70 : 0
            Nappi { anchors.centerIn: parent; visible: julkaisut.count > 0 && !loppu; teksti: "Näytä vanhempia"; kaytossa: !tyossa; onPainettu: L.haeKoti(julkaisut.get(julkaisut.count - 1).rivi) }
        }
    }

    ListView {
        id: keskustelu
        property string avattu: ""
        visible: sivu == "ketju"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        clip: true; model: ketju; cacheBuffer: 400
        delegate: Julkaisu { }
    }

    ListView {
        id: tilinakyma
        property string otsikko: ""
        property int ylaosa: 40
        visible: sivu == "tilit"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        clip: true; model: tililuettelo
        header: Text { x: 14; height: 40; verticalAlignment: Text.AlignVCenter; text: tilinakyma.otsikko; color: "white"; font.pixelSize: 20 }
        delegate: Item {
            width: tilinakyma.width; height: 40
            MouseArea { anchors.fill: parent; enabled: !tyossa; onClicked: L.avaaProfiili(tiliId) }
            Teksti { x: 14; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 28; clip: true; hymiot: hymiolista; raaka: nimi + "  " + tili; color: "#a9aaff"; font.pixelSize: 18 }
        }
    }

    ListView {
        id: ilmoituslista
        property bool loppu: false
        visible: sivu == "ilmoitukset"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        clip: true; model: ilmoitukset; cacheBuffer: 400
        delegate: Ilmoitus { }
        footer: Item {
            width: ilmoituslista.width; height: ilmoitukset.count && !ilmoituslista.loppu ? 70 : 0
            Nappi { anchors.centerIn: parent; visible: parent.height > 0; teksti: "Näytä vanhempia"; kaytossa: !tyossa; onPainettu: L.haeIlmoitukset(ilmoitukset.get(ilmoitukset.count - 1).rivi) }
        }
    }

    ListView {
        id: profiilinakyma
        property string avattu: ""
        property string tunnus: ""
        property string nimi: ""
        property string tili: ""
        property string naama: ""
        property string esittely: ""
        property string osoite: ""
        property string luvut: ""
        property string hymiolista: ""
        property string seuranta: "" // tyhja = oma profiili
        property bool seuraaSinua: false
        property int ylaosa: 0
        property bool alussa: true // pysytaan ylhaalla, kunnes kayttaja vierittaa
        onMovementStarted: alussa = false
        property bool loppu: false
        visible: sivu == "profiili"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        clip: true; model: profiilijulkaisut; cacheBuffer: 400
        delegate: Julkaisu { }
        header: Rectangle {
            width: profiilinakyma.width; height: profiilisarake.height + 24; color: "#1d1d2a"
            onHeightChanged: { profiilinakyma.ylaosa = height; if (profiilinakyma.alussa) ylosajastin.start(); }
            Column {
                id: profiilisarake
                x: 14; y: 12; width: parent.width - 28; spacing: 8
                Item {
                    width: parent.width; height: 64
                    Kuva { id: isonaama; width: 64; height: 64; osoite: profiilinakyma.naama }
                    Column {
                        anchors { left: isonaama.right; leftMargin: 12; right: parent.right; verticalCenter: parent.verticalCenter }
                        spacing: 3
                        Teksti { hymiot: profiilinakyma.hymiolista; raaka: profiilinakyma.nimi; font.pixelSize: 21; font.bold: true; width: parent.width; clip: true }
                        Text { text: profiilinakyma.tili + (profiilinakyma.seuraaSinua ? "  (seuraa sinua)" : ""); textFormat: Text.PlainText; color: "#a9aaff"; font.pixelSize: 16; width: parent.width; elide: Text.ElideRight }
                    }
                }
                Teksti { visible: raaka != ""; raaka: profiilinakyma.esittely; hymiot: profiilinakyma.hymiolista; font.pixelSize: 17; width: parent.width; wrapMode: Text.Wrap }
                Text { text: profiilinakyma.luvut; color: "#9a9ab8"; font.pixelSize: 15; width: parent.width; wrapMode: Text.Wrap }
                Flow {
                    width: parent.width; spacing: 6
                    Nappi { tiivis: pysty; visible: profiilinakyma.seuranta != ""; korostettu: profiilinakyma.seuranta == "ei"; teksti: profiilinakyma.seuranta == "ei" ? "Seuraa" : profiilinakyma.seuranta == "pyydetty" ? "Peru seurantapyyntö" : "Lopeta seuraaminen"; kaytossa: !tyossa; onPainettu: L.seuraa() }
                    Nappi { tiivis: pysty; visible: profiilinakyma.osoite != ""; teksti: "Avaa selaimessa"; onPainettu: apu.avaaSelain(profiilinakyma.osoite) }
                }
            }
        }
        footer: Item {
            width: profiilinakyma.width; height: profiilijulkaisut.count && !profiilinakyma.loppu ? 70 : 0
            Nappi { anchors.centerIn: parent; visible: parent.height > 0; teksti: "Näytä vanhempia"; kaytossa: !tyossa; onPainettu: L.haeProfiilijulkaisut(profiilinakyma.tunnus, profiilijulkaisut.get(profiilijulkaisut.count - 1).rivi) }
        }
    }

    Item {
        visible: sivu == "haku"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        Kentta { id: hakukentta; anchors { left: parent.left; right: hakunappi.left; top: parent.top; margins: 8 } onHyvaksytty: if (!tyossa) L.haku(teksti) }
        Nappi { id: hakunappi; anchors { right: parent.right; top: parent.top; margins: 8 } teksti: "Hae"; korostettu: true; kaytossa: !tyossa; onPainettu: L.haku(hakukentta.teksti) }
        ListView {
            id: hakulista
            anchors { top: hakukentta.bottom; topMargin: 8; bottom: parent.bottom; left: parent.left; right: parent.right }
            clip: true; model: hakutulokset; cacheBuffer: 400
            delegate: Ilmoitus { }
        }
    }

    GridView {
        id: kuvaruudukko
        visible: sivu == "valitse"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        clip: true; cellWidth: Math.floor(width / (pysty ? 3 : 5)); cellHeight: cellWidth
        delegate: Rectangle {
            width: kuvaruudukko.cellWidth - 4; height: kuvaruudukko.cellHeight - 4; color: "#2b2b38"; clip: true
            Image { anchors.fill: parent; source: visible ? modelData : ""; sourceSize.width: 160; asynchronous: true; fillMode: Image.PreserveAspectCrop }
            MouseArea { anchors.fill: parent; onClicked: { liitesivu.tiedosto = modelData; kuvaus.teksti = ""; ilmoitus = ""; sivu = "liite"; } }
        }
    }

    Item {
        id: liitesivu
        property string tiedosto: ""
        visible: sivu == "liite"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right; margins: 10 }
        Image { anchors { top: parent.top; bottom: kuvausohje.top; bottomMargin: 6; left: parent.left; right: parent.right } source: liitesivu.tiedosto; sourceSize.width: 480; asynchronous: true; fillMode: Image.PreserveAspectFit }
        Text { id: kuvausohje; anchors { bottom: kuvaus.top; bottomMargin: 4 } text: "Kuvaus näkövammaisille (vapaaehtoinen)"; color: "#d0d0dc"; font.pixelSize: 15 }
        Kentta { id: kuvaus; anchors { bottom: parent.bottom; left: parent.left; right: liitenappi.left; rightMargin: 8 } onHyvaksytty: liitenappi.painettu() }
        Nappi { id: liitenappi; anchors { bottom: parent.bottom; right: parent.right } tiivis: pysty; teksti: "Lisää"; korostettu: true; kaytossa: !tyossa; onPainettu: { if (tyossa) return; tyossa = true; ilmoitus = "Pienennetään kuvaa..."; kuvaviive.start(); } }
    }

    Item {
        id: kuvasivu
        property string paluu: "koti"
        property string iso: "" // tyhja = video, jota ei voi tallentaa
        property bool tallentaa: false
        function tallenna() { if (iso == "" || tallentaa) return; tallentaa = true; ilmoitus = "Tallennetaan kuvaa..."; kuvahaku.tallenna(iso, isokuva.osoite); }
        Connections { target: kuvahaku; onTallennettu: { kuvasivu.tallentaa = false; if (sivu == "kuva") ilmoitus = viesti; } }
        visible: sivu == "kuva"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        Kuva { id: isokuva; tayta: false; color: "black"; nayta: kuvasivu.visible; anchors { top: parent.top; left: parent.left; right: parent.right; bottom: kuvatekstitausta.top } }
        Rectangle {
            id: kuvatekstitausta
            anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
            height: kuvateksti.raaka ? Math.min(90, kuvateksti.height + 12) : 0
            color: "#23232f"; clip: true
            Flickable {
                anchors { fill: parent; margins: 6 }
                contentHeight: kuvateksti.height
                Teksti { id: kuvateksti; width: parent.width; wrapMode: Text.Wrap; font.pixelSize: 16 }
            }
        }
    }

    Item {
        id: editori
        property bool varoitetaan: false
        property string vastausTeksti: ""
        property string nakyvyys: "public"
        function alusta(t) { syotto.text = t; syotto.cursorPosition = t.length; }
        function vaihda() {
            var n = ["public", "unlisted", "private", "direct"];
            nakyvyys = n[(n.indexOf(nakyvyys) + 1) % n.length];
        }
        visible: sivu == "kirjoita"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right; margins: 10 }
        Teksti { id: vastausOtsikko; raaka: editori.vastausTeksti; font.pixelSize: 17; width: parent.width - laskuri.width - 10; clip: true }
        Text { id: laskuri; anchors { right: parent.right; verticalCenter: vastausOtsikko.verticalCenter } text: syotto.text.length; color: "#9a9ab8"; font.pixelSize: 16 }
        Kentta {
            id: varoituskentta
            visible: editori.varoitetaan
            vihje: "Sisältövaroitus"
            anchors { top: vastausOtsikko.bottom; topMargin: 6; left: parent.left; right: parent.right }
            onHyvaksytty: syotto.forceActiveFocus()
        }
        Rectangle {
            anchors { top: editori.varoitetaan ? varoituskentta.bottom : vastausOtsikko.bottom; topMargin: 6; bottom: liiterivi.top; bottomMargin: 8; left: parent.left; right: parent.right }
            color: "white"; radius: 6
            Flickable {
                id: rulla
                anchors { fill: parent; margins: 8 }
                clip: true; contentWidth: width; contentHeight: syotto.height
                function seuraa(r) {
                    if (contentY > r.y) contentY = r.y;
                    else if (contentY + height < r.y + r.height) contentY = r.y + r.height - height;
                }
                TextEdit {
                    id: syotto
                    width: rulla.width; height: Math.max(rulla.height, paintedHeight)
                    wrapMode: TextEdit.Wrap; textFormat: TextEdit.PlainText; font.pixelSize: 20; color: "black"
                    readOnly: tyossa
                    onCursorRectangleChanged: rulla.seuraa(cursorRectangle)
                }
            }
        }
        Row {
            id: liiterivi
            anchors { bottom: alarivi.top; bottomMargin: liitteet.count ? 8 : 0; left: parent.left }
            height: liitteet.count ? 60 : 0; spacing: 8
            Repeater {
                model: liitteet
                Item {
                    width: 72; height: 60
                    Image { anchors.fill: parent; source: tiedosto; sourceSize.width: 160; asynchronous: true; fillMode: Image.PreserveAspectCrop; clip: true }
                    Rectangle {
                        anchors { right: parent.right; top: parent.top }
                        width: 24; height: 24; radius: 4; color: "#cc000000"
                        Text { anchors.centerIn: parent; text: "x"; color: "white"; font.pixelSize: 17 }
                    }
                    MouseArea { anchors.fill: parent; enabled: !tyossa; onClicked: liitteet.remove(index) }
                }
            }
        }
        Flow {
            id: alarivi
            anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
            spacing: 10
            Nappi { tiivis: true; teksti: "Julkaise"; korostettu: true; kaytossa: !tyossa; onPainettu: L.julkaise(syotto.text) }
            Nappi { tiivis: true; teksti: "Näkyy: " + (editori.nakyvyys == "public" ? "kaikille" : editori.nakyvyys == "unlisted" ? "kaikille, ei listoilla" : editori.nakyvyys == "private" ? "seuraajille" : "vain mainituille"); kaytossa: !tyossa; onPainettu: editori.vaihda() }
            Nappi { tiivis: true; teksti: "Lisää kuva"; kaytossa: !tyossa; onPainettu: L.valitseKuva() }
            Nappi {
                tiivis: true; teksti: editori.varoitetaan ? "Poista varoitus" : "Varoitus"; kaytossa: !tyossa
                onPainettu: {
                    editori.varoitetaan = !editori.varoitetaan;
                    if (editori.varoitetaan) varoituskentta.kohdista(); else { varoituskentta.teksti = ""; syotto.forceActiveFocus(); }
                }
            }
        }
    }

    Rectangle {
        id: valikko
        visible: false; anchors.fill: parent; color: "#dd000000"; z: 3
        MouseArea { anchors.fill: parent; onClicked: valikko.visible = false }
        Flow {
            id: valikkonapit
            property int leveys: pysty ? 160 : 210
            anchors.centerIn: parent; width: 2 * leveys + 12; spacing: 12
            Nappi { width: valikkonapit.leveys; teksti: "Kotiaikajana"; kaytossa: !tyossa; onPainettu: { valikko.visible = false; L.haeAikajana("home", "", true); } }
            Nappi { width: valikkonapit.leveys; teksti: "Paikallinen"; kaytossa: !tyossa; onPainettu: { valikko.visible = false; L.haeAikajana("local", "", true); } }
            Nappi { width: valikkonapit.leveys; teksti: "Kirjanmerkit"; kaytossa: !tyossa; onPainettu: { valikko.visible = false; L.haeAikajana("kirjanmerkit", "", true); } }
            Nappi { width: valikkonapit.leveys; teksti: "Haku"; kaytossa: !tyossa; onPainettu: { valikko.visible = false; L.siirry("haku", ""); } }
            Nappi { width: valikkonapit.leveys; teksti: "Oma profiili"; kaytossa: !tyossa; onPainettu: { valikko.visible = false; L.avaaProfiili("oma"); } }
            Nappi { width: valikkonapit.leveys; teksti: "Kirjaudu ulos"; kaytossa: !tyossa; onPainettu: { valikko.visible = false; vahvistus.poistettava = ""; vahvistus.visible = true; } }
            Nappi { width: valikkonapit.leveys; teksti: "Sulje sovellus"; onPainettu: Qt.quit() }
            Nappi { width: valikkonapit.leveys; teksti: "Peruuta"; onPainettu: valikko.visible = false }
        }
    }

    Rectangle {
        id: vahvistus
        property string poistettava: "" // tyhja = uloskirjautuminen
        visible: false; anchors.fill: parent; color: "#dd000000"; z: 3
        MouseArea { anchors.fill: parent }
        Column {
            anchors.centerIn: parent; spacing: 16
            Text { text: vahvistus.poistettava ? "Poistetaanko julkaisu pysyvästi?" : "Kirjaudutaanko ulos?"; color: "white"; font.pixelSize: 22; width: Math.min(400, vahvistus.width - 40); wrapMode: Text.Wrap }
            Row {
                spacing: 10
                Nappi { teksti: vahvistus.poistettava ? "Poista" : "Kirjaudu ulos"; korostettu: true; onPainettu: { vahvistus.visible = false; if (vahvistus.poistettava) L.poistaJulkaisu(vahvistus.poistettava); else L.kirjauduUlos(); } }
                Nappi { teksti: "Peruuta"; onPainettu: vahvistus.visible = false }
            }
        }
    }
}
