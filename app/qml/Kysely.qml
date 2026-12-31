import QtQuick 1.0

Column {
    id: kyselynakyma
    property variant tiedot: null
    property bool avattu: false
    property string valitut: "," // e.g. ",0,2,"
    property bool aanestettavissa: tiedot ? tiedot.auki && avattu : false
    spacing: 5
    function valitse(i) {
        var k = "," + i + ",";
        if (valitut.indexOf(k) >= 0) valitut = valitut.replace(k, ",");
        else valitut = tiedot.moni ? valitut + i + "," : k;
    }
    Repeater {
        model: tiedot ? tiedot.vaihtoehdot.length : 0
        Rectangle {
            property variant kohta: kyselynakyma.tiedot.vaihtoehdot[index]
            property bool valittu: kyselynakyma.valitut.indexOf("," + index + ",") >= 0
            width: kyselynakyma.width; height: Math.max(kyselynakyma.aanestettavissa ? 44 : 30, kohtateksti.height + 8)
            radius: 4; color: vari.kortti; clip: true
            border { width: valittu ? 2 : 0; color: vari.painettu }
            Rectangle { visible: !kyselynakyma.tiedot.auki; width: parent.width * kohta.osuus / 100; height: parent.height; radius: 4; color: kohta.oma ? vari.omaAani : vari.osuus }
            Teksti { id: kohtateksti; x: 10; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 80; wrapMode: Text.Wrap; font.pixelSize: 16; raaka: (kyselynakyma.tiedot.auki ? (valittu ? "(x) " : "( ) ") : "") + kohta.teksti }
            Text { visible: !kyselynakyma.tiedot.auki; anchors { right: parent.right; rightMargin: 10; verticalCenter: parent.verticalCenter } text: kohta.osuus + " %"; color: vari.teksti; font.pixelSize: 16 }
            MouseArea { anchors.fill: parent; enabled: kyselynakyma.aanestettavissa && !tyossa; onClicked: kyselynakyma.valitse(index) }
        }
    }
    Text { text: tiedot ? tiedot.tila + (tiedot.auki && !avattu ? "   " + juuri.tr("Open the post to vote.") : "") : ""; color: vari.himmea; font.pixelSize: 14; width: parent.width; wrapMode: Text.Wrap }
    Nappi { visible: kyselynakyma.aanestettavissa; teksti: juuri.tr("Vote"); korostettu: true; kaytossa: !tyossa && kyselynakyma.valitut != ","; onPainettu: juuri.aanesta(tiedot.tunnus, kyselynakyma.valitut) }
}
