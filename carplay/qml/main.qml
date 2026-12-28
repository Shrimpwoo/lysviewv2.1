// Lysview CarPlay - the one page: CarPlay opens over it by itself. It is seen while there is no iPhone, and after CarPlay was left.
//
// The window covers all 768 x 1024 pixels, see-through; ../../view/shell.cpp sets the properties below. 748 x 856 of it are the app's in
// full view. ../../view/screen.c draws CarPlay's picture over this page.
import QtQuick 2.0

Item {
    id: plane
    width: 768; height: 1024

    property int safeX: 0
    property int safeY: 0
    property int safeWidth: 0
    property int safeHeight: 0
    property int freeY: 0                         // on the home screen a banner of the unit covers what is above
    property int layoutState: 0                   // 3: a place on the home screen, 4: full view
    property int car: 0                           // the car's CarPlay program. -2: another one than we know, -1: out of reach, 0: not found yet, 1: there, 2: with an iPhone
    property int size: 0                          // 0: the car's own, 1: full once the iPhone is unplugged, 2: full, 3: the car's own once it is unplugged
    property int live: 0                          // 0: no, 1: the iPhone is asked, 2: its picture is there, below 0: why it ended
    property int pictureHeight: 0                 // of the iPhone's picture while it is on the screen
    property int videoFps: -2                     // -2 hidden, -1 collecting the first sample
    signal fullScreenAsked()
    signal command(int what, int value)           // 2: show CarPlay; 3: a finger comes down on it

    property bool full: layoutState === 4
    property bool showing: full && live === 2
    onFullChanged: if (full) command(2, 1)        // also before there is an iPhone: it opens with the connection
    onCarChanged: if (full && car === 2 && live <= 0) command(2, 1)

    property bool closed: car === 2 && live <= 0 && !soon.running      // the iPhone gave the screen back, or it failed
    Timer { id: soon; interval: 1500; running: plane.full && plane.car === 2 && plane.live === 0 }      // on its way: no button for a blink
    property string head: car < 0 ? "Not available" : car === 0 ? "One moment" : car === 1 ? "Connect your iPhone" : live < 0 ? "CarPlay did not open" : closed ? "CarPlay is closed" : "Opening CarPlay"
    property string detail: car === -2 ? "This car has another CarPlay program. Nothing was changed."
                          : car === -1 ? "The car's CarPlay program is out of reach. Nothing was changed."
                          : car === 0 ? "Looking for the car's CarPlay."
                          : car === 1 ? "CarPlay opens here by itself."
                          : live < 0 ? "If it stays like this, unplug the iPhone and connect it again."
                          : live === 0 && !closed ? "" : live === 1 ? "Asking the iPhone for its picture." : size === 1 ? "For the full size, unplug the iPhone and connect it again." : ""

    Rectangle {
        objectName: "box"
        x: plane.safeX; y: plane.freeY; width: plane.safeWidth; height: Math.max(0, plane.safeY + plane.safeHeight - plane.freeY)
        visible: height > 0 && !(plane.showing && plane.pictureHeight >= 600)
        color: "#070918"; clip: true
        Image { anchors.horizontalCenter: parent.horizontalCenter; y: plane.full ? 0 : -236; source: "dawn.png" }
        Column {
            x: 48; width: parent.width - 96; spacing: 14; visible: !plane.showing
            anchors.bottom: parent.bottom; anchors.bottomMargin: key.visible ? 172 : 84
            Text { objectName: "head"; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; text: plane.head; color: "#ffffff"; font.pixelSize: 44; font.weight: Font.DemiBold }
            Text { objectName: "detail"; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; visible: text !== ""; text: plane.detail; color: "#c9cfe6"; font.pixelSize: 26 }
        }
        Rectangle {
            id: key
            objectName: "key"
            x: 48; width: parent.width - 96; height: 92; radius: 34
            anchors.bottom: parent.bottom; anchors.bottomMargin: 44
            visible: !plane.full || plane.closed
            color: press.pressed ? "#cfd6ea" : "#ffffff"
            Text { objectName: "label"; anchors.centerIn: parent; text: !plane.full ? "Open full view" : plane.live < 0 ? "Try again" : "Open CarPlay"; color: "#14162e"; font.pixelSize: 30; font.weight: Font.DemiBold }
            MouseArea { id: press; objectName: "press"; anchors.fill: parent; onClicked: if (plane.full) plane.command(2, 1); else plane.fullScreenAsked() }
        }
        Text {
            objectName: "again"
            x: 40; width: parent.width - 80; horizontalAlignment: Text.AlignHCenter
            anchors.bottom: parent.bottom; anchors.bottomMargin: 36
            visible: plane.showing
            color: "#c9cfe6"; font.pixelSize: 26; wrapMode: Text.WordWrap
            text: "Unplug the iPhone and connect it again for the full size."
        }
    }
    FpsBadge {
        rate: plane.videoFps
        visible: plane.showing && rate >= -1
        x: plane.safeX + plane.safeWidth - width
        y: plane.safeY + Math.floor((plane.safeHeight - plane.pictureHeight) / 2)
    }
    MouseArea { objectName: "touch"; anchors.fill: parent; enabled: plane.showing; onPressed: plane.command(3, 1) }
}
