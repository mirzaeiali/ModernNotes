import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: control

    property string titleText: qsTrId("Color")
    property var colors: []
    property bool allowReset: true

    signal colorChosen(string color, bool reset)

    padding: 12
    modal: false
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        implicitWidth: 224
        color: Theme.popover
        radius: Theme.radiusMedium
        border.width: 1
        border.color: Theme.borderStrong
    }

    contentItem: ColumnLayout {
        spacing: 9

        Text {
            Layout.fillWidth: true
            text: control.titleText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontCaption
            font.weight: Theme.weightMedium
            color: Theme.textMuted
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        GridLayout {
            columns: 6
            columnSpacing: 7
            rowSpacing: 7

            Repeater {
                model: control.colors

                delegate: Rectangle {
                    required property string modelData

                    width: 24
                    height: 24
                    radius: 7
                    color: modelData === "transparent" ? Theme.raised : modelData
                    border.width: 1
                    border.color: modelData === "transparent" ? Theme.borderStrong : Theme.alpha("#000000", 0.18)
                    scale: swatchArea.containsMouse ? 1.1 : 1.0
                    Behavior on scale { NumberAnimation { duration: Theme.durationFast } }

                    Text {
                        visible: modelData === "transparent"
                        anchors.centerIn: parent
                        text: "✕"
                        font.family: Theme.fontFamily
                        font.pixelSize: 10
                        color: Theme.textMuted
                    }

                    MouseArea {
                        id: swatchArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            control.colorChosen(modelData, modelData === "transparent");
                            control.close();
                        }
                    }
                }
            }
        }

        ActionButton {
            Layout.fillWidth: true
            visible: control.allowReset
            text: qsTrId("Remove color (automatic)")
            iconName: "close"
            variant: "ghost"
            compact: true
            onClicked: {
                control.colorChosen("transparent", true);
                control.close();
            }
        }
    }
}
