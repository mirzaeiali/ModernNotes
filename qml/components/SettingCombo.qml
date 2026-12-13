import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ComboBox {
    id: control

    property bool compact: false

    Layout.fillWidth: true
    implicitHeight: compact ? 30 : 34
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontBody

    background: Rectangle {
        radius: Theme.radiusSmall
        color: Theme.backgroundElevated
        border.width: 1
        border.color: control.activeFocus ? Theme.accent : Theme.border
    }

    contentItem: Text {
        leftPadding: 10
        rightPadding: control.indicator ? control.indicator.width + 8 : 10
        text: control.displayText
        font: control.font
        color: control.enabled ? Theme.text : Theme.textFaint
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    delegate: ItemDelegate {
        width: control.width
        implicitHeight: 32
        highlighted: control.highlightedIndex === index

        contentItem: Text {
            text: control.textRole ? (modelData[control.textRole] !== undefined
                                     ? modelData[control.textRole] : modelData) : modelData
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            color: highlighted ? Theme.text : Theme.textSecondary
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        background: Rectangle {
            color: highlighted ? Theme.accentSoft : "transparent"
        }
    }

    popup: Popup {
        y: control.height + 4
        width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 320)
        padding: 4

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
        }

        background: Rectangle {
            color: Theme.popover
            radius: Theme.radiusMedium
            border.width: 1
            border.color: Theme.borderStrong
        }
    }
}
