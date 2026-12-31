import QtQuick 1.0

Rectangle {
    id: nappi
    property alias teksti: t.text
    property bool korostettu: false
    property bool kaytossa: true
    property bool tiivis: false
    signal painettu
    width: t.width + (tiivis ? 16 : 32); height: 48; radius: 6
    color: !kaytossa ? vari.kortti : alue.pressed ? vari.painettu : korostettu ? vari.korostus : vari.nappi
    Text { id: t; anchors.centerIn: parent; color: nappi.kaytossa ? vari.teksti : "#888899"; font.pixelSize: nappi.tiivis ? 16 : 19 }
    MouseArea { id: alue; anchors.fill: parent; enabled: nappi.kaytossa; onClicked: nappi.painettu() }
}
