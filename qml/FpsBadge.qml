// Shared by both apps. screen.c leaves these pixels to Qt, including on a video repaint.
import QtQuick 2.0

Rectangle {
    id: badge
    objectName: "fpsBadge"
    property int rate: -2
    width: 48; height: 48
    color: "#123320"
    Text {
        anchors.horizontalCenter: parent.horizontalCenter; y: 1
        text: "FPS"; color: "#91efb3"
        font.pixelSize: 13; font.bold: true
    }
    Text {
        objectName: "fpsDigits"
        anchors.centerIn: parent; anchors.verticalCenterOffset: 8
        text: badge.rate < 0 ? "--" : badge.rate > 999 ? "999+" : String(badge.rate)
        color: "#39ff75"
        font.pixelSize: badge.rate > 999 ? 14 : badge.rate >= 100 ? 18 : 23
        font.bold: true
    }
}
