import QtQuick 1.0

Rectangle {
    id: juuri
    color: "#16161f"
    property bool kaynnissa: false
    property string oma: "Odottaa"
    property string omaVari: "#cccccc"
    property string huono: "Odottaa"
    property string huonoVari: "#cccccc"

    function aloita() {
        if (kaynnissa) return;
        kaynnissa = true;
        oma = "Haetaan..."; omaVari = "#cccccc";
        huono = "Odottaa"; huonoVari = "#cccccc";
        testi.hae("oma", "mementomori.social", "/api/v2/instance");
    }

    Connections {
        target: testi
        onValmis: {
            var lisa = (salaus ? "\nSalaus: " + salaus : "") + (varmenneVirhe ? "\n" + varmenneVirhe : "") + "\nAika: " + ms + " ms";
            if (tunnus == "oma") {
                try {
                    if (virhe) throw virhe;
                    var d = JSON.parse(runko);
                    juuri.oma = "OK: " + d.title + "\nMastodon " + d.version + lisa;
                    juuri.omaVari = "#7ee08a";
                } catch (e) {
                    juuri.oma = "VIRHE (HTTP " + http + "): " + e + lisa;
                    juuri.omaVari = "#ff8a80";
                }
                juuri.huono = "Haetaan...";
                testi.hae("huono", "self-signed.badssl.com", "/");
            } else {
                if (http > 0) {
                    juuri.huono = "VAARA: virheellinen varmenne hyväksyttiin" + lisa;
                    juuri.huonoVari = "#ff8a80";
                } else if (varmenneVirhe) {
                    juuri.huono = "OK: virheellinen varmenne hylättiin" + lisa;
                    juuri.huonoVari = "#7ee08a";
                } else {
                    juuri.huono = "EPÄSELVÄ, yhteys ei onnistunut: " + virhe + lisa;
                    juuri.huonoVari = "#ffd54f";
                }
                juuri.kaynnissa = false;
            }
        }
    }

    Flickable {
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: napit.top; margins: 14 }
        contentHeight: sisalto.height
        clip: true
        Column {
            id: sisalto
            width: parent.width
            spacing: 8
            Text { text: "E7don-yhteystesti 0.2"; color: "white"; font.pixelSize: 26 }
            Text { text: testi.ymparisto(); color: "#aaaaaa"; font.pixelSize: 17; width: parent.width; wrapMode: Text.Wrap }
            Text { text: "1. mementomori.social"; color: "white"; font.pixelSize: 20 }
            Text { text: juuri.oma; textFormat: Text.PlainText; color: juuri.omaVari; font.pixelSize: 18; width: parent.width; wrapMode: Text.Wrap }
            Text { text: "2. Varmenteiden tarkistus"; color: "white"; font.pixelSize: 20 }
            Text { text: juuri.huono; textFormat: Text.PlainText; color: juuri.huonoVari; font.pixelSize: 18; width: parent.width; wrapMode: Text.Wrap }
        }
    }

    Row {
        id: napit
        anchors { bottom: parent.bottom; left: parent.left; right: parent.right; margins: 10 }
        height: 56
        spacing: 10
        Rectangle {
            width: (parent.width - 10) / 2; height: 56; radius: 6
            color: juuri.kaynnissa ? "#444455" : "#6364ff"
            Text { anchors.centerIn: parent; text: juuri.kaynnissa ? "Testataan..." : "Testaa"; color: "white"; font.pixelSize: 22 }
            MouseArea { anchors.fill: parent; onClicked: juuri.aloita() }
        }
        Rectangle {
            width: (parent.width - 10) / 2; height: 56; radius: 6; color: "#444455"
            Text { anchors.centerIn: parent; text: "Sulje"; color: "white"; font.pixelSize: 22 }
            MouseArea { anchors.fill: parent; onClicked: Qt.quit() }
        }
    }
}
