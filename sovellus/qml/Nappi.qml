import QtQuick 1.0

Rectangle {
    id: nappi
    property alias teksti: t.text
    property bool korostettu: false
    property bool kaytossa: true
    property bool tiivis: false
    signal painettu
    width: t.width + (tiivis ? 16 : 32); height: 48; radius: 6
    color: !kaytossa ? "#2b2b38" : alue.pressed ? "#8b8cff" : korostettu ? "#6364ff" : "#444455"
    Text { id: t; anchors.centerIn: parent; color: nappi.kaytossa ? "white" : "#888899"; font.pixelSize: nappi.tiivis ? 16 : 19 }
    MouseArea { id: alue; anchors.fill: parent; enabled: nappi.kaytossa; onClicked: nappi.painettu() }
}
