import ModernNotes 1.0
// Vector icon renderer built on Qt Quick Shapes. Keeping the paths in QML means
// icons automatically follow the Graphite theme instead of shipping two SVG
// colour variants.
import QtQuick
import QtQuick.Shapes

Item {
    id: root

    property string name: "note"
    property color color: Theme.text
    property real size: 18
    property real strokeWidth: 1.7
    property bool filled: false

    width: size
    height: size
    implicitWidth: size
    implicitHeight: size
    opacity: enabled ? 1.0 : 0.45

    readonly property real _scale: size / 24.0

    function pathFor(name) {
        switch (name) {
        case "note":
        case "all":
            return "M6.5 3.5h7.5l3.5 3.5v13.5H6.5z M14 3.5V7.5h3.5 M9 11h5.5 M9 14.5h5.5 M9 18h3.5";
        case "plus":
            return "M12 5v14 M5 12h14";
        case "search":
            return "M10.5 4a6.5 6.5 0 1 0 0.01 0z M15.2 15.2L20 20";
        case "star":
            return "M12 3.6l2.55 5.17 5.7.83-4.13 4.02.98 5.68L12 16.62l-5.1 2.68.98-5.68L3.75 9.6l5.7-.83z";
        case "clock":
            return "M12 3.5a8.5 8.5 0 1 0 0.01 0z M12 7.2v5.2l3.5 2.1";
        case "archive":
            return "M3.5 7h17v4h-17z M5.5 11v9.5h13V11 M9 15h6";
        case "trash":
            return "M4 7h16 M9 7V4h6v3 M6 7l1.1 13h9.8L18 7 M10 11v5.5 M14 11v5.5";
        case "folder":
            return "M3.5 6.5h6l2 2h9v11h-17z";
        case "settings":
            return "M4 7h9 M17 7h3 M4 12h3 M11 12h9 M4 17h9 M17 17h3";
        case "sun":
            return "M12 8.2a3.8 3.8 0 1 0 0.01 0z M12 2.5v2 M12 19.5v2 M4.5 12h-2 M21.5 12h-2 M6.2 6.2L4.8 4.8 M19.2 19.2l-1.4-1.4 M17.8 6.2l1.4-1.4 M4.8 19.2l1.4-1.4";
        case "moon":
            return "M20 14.2A8.5 8.5 0 0 1 9.8 4a8.5 8.5 0 1 0 10.2 10.2z";
        case "chevron-left":
            return "M15 4.5L7.5 12l7.5 7.5";
        case "chevron-right":
            return "M9 4.5l7.5 7.5L9 19.5";
        case "chevron-down":
            return "M5.5 9l6.5 6.5L18.5 9";
        case "close":
            return "M6 6l12 12 M18 6L6 18";
        case "check":
            return "M4.5 12.5l5 5L19.5 7";
        case "undo":
            return "M9 6.5L4 11.5l5 5 M4 11.5h9.5a5.5 5.5 0 0 1 5.5 5.5";
        case "redo":
            return "M15 6.5l5 5-5 5 M20 11.5h-9.5A5.5 5.5 0 0 0 5 17";
        case "import":
            return "M12 3v11 M7.8 10.2L12 14.4l4.2-4.2 M4 20h16";
        case "export":
            return "M12 14.5V3 M7.8 7.2L12 3l4.2 4.2 M4 20h16";
        case "database":
            return "M4 6c0-1.7 3.6-3 8-3s8 1.3 8 3-3.6 3-8 3-8-1.3-8-3z M4 6v12c0 1.7 3.6 3 8 3s8-1.3 8-3V6 M4 12c0 1.7 3.6 3 8 3s8-1.3 8-3";
        case "grid":
            return "M4 4h7v7H4z M13 4h7v7h-7z M4 13h7v7H4z M13 13h7v7h-7z";
        case "list":
            return "M4 6h16 M4 12h16 M4 18h16";
        case "align-right":
            return "M4 6h16 M8 10h12 M4 14h16 M8 18h12";
        case "align-center":
            return "M4 6h16 M6.5 10h11 M4 14h16 M6.5 18h11";
        case "align-left":
            return "M4 6h16 M4 10h12 M4 14h16 M4 18h12";
        case "align-justify":
            return "M4 6h16 M4 10h16 M4 14h16 M4 18h16";
        case "palette":
            return "M12 3a9 9 0 1 0 0 18c1.5 0 2.1-.8 2.1-1.8 0-1.1-.8-1.6-.8-2.6 0-.9.8-1.7 1.9-1.7h1.6A4.2 4.2 0 0 0 21 10.7C21 6.4 17 3 12 3z";
        case "restore":
            return "M4.5 12a7.5 7.5 0 1 0 2.2-5.3 M4.5 4.5v4.8h4.8 M12 8v4.3l3 1.8";
        case "hamburger":
            return "M4 7h16 M4 12h16 M4 17h16";
        case "info":
            return "M12 3.5a8.5 8.5 0 1 0 0.01 0z M12 10.5v6 M12 7.2v.1";
        case "text":
            return "M5 5h14 M12 5v14 M8.5 19h7";
        case "highlight":
            return "M5 15.5L14.5 6l3.5 3.5L8.5 19H5z M4 21h16";
        default:
            return "";
        }
    }

    Shape {
        width: 24
        height: 24
        scale: root._scale
        transformOrigin: Item.Center
        anchors.centerIn: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: root.filled ? "transparent" : root.color
            strokeWidth: root.strokeWidth
            fillColor: root.filled ? root.color : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: root.pathFor(root.name) }
        }
    }

    // Filled dots for the overflow menu.
    Shape {
        width: 24
        height: 24
        scale: root._scale
        transformOrigin: Item.Center
        anchors.centerIn: parent
        visible: root.name === "more"
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "transparent"
            fillColor: root.color
            PathAngleArc { centerX: 12; centerY: 5.4; radiusX: 1.5; radiusY: 1.5; startAngle: 0; sweepAngle: 360 }
        }
        ShapePath {
            strokeColor: "transparent"
            fillColor: root.color
            PathAngleArc { centerX: 12; centerY: 12; radiusX: 1.5; radiusY: 1.5; startAngle: 0; sweepAngle: 360 }
        }
        ShapePath {
            strokeColor: "transparent"
            fillColor: root.color
            PathAngleArc { centerX: 12; centerY: 18.6; radiusX: 1.5; radiusY: 1.5; startAngle: 0; sweepAngle: 360 }
        }
    }

    // Filled knobs for the settings (sliders) icon.
    Shape {
        width: 24
        height: 24
        scale: root._scale
        transformOrigin: Item.Center
        anchors.centerIn: parent
        visible: root.name === "settings"
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: Theme.card
            fillColor: root.color
            PathAngleArc { centerX: 15; centerY: 7; radiusX: 1.9; radiusY: 1.9; startAngle: 0; sweepAngle: 360 }
        }
        ShapePath {
            strokeColor: Theme.card
            fillColor: root.color
            PathAngleArc { centerX: 9; centerY: 12; radiusX: 1.9; radiusY: 1.9; startAngle: 0; sweepAngle: 360 }
        }
        ShapePath {
            strokeColor: Theme.card
            fillColor: root.color
            PathAngleArc { centerX: 15; centerY: 17; radiusX: 1.9; radiusY: 1.9; startAngle: 0; sweepAngle: 360 }
        }
    }
}
