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
    property alias lista: aikajana

    onSivuChanged: juuri.forceActiveFocus()
    Component.onCompleted: L.aloita()
    Connections { target: tls; onValmis: L.valmis(tunnus, http, virhe, varmenneVirhe, runko) }
    ListModel { id: julkaisut }

    Keys.onPressed: {
        if (sivu != "koti") return;
        if (event.key == Qt.Key_Down || event.key == Qt.Key_Space) aikajana.vierita(200);
        else if (event.key == Qt.Key_Up) aikajana.vierita(-200);
        else if (event.key == Qt.Key_R && !tyossa) L.haeKoti("");
        else return;
        event.accepted = true;
    }

    Rectangle {
        id: palkki
        width: parent.width; height: 56; color: "#23232f"; z: 2
        Text { anchors { left: parent.left; leftMargin: 14; verticalCenter: parent.verticalCenter } text: "E7don"; color: "white"; font.pixelSize: 24 }
        Row {
            anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
            spacing: 6
            Nappi { teksti: "Päivitä"; korostettu: true; visible: sivu == "koti"; kaytossa: !tyossa; onPainettu: L.haeKoti("") }
            Nappi { teksti: "Kirjaudu ulos"; visible: sivu == "koti"; kaytossa: !tyossa; onPainettu: vahvistus.visible = true }
            Nappi { teksti: "Sulje"; onPainettu: Qt.quit() }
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
        Row {
            spacing: 10
            Nappi { teksti: "Kirjaudu"; korostettu: true; kaytossa: !tyossa; onPainettu: L.kirjaudu(palvelin.teksti) }
            Nappi { teksti: "Tuo tiedostosta"; kaytossa: !tyossa; onPainettu: L.tuo() }
        }
    }

    Column {
        visible: sivu == "koodi"
        anchors { top: tila.bottom; left: parent.left; right: parent.right; margins: 14 }
        spacing: 12
        Text { width: parent.width; wrapMode: Text.Wrap; color: "white"; font.pixelSize: 18; text: "Avaa selain, hyväksy E7don ja kirjoita tai liitä saamasi koodi tähän." }
        Kentta { id: koodi; width: parent.width; onHyvaksytty: if (!tyossa) L.annaKoodi(teksti) }
        Row {
            spacing: 10
            Nappi { teksti: "Avaa selain"; kaytossa: !tyossa; onPainettu: apu.avaaSelain(L.valtuutus()) }
            Nappi { teksti: "Valmis"; korostettu: true; kaytossa: !tyossa; onPainettu: L.annaKoodi(koodi.teksti) }
            Nappi { teksti: "Takaisin"; kaytossa: !tyossa; onPainettu: { ilmoitus = ""; sivu = "alku"; } }
        }
    }

    ListView {
        id: aikajana
        visible: sivu == "koti"
        anchors { top: tila.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        clip: true; model: julkaisut; cacheBuffer: 400
        function vierita(d) { contentY = Math.max(0, Math.min(contentY + d, Math.max(0, contentHeight - height))); }
        delegate: Item {
            width: aikajana.width; height: sisus.height + 21
            Column {
                id: sisus
                x: 14; y: 10; width: parent.width - 28; spacing: 4
                Text { visible: tehostaja != ""; text: tehostaja; textFormat: Text.PlainText; color: "#9a9ab8"; font.pixelSize: 15; width: parent.width; elide: Text.ElideRight }
                Item {
                    width: parent.width; height: kuka.height
                    Text { id: kuka; text: nimi + "  " + tili; textFormat: Text.PlainText; color: "#a9aaff"; font.pixelSize: 18; font.bold: true; width: parent.width - milloin.width - 10; elide: Text.ElideRight }
                    Text { id: milloin; anchors.right: parent.right; text: aika; color: "#9a9ab8"; font.pixelSize: 15 }
                }
                Text { visible: varoitus != ""; text: varoitus + (auki ? "  (piilota)" : "  (näytä)"); textFormat: Text.PlainText; color: "#ffd54f"; font.pixelSize: 18; width: parent.width; wrapMode: Text.Wrap }
                Text { visible: sisalto != "" && (varoitus == "" || auki); text: sisalto; textFormat: Text.PlainText; color: "white"; font.pixelSize: 18; width: parent.width; wrapMode: Text.Wrap }
                Text { visible: liitteet != "" && (varoitus == "" || auki); text: liitteet; textFormat: Text.PlainText; color: "#b8d8b8"; font.pixelSize: 16; width: parent.width; wrapMode: Text.Wrap }
                Text { text: luvut; color: "#9a9ab8"; font.pixelSize: 14 }
            }
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#33334a" }
            MouseArea { anchors.fill: parent; enabled: varoitus != ""; onClicked: julkaisut.setProperty(index, "auki", !auki) }
        }
        footer: Item {
            width: aikajana.width; height: julkaisut.count && !loppu ? 70 : 0
            Nappi { anchors.centerIn: parent; visible: julkaisut.count > 0 && !loppu; teksti: "Näytä vanhempia"; kaytossa: !tyossa; onPainettu: L.haeKoti(julkaisut.get(julkaisut.count - 1).tunnus) }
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
