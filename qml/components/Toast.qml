import ModernNotes 1.0
import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property string message: ""
    property string kind: "success"
    property int duration: 2800

    height: 46
    opacity: 0
    visible: opacity > 0
    z: 5000

    function show(toastKind, toastMessage) {
        if (!toastMessage)
            return;
        root.kind = toastKind || "success";
        root.message = toastMessage;
        hideTimer.restart();
        root.opacity = 1.0;
    }

    function hide() {
        root.opacity = 0.0;
    }

    readonly property color accentForKind: kind === "error" ? Theme.destructive
                                             : kind === "info" ? Theme.textMuted
                                                               : Theme.success

    Behavior on opacity { NumberAnimation { duration: Theme.durationBase } }

    Timer {
        id: hideTimer
        interval: root.duration
        onTriggered: root.hide()
    }

    Rectangle {
        id: pill
        anchors.centerIn: parent
        height: 42
        width: row.implicitWidth + 34
        radius: Theme.radiusPill
        color: Theme.popover
        border.width: 1
        border.color: Theme.borderStrong

        RowLayout {
            id: row
            anchors.centerIn: parent
            spacing: 9
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: root.accentForKind
                Layout.alignment: Qt.AlignVCenter
            }

            Text {
                text: root.message
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                color: Theme.text
                verticalAlignment: Text.AlignVCenter
                Layout.maximumWidth: 460
                elide: Text.ElideRight
            }
        }
    }
}
