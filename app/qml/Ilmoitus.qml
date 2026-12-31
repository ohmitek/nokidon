import QtQuick 1.0

Item {
    id: rivitys
    width: ListView.view.width; height: Math.max(40, tekstit.height) + 21
    MouseArea {
        anchors.fill: parent; enabled: !tyossa
        onClicked: { if (aihe != "") juuri.avaaAihe(aihe); else if (julkaisu != "") juuri.avaa(julkaisu); else if (tiliId != "") juuri.avaaProfiili(tiliId); else if (osoite != "") apu.avaaSelain(osoite); }
    }
    Kuva { id: naamakuva; x: 14; y: 10; width: 40; height: 40; osoite: naama; visible: aihe == ""
        MouseArea { anchors.fill: parent; enabled: !tyossa && tiliId != ""; onClicked: juuri.avaaProfiili(tiliId) }
    }
    Column {
        id: tekstit
        anchors { left: naamakuva.right; leftMargin: 10; right: parent.right; rightMargin: 14 }
        y: 10; spacing: 4
        Item {
            width: parent.width; height: otsake.height
            Teksti { id: otsake; raaka: otsikko; hymiot: hymiolista; color: vari.nimi; font.pixelSize: 18; font.bold: true; width: parent.width - milloin.width - 10; wrapMode: Text.Wrap }
            Text { id: milloin; anchors.right: parent.right; text: aika; color: vari.himmea; font.pixelSize: 15 }
        }
        Teksti { visible: raaka != ""; raaka: ote; hymiot: hymiolista; font.pixelSize: 16; color: vari.ote; width: parent.width; wrapMode: Text.Wrap }
    }
    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: vari.tila }
}
