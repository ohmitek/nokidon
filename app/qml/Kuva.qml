import QtQuick 1.0

// Network image, fetched only when nayta is true.
Rectangle {
    id: kuva
    property string osoite: ""
    property bool nayta: true
    property bool tayta: true
    property string tiedosto: ""
    property bool vika: false
    property alias tila: sisalto.status
    color: vari.kortti; clip: true
    function paivita() { if (nayta && osoite != "" && tiedosto == "") tiedosto = kuvahaku.hae(osoite); }
    onNaytaChanged: paivita()
    onOsoiteChanged: { tiedosto = ""; vika = false; paivita(); }
    Component.onCompleted: paivita()
    Connections {
        target: kuvahaku
        onHaettu: if (haettuOsoite == kuva.osoite) { kuva.tiedosto = haettuTiedosto; kuva.vika = haettuTiedosto == ""; }
    }
    Image {
        id: sisalto
        anchors.fill: parent
        asynchronous: true; smooth: true
        fillMode: kuva.tayta ? Image.PreserveAspectCrop : Image.PreserveAspectFit
        source: kuva.tiedosto
    }
}
