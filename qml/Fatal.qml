import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    width: 760
    height: 520
    visible: true
    title: qsTrId("ModernNotes — Startup error")
    color: Theme.background

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(560, parent.width - 48)
        spacing: 16

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 64
            height: 64
            radius: 18
            color: Theme.destructiveSoft
            border.width: 1
            border.color: Theme.alpha(Theme.destructive, 0.4)

            Text {
                anchors.centerIn: parent
                text: "!"
                font.family: Theme.fontFamily
                font.pixelSize: 30
                font.weight: Theme.weightBold
                color: Theme.destructive
            }
        }

        Text {
            Layout.fillWidth: true
            text: qsTrId("The app could not open the database")
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontTitle
            font.weight: Theme.weightSemiBold
            color: Theme.text
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: errorText.implicitHeight + 28
            radius: Theme.radiusMedium
            color: Theme.raised
            border.width: 1
            border.color: Theme.border

            Text {
                id: errorText
                anchors.fill: parent
                anchors.margins: 14
                text: typeof fatalError !== "undefined" ? fatalError : qsTrId("Unknown error")
                wrapMode: Text.WrapAnywhere
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                color: Theme.textSecondary
                horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
            }
        }

        Text {
            Layout.fillWidth: true
            text: qsTrId("The data folder must be writable. Close the app, check permissions, and run it again.")
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            color: Theme.textMuted
        }

        Button {
            Layout.alignment: Qt.AlignHCenter
            text: qsTrId("Quit app")
            onClicked: Qt.quit()
            contentItem: Text {
                text: parent.text
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                color: Theme.textOnAccent
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                implicitWidth: 140
                implicitHeight: 38
                radius: Theme.radiusSmall
                color: Theme.accent
            }
        }
    }
}
