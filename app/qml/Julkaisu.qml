import QtQuick 1.0

Item {
    id: julkaisu
    property bool avattu: ListView.view.avattu == tunnus
    property bool esilla: varoitus == "" || auki
    property variant kuvat: kuvalista ? JSON.parse(kuvalista) : []
    width: ListView.view.width; height: sisus.height + 21

    Rectangle { anchors.fill: parent; color: julkaisu.avattu ? vari.avattu : "transparent" }
    MouseArea { anchors.fill: parent; enabled: !tyossa && !julkaisu.avattu; onClicked: juuri.avaa(tunnus) }
    Column {
        id: sisus
        x: 14; y: 10; width: parent.width - 28; spacing: 4
        Teksti { visible: raaka != ""; raaka: tehostaja; hymiot: tehostajanHymiot; color: vari.himmea; font.pixelSize: 15; width: parent.width; clip: true }
        Item {
            width: parent.width; height: 40
            Kuva {
                id: naamakuva; width: 40; height: 40; osoite: naama
                MouseArea { anchors.fill: parent; enabled: !tyossa; onClicked: juuri.avaaProfiili(tiliId) }
            }
            Column {
                anchors { left: naamakuva.right; leftMargin: 10; right: milloin.left; rightMargin: 10; verticalCenter: parent.verticalCenter }
                Teksti { raaka: pysty ? nimi : nimi + "  " + tili; hymiot: hymiolista; color: vari.nimi; font.pixelSize: 18; font.bold: true; width: parent.width; clip: true }
                Text { visible: pysty; text: tili; textFormat: Text.PlainText; color: vari.himmea; font.pixelSize: 14; width: parent.width; elide: Text.ElideRight }
            }
            Text { id: milloin; anchors.right: parent.right; text: aika; color: vari.himmea; font.pixelSize: 15 }
        }
        Item {
            visible: varoitus != ""; width: parent.width; height: varo.height
            Teksti { id: varo; hymiot: hymiolista; raaka: varoitus + "  (" + (auki ? juuri.tr("hide") : juuri.tr("show")) + ")"; color: "#ffd54f"; font.pixelSize: 18; width: parent.width; wrapMode: Text.Wrap }
            MouseArea { anchors.fill: parent; onClicked: julkaisu.ListView.view.model.setProperty(index, "auki", !auki) }
        }
        Teksti { visible: raaka != "" && julkaisu.esilla; raaka: sisalto; hymiot: hymiolista; font.pixelSize: 18; width: parent.width; wrapMode: Text.Wrap }
        Teksti { visible: raaka != "" && julkaisu.esilla; raaka: liitteet; color: "#b8d8b8"; font.pixelSize: 16; width: parent.width; wrapMode: Text.Wrap }
        Kysely { visible: kysely != "" && julkaisu.esilla; width: parent.width; avattu: julkaisu.avattu; tiedot: kysely != "" ? JSON.parse(kysely) : null }
        Flow {
            visible: julkaisu.kuvat.length > 0 && julkaisu.esilla
            width: parent.width; spacing: 6
            Repeater {
                model: julkaisu.kuvat.length
                Kuva {
                    property variant tiedot: julkaisu.kuvat[index]
                    height: julkaisu.kuvat.length > 1 ? 150 : Math.min(220, julkaisu.width / tiedot.suhde)
                    width: julkaisu.kuvat.length > 1 ? Math.min(300, Math.floor((sisus.width - 6) / 2)) : Math.min(sisus.width, height * tiedot.suhde)
                    osoite: tiedot.osoite; nayta: julkaisu.esilla
                    Text { anchors.centerIn: parent; visible: parent.tila != Image.Ready; text: parent.vika ? juuri.tr("No image") : juuri.tr("Loading image..."); color: vari.himmea; font.pixelSize: 15 }
                    Rectangle {
                        visible: tiedot.video; anchors { left: parent.left; bottom: parent.bottom; margins: 6 }
                        width: 60; height: 24; radius: 4; color: "#cc000000"
                        Text { anchors.centerIn: parent; text: juuri.tr("Video"); color: vari.teksti; font.pixelSize: 15 }
                    }
                    MouseArea { anchors.fill: parent; onClicked: juuri.naytaKuva(tiedot.osoite, tiedot.teksti, tiedot.iso) }
                }
            }
        }
        Linkki { property variant tiedot: kortti != "" ? JSON.parse(kortti) : null; visible: kortti != "" && julkaisu.esilla; width: parent.width; osoite: tiedot ? tiedot.osoite : ""; otsikko: tiedot ? tiedot.otsikko : ""; kuvaosoite: tiedot && julkaisu.esilla ? tiedot.kuva : "" }
        Repeater {
            model: julkaisu.avattu && julkaisu.esilla && linkit != "" ? linkit.split("\n") : 0
            Linkki { width: sisus.width; osoite: modelData }
        }
        Text { text: juuri.maara(vastauksia, "reply", "replies") + "   " + juuri.maara(tehostuksia, "boost", "boosts") + (tehostettu ? " " + juuri.tr("(you too)") : "") + "   " + juuri.maara(tykkayksia, "like", "likes") + (tykatty ? " " + juuri.tr("(you too)") : ""); color: vari.himmea; font.pixelSize: 14; width: parent.width; wrapMode: Text.Wrap }
        Flow {
            visible: julkaisu.avattu; width: parent.width; spacing: 6
            Nappi { tiivis: pysty; teksti: juuri.tr("Reply"); korostettu: true; kaytossa: !tyossa; onPainettu: juuri.vastaa(index) }
            Nappi { tiivis: pysty; teksti: tykatty ? juuri.tr("Unlike") : juuri.tr("Like"); kaytossa: !tyossa; onPainettu: juuri.toimi(tunnus, tykatty ? "unfavourite" : "favourite") }
            Nappi { tiivis: pysty; teksti: tehostettu ? juuri.tr("Unboost") : juuri.tr("Boost"); visible: nakyvyys == "public" || nakyvyys == "unlisted"; kaytossa: !tyossa; onPainettu: juuri.toimi(tunnus, tehostettu ? "unreblog" : "reblog") }
            Nappi { tiivis: pysty; teksti: merkitty ? juuri.tr("Remove bookmark") : juuri.tr("Bookmark"); kaytossa: !tyossa; onPainettu: juuri.kirjanmerkki(tunnus, !merkitty) }
            Nappi { tiivis: pysty; teksti: juuri.tr("Liked by"); visible: tykkayksia > 0; kaytossa: !tyossa; onPainettu: juuri.tilit(tunnus, "favourited_by") }
            Nappi { tiivis: pysty; teksti: juuri.tr("Boosted by"); visible: tehostuksia > 0; kaytossa: !tyossa; onPainettu: juuri.tilit(tunnus, "reblogged_by") }
            Nappi { tiivis: pysty; teksti: juuri.tr("Open in browser"); visible: osoite != ""; onPainettu: apu.avaaSelain(osoite) }
            Nappi { tiivis: pysty; teksti: juuri.tr("Delete post"); visible: oma; kaytossa: !tyossa; onPainettu: juuri.kysyPoisto(tunnus) }
        }
    }
    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: vari.tila }
}
