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

    onSivuChanged: if (sivu == "kirjoita") syotto.forceActiveFocus(); else juuri.forceActiveFocus()
    Component.onCompleted: L.aloita()
    Connections { target: tls; onValmis: L.valmis(tunnus, http, virhe, varmenneVirhe, runko) }
    Connections { target: kuuntelija; onKoodi: if (sivu == "koodi" && !tyossa) L.annaKoodi(koodi) }
    Connections { target: tausta; onValmis: L.taustaValmis(tunnus, http, runko) }
    Timer { interval: 180000; repeat: true; running: sivu != "alku" && sivu != "koodi"; onTriggered: L.haeLuku() }
    ListModel { id: julkaisut }
    ListModel { id: ilmoitukset }
    ListModel { id: ketju }
    ListModel { id: tililuettelo }

    function avaa(tunnus) { L.avaa(tunnus); }
    function tilit(tunnus, luettelo) { L.tilit(tunnus, luettelo); }
    function toimi(tunnus, teko) { L.toimi(tunnus, teko); }
    function naytaKuva(osoite, teksti) {
        if (tyossa) return;
        kuvasivu.paluu = sivu; isokuva.osoite = osoite; kuvateksti.raaka = teksti; sivu = "kuva";
    }
    function vastaa(i) { L.kirjoita(ketju.get(i)); }

    Keys.onPressed: {
        var l = sivu == "koti" ? aikajana : sivu == "ketju" ? keskustelu : sivu == "tilit" ? tilinakyma : sivu == "ilmoitukset" ? ilmoituslista : null;
        if (sivu == "kuva" && event.key == Qt.Key_Backspace) { L.takaisin(); event.accepted = true; }
        if (!l) return;
        if (event.key == Qt.Key_Down || event.key == Qt.Key_Space) vierita(l, 200);
        else if (event.key == Qt.Key_Up) vierita(l, -200);
        else if (event.key == Qt.Key_Backspace && sivu != "koti") L.takaisin();
        else if (event.key == Qt.Key_R && sivu == "koti" && !tyossa) L.haeKoti("");
        else if (event.key == Qt.Key_R && sivu == "ilmoitukset" && !tyossa) L.haeIlmoitukset("");
        else if (event.key == Qt.Key_I && sivu == "koti" && !tyossa) L.haeIlmoitukset("");
        else if (event.key == Qt.Key_N && sivu == "koti" && !tyossa) L.kirjoita(null);
        else return;
        event.accepted = true;
    }
    function vierita(l, d) { l.contentY = Math.max(0, Math.min(l.contentY + d, Math.max(0, l.contentHeight - l.height))); }

    Rectangle {
        id: palkki
        width: parent.width; height: Math.max(56, napit.height + 8); color: "#23232f"; z: 2
        Text { visible: !napit.koko; anchors { left: parent.left; leftMargin: 14; verticalCenter: parent.verticalCenter } text: sivu == "ilmoitukset" ? "Ilmoitukset" : "E7don"; color: "white"; font.pixelSize: 24 }
        // Pystyasennossa napit vievat koko leveyden ja rivittyvat tarvittaessa.
        Flow {
            id: napit
            property bool koko: pysty && sivu == "koti"
            anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
            width: koko ? parent.width - 8 : Math.min(parent.width - 8, rivinLeveys())
            spacing: koko ? 4 : 6
            function rivinLeveys() {
                var l = 0;
                for (var i = 0; i < children.length; ++i) if (children[i].visible) l += children[i].width + 6;
                return Math.max(0, l - 6);
            }
            Nappi { tiivis: pysty; teksti: "Takaisin"; visible: sivu == "ketju" || sivu == "tilit" || sivu == "kirjoita" || sivu == "kuva" || sivu == "ilmoitukset"; kaytossa: !(tyossa && sivu == "kirjoita"); onPainettu: L.takaisin() }
            Nappi { tiivis: pysty; teksti: lukematta ? "Ilmoitukset " + (lukematta > 99 ? "99+" : lukematta) : "Ilmoitukset"; korostettu: lukematta > 0; visible: sivu == "koti"; kaytossa: !tyossa; onPainettu: L.haeIlmoitukset("") }
            Nappi { tiivis: pysty; teksti: "Kirjoita"; visible: sivu == "koti"; kaytossa: !tyossa; onPainettu: L.kirjoita(null) }
            Nappi { tiivis: pysty; teksti: "Päivitä"; korostettu: true; visible: sivu == "koti"; kaytossa: !tyossa; onPainettu: L.haeKoti("") }
            Nappi { tiivis: pysty; teksti: "Valikko"; visible: sivu == "koti"; onPainettu: valikko.visible = true }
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
        visible: sivu == "tilit"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        clip: true; model: tililuettelo
        header: Text { x: 14; height: 40; verticalAlignment: Text.AlignVCenter; text: tilinakyma.otsikko; color: "white"; font.pixelSize: 20 }
        delegate: Item {
            width: tilinakyma.width; height: 40
            Teksti { x: 14; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 28; clip: true; raaka: nimi + "  " + tili; color: "#a9aaff"; font.pixelSize: 18 }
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

    Item {
        id: kuvasivu
        property string paluu: "koti"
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
        property string varoitus: ""
        property string vastausTeksti: ""
        property string nakyvyys: "public"
        function alusta(t) { syotto.text = t; syotto.cursorPosition = t.length; }
        function vaihda() {
            var n = ["public", "unlisted", "private", "direct"];
            nakyvyys = n[(n.indexOf(nakyvyys) + 1) % n.length];
        }
        visible: sivu == "kirjoita"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right; margins: 10 }
        Teksti { id: vastausOtsikko; raaka: editori.vastausTeksti + (editori.varoitus ? "  [" + editori.varoitus + "]" : ""); font.pixelSize: 17; width: parent.width; clip: true }
        Rectangle {
            anchors { top: vastausOtsikko.bottom; topMargin: 6; bottom: alarivi.top; bottomMargin: 8; left: parent.left; right: parent.right }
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
        Flow {
            id: alarivi
            anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
            spacing: 10
            Nappi { tiivis: pysty; teksti: "Julkaise"; korostettu: true; kaytossa: !tyossa; onPainettu: L.julkaise(syotto.text) }
            Nappi { tiivis: pysty; teksti: "Näkyy: " + (editori.nakyvyys == "public" ? "kaikille" : editori.nakyvyys == "unlisted" ? "kaikille, ei listoilla" : editori.nakyvyys == "private" ? "seuraajille" : "vain mainituille"); kaytossa: !tyossa; onPainettu: editori.vaihda() }
            Text { height: 48; verticalAlignment: Text.AlignVCenter; text: syotto.text.length; color: "#9a9ab8"; font.pixelSize: 16 }
        }
    }

    Rectangle {
        id: valikko
        visible: false; anchors.fill: parent; color: "#dd000000"; z: 3
        MouseArea { anchors.fill: parent; onClicked: valikko.visible = false }
        Column {
            anchors.centerIn: parent; spacing: 14
            Nappi { width: 260; teksti: "Sulje sovellus"; onPainettu: Qt.quit() }
            Nappi { width: 260; teksti: "Kirjaudu ulos"; kaytossa: !tyossa; onPainettu: { valikko.visible = false; vahvistus.visible = true; } }
            Nappi { width: 260; teksti: "Peruuta"; onPainettu: valikko.visible = false }
        }
    }

    Rectangle {
        id: vahvistus
        visible: false; anchors.fill: parent; color: "#dd000000"; z: 3
        MouseArea { anchors.fill: parent }
        Column {
            anchors.centerIn: parent; spacing: 16
            Text { text: "Kirjaudutaanko ulos?"; color: "white"; font.pixelSize: 22 }
            Row {
                spacing: 10
                Nappi { teksti: "Kirjaudu ulos"; korostettu: true; onPainettu: { vahvistus.visible = false; L.kirjauduUlos(); } }
                Nappi { teksti: "Peruuta"; onPainettu: vahvistus.visible = false }
            }
        }
    }
}
