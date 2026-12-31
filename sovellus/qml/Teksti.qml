import QtQuick 1.0

// Teksti, jonka emojit naytetaan kuvina.
Text {
    property string raaka: ""
    property string rikas: apu.emojit(raaka)
    textFormat: rikas ? Text.RichText : Text.PlainText
    text: rikas ? rikas : raaka
    color: "white"
}
