import QtQuick 1.0

Rectangle {
    id: nappi
    property alias teksti: t.text
    property bool korostettu: false
    property bool kaytossa: true
    property bool tiivis: false
    property string kuvake: "" // image in the resources, e.g. img/bell
    signal painettu
    width: sisalto.width + (kuvake != "" ? 16 : tiivis ? 16 : 32); height: 48; radius: 6
    color: !kaytossa ? vari.kortti : alue.pressed ? vari.painettu : korostettu ? vari.korostus : vari.nappi
    Row {
        id: sisalto
        anchors.centerIn: parent; spacing: nappi.kuvake != "" && t.text != "" ? 5 : 0
        Image { source: nappi.kuvake != "" ? "qrc:/" + nappi.kuvake + ".png" : ""; visible: nappi.kuvake != ""; width: visible ? 24 : 0; height: 24; anchors.verticalCenter: parent.verticalCenter; opacity: nappi.kaytossa ? 1 : 0.5 }
        Text { id: t; anchors.verticalCenter: parent.verticalCenter; color: nappi.kaytossa ? vari.teksti : "#888899"; font.pixelSize: nappi.tiivis ? 16 : 19 }
    }
    MouseArea { id: alue; anchors.fill: parent; enabled: nappi.kaytossa; onClicked: nappi.painettu() }
}
