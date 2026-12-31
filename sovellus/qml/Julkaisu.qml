import QtQuick 1.0

Item {
    id: julkaisu
    property bool avattu: ListView.view.avattu == tunnus
    width: ListView.view.width; height: sisus.height + 21

    Rectangle { anchors.fill: parent; color: julkaisu.avattu ? "#23233a" : "transparent" }
    MouseArea { anchors.fill: parent; enabled: !tyossa && !julkaisu.avattu; onClicked: juuri.avaa(tunnus) }
    Column {
        id: sisus
        x: 14; y: 10; width: parent.width - 28; spacing: 4
        Teksti { visible: raaka != ""; raaka: tehostaja; color: "#9a9ab8"; font.pixelSize: 15; width: parent.width; clip: true }
        Item {
            width: parent.width; height: kuka.height
            Teksti { id: kuka; raaka: nimi + "  " + tili; color: "#a9aaff"; font.pixelSize: 18; font.bold: true; width: parent.width - milloin.width - 10; clip: true }
            Text { id: milloin; anchors.right: parent.right; text: aika; color: "#9a9ab8"; font.pixelSize: 15 }
        }
        Item {
            visible: varoitus != ""; width: parent.width; height: varo.height
            Teksti { id: varo; raaka: varoitus + (auki ? "  (piilota)" : "  (näytä)"); color: "#ffd54f"; font.pixelSize: 18; width: parent.width; wrapMode: Text.Wrap }
            MouseArea { anchors.fill: parent; onClicked: julkaisu.ListView.view.model.setProperty(index, "auki", !auki) }
        }
        Teksti { visible: raaka != "" && (varoitus == "" || auki); raaka: sisalto; font.pixelSize: 18; width: parent.width; wrapMode: Text.Wrap }
        Teksti { visible: raaka != "" && (varoitus == "" || auki); raaka: liitteet; color: "#b8d8b8"; font.pixelSize: 16; width: parent.width; wrapMode: Text.Wrap }
        Text { text: vastauksia + " vastausta   " + tehostuksia + " tehostusta" + (tehostettu ? " (sinäkin)" : "") + "   " + tykkayksia + " tykkäystä" + (tykatty ? " (sinäkin)" : ""); color: "#9a9ab8"; font.pixelSize: 14 }
        Flow {
            visible: julkaisu.avattu; width: parent.width; spacing: 6
            Nappi { teksti: "Vastaa"; korostettu: true; kaytossa: !tyossa; onPainettu: juuri.vastaa(index) }
            Nappi { teksti: tykatty ? "Poista tykkäys" : "Tykkää"; kaytossa: !tyossa; onPainettu: juuri.toimi(tunnus, tykatty ? "unfavourite" : "favourite") }
            Nappi { teksti: tehostettu ? "Poista tehostus" : "Tehosta"; visible: nakyvyys == "public" || nakyvyys == "unlisted"; kaytossa: !tyossa; onPainettu: juuri.toimi(tunnus, tehostettu ? "unreblog" : "reblog") }
            Nappi { teksti: "Tykkääjät"; visible: tykkayksia > 0; kaytossa: !tyossa; onPainettu: juuri.tilit(tunnus, "favourited_by") }
            Nappi { teksti: "Tehostajat"; visible: tehostuksia > 0; kaytossa: !tyossa; onPainettu: juuri.tilit(tunnus, "reblogged_by") }
            Nappi { teksti: "Avaa selaimessa"; visible: osoite != ""; onPainettu: apu.avaaSelain(osoite) }
        }
    }
    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#33334a" }
}
