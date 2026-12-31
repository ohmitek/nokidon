import QtQuick 1.0

// Verkkokuva. Haetaan vasta, kun nayta on tosi.
Rectangle {
    id: kuva
    property string osoite: ""
    property bool nayta: true
    property bool tayta: true
    property string tiedosto: ""
    property bool vika: false
    property alias tila: sisalto.status
    color: "#2b2b38"; clip: true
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
