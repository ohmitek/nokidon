import QtQuick 1.0

Rectangle {
    property alias teksti: syote.text
    property alias vihje: ohje.text
    signal hyvaksytty
    function kohdista() { syote.forceActiveFocus(); }
    height: 48; radius: 6; color: vari.kentta; clip: true
    Text { id: ohje; x: 10; anchors.verticalCenter: parent.verticalCenter; visible: syote.text == ""; color: "#888899"; font.pixelSize: 18 }
    TextInput {
        id: syote
        anchors { left: parent.left; right: parent.right; margins: 10; verticalCenter: parent.verticalCenter }
        font.pixelSize: 20; color: vari.kentanTeksti; selectByMouse: true
        cursorDelegate: Rectangle { width: 2; color: vari.kentanTeksti; visible: syote.activeFocus }
        inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        onAccepted: parent.hyvaksytty()
    }
}
