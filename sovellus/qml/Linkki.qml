import QtQuick 1.0

// Linkin esikatselukortti tai pelkka osoite. Napautus avaa selaimen.
Rectangle {
    id: linkki
    property string osoite: ""
    property string otsikko: ""
    property string kuvaosoite: ""
    height: otsikko != "" ? 72 : 44; radius: 6; clip: true
    color: linkkialue.pressed ? "#4a4a6a" : "#2b2b38"
    Kuva { id: linkkikuva; visible: linkki.kuvaosoite != ""; x: 4; y: 4; width: visible ? 64 : 0; height: 64; osoite: linkki.kuvaosoite }
    Column {
        anchors { left: linkkikuva.right; leftMargin: 8; right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter }
        spacing: 2
        Item {
            visible: linkki.otsikko != ""; width: parent.width; height: Math.min(kaksi.height, linkkiteksti.height); clip: true
            Text { id: kaksi; visible: false; text: "X\nX"; font.pixelSize: 16 } // kahden rivin korkeus
            Teksti { id: linkkiteksti; raaka: linkki.otsikko; width: parent.width; wrapMode: Text.Wrap; font.pixelSize: 16 }
        }
        Text {
            // Kortissa naytetaan aina todellinen kohdepalvelin.
            text: linkki.otsikko != "" ? linkki.osoite.replace(/^https?:\/\//i, "").replace(/[\/?#].*$/, "") : linkki.osoite.replace(/^https?:\/\//i, "")
            textFormat: Text.PlainText; color: "#a9aaff"; font.pixelSize: linkki.otsikko != "" ? 14 : 16; width: parent.width; elide: Text.ElideRight
        }
    }
    MouseArea { id: linkkialue; anchors.fill: parent; onClicked: apu.avaaSelain(linkki.osoite) }
}
