import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: control

    property string variant: "secondary" // primary | secondary | ghost | destructive | accentGhost
    property string iconName: ""
    property int iconSize: 16
    property bool compact: false

    implicitHeight: compact ? 30 : 36
    implicitWidth: Math.max(compact ? 72 : 92, contentRow.implicitWidth + (compact ? 20 : 28))
    leftPadding: compact ? 10 : 14
    rightPadding: compact ? 10 : 14
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus

    readonly property bool _primary: variant === "primary"
    readonly property bool _destructive: variant === "destructive"
    readonly property bool _ghost: variant === "ghost"
    readonly property bool _accentGhost: variant === "accentGhost"

    background: Rectangle {
        radius: Theme.radiusSmall
        color: {
            if (control._primary) {
                if (control.down) return Theme.accentPressed;
                if (control.hovered) return Theme.accentHover;
                return Theme.accent;
            }
            if (control._destructive) {
                if (control.down) return Theme.alpha(Theme.destructive, 0.32);
                if (control.hovered) return Theme.destructiveSoft;
                return "transparent";
            }
            if (control._accentGhost) {
                if (control.down) return Theme.accentSoft;
                if (control.hovered) return Theme.accentFaint;
                return "transparent";
            }
            if (control._ghost)
                return control.down ? Theme.pressed : control.hovered ? Theme.hover : "transparent";
            if (control.down) return Theme.pressed;
            if (control.hovered) return Theme.hover;
            return Theme.raised;
        }
        border.width: (control._ghost || control._primary || control._destructive || control._accentGhost)
                      ? 0 : 1
        border.color: Theme.border
        Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    }

    contentItem: RowLayout {
        id: contentRow
        spacing: 7
        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

        AppIcon {
            visible: control.iconName.length > 0
            name: control.iconName
            size: control.iconSize
            color: control._primary ? Theme.textOnAccent
                                    : control._destructive ? Theme.destructive
                                                           : control._accentGhost ? Theme.accent
                                                                                  : Theme.textSecondary
            Layout.alignment: Qt.AlignVCenter
        }

        Text {
            text: control.text
            font.family: Theme.fontFamily
            font.pixelSize: control.compact ? Theme.fontSmall : Theme.fontBody
            font.weight: control._primary ? Theme.weightMedium : Theme.weightRegular
            color: control._primary ? Theme.textOnAccent
                                    : control._destructive ? Theme.destructive
                                                           : control._accentGhost ? Theme.accent
                                                                                  : Theme.text
            verticalAlignment: Text.AlignVCenter
            Layout.alignment: Qt.AlignVCenter
            elide: Text.ElideRight
        }
    }
}
