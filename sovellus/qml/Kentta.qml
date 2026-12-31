import QtQuick 1.0

Rectangle {
    property alias teksti: syote.text
    signal hyvaksytty
    function kohdista() { syote.forceActiveFocus(); }
    height: 48; radius: 6; color: "white"; clip: true
    TextInput {
        id: syote
        anchors { left: parent.left; right: parent.right; margins: 10; verticalCenter: parent.verticalCenter }
        font.pixelSize: 20; color: "black"; selectByMouse: true
        inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        onAccepted: parent.hyvaksytty()
    }
}
