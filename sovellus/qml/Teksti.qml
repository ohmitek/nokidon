import QtQuick 1.0

// Teksti, jonka emojit ja palvelinten omat hymiot naytetaan kuvina.
Text {
    id: teksti
    property string raaka: ""
    property string hymiot: "" // riveja: koodi osoite
    property int versio: 0
    property string rikas: apu.emojit(raaka, hymiot == "" ? "" : ladatut(versio))
    function ladatut(v) {
        var r = hymiot.split("\n"), u = [];
        for (var i = 0; i < r.length; ++i) {
            var o = r[i].split(" ");
            if (raaka.indexOf(":" + o[0] + ":") < 0) continue;
            var t = kuvahaku.hae(o[1]);
            if (t != "") u.push(o[0] + " " + t);
        }
        return u.join("\n");
    }
    Connections {
        target: teksti.hymiot == "" ? null : kuvahaku
        onHaettu: if (haettuTiedosto != "" && teksti.hymiot.indexOf(haettuOsoite) >= 0) ++teksti.versio
    }
    textFormat: rikas ? Text.RichText : Text.PlainText
    text: rikas ? rikas : raaka
    color: "white"
}
