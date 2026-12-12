import TeleNote 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property bool compact: false

    signal newNoteRequested()
    signal settingsRequested()
    signal shortcutsRequested()
    signal toggleCompactRequested()
    signal newFolderRequested()
    signal editFolderRequested(int folderId, string name, string color)
    signal deleteFolderRequested(int folderId, string name)
    signal navigated()

    implicitWidth: compact ? Theme.sidebarRailWidth : Theme.sidebarWidth
    color: Theme.sidebar
    border.width: 0

    Behavior on implicitWidth { NumberAnimation { duration: Theme.durationBase; easing.type: Easing.OutCubic } }

    function selectFilter(key) {
        app.setFilter(key, -1);
        root.navigated();
    }

    function selectFolder(folderId) {
        app.setFilter("folder", folderId);
        root.navigated();
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: root.compact ? 10 : 14
        anchors.rightMargin: root.compact ? 10 : 14
        anchors.topMargin: 16
        anchors.bottomMargin: 14
        spacing: 0

        // Brand -----------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Rectangle {
                width: 36
                height: 36
                radius: 11
                color: Theme.accent
                Layout.alignment: Qt.AlignVCenter

                Text {
                    anchors.centerIn: parent
                    text: "T"
                    font.family: Theme.fontFamily
                    font.pixelSize: 19
                    font.weight: Theme.weightBold
                    color: Theme.textOnAccent
                }
            }

            ColumnLayout {
                visible: !root.compact
                spacing: 0
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter

                Text {
                    text: "TeleNote"
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBodyLarge
                    font.weight: Theme.weightSemiBold
                    color: Theme.text
                }

                Text {
                    text: qsTrId("Personal notebook")
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    color: Theme.textFaint
                }
            }

            IconButton {
                visible: !root.compact
                iconName: "chevron-right"
                text: qsTrId("Collapse sidebar")
                buttonSize: 28
                iconSize: 15
                onClicked: root.toggleCompactRequested()
                Layout.alignment: Qt.AlignVCenter
            }
        }

        // Expand button for the rail -------------------------------------
        IconButton {
            visible: root.compact
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 6
            iconName: "chevron-left"
            text: qsTrId("Expand sidebar")
            buttonSize: 28
            iconSize: 15
            onClicked: root.toggleCompactRequested()
        }

        // New note --------------------------------------------------------
        Item { height: 14 }

        ActionButton {
            visible: !root.compact
            Layout.fillWidth: true
            text: qsTrId("New note")
            iconName: "plus"
            variant: "primary"
            implicitHeight: 38
            onClicked: root.newNoteRequested()
        }

        IconButton {
            visible: root.compact
            Layout.alignment: Qt.AlignHCenter
            iconName: "plus"
            text: qsTrId("New note")
            buttonSize: 38
            iconSize: 20
            checked: true
            onClicked: root.newNoteRequested()
        }

        Item { height: 16 }

        // Primary navigation ---------------------------------------------
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            SidebarItem {
                compact: root.compact
                iconName: "all"
                label: qsTrId("All notes")
                count: app.allCount
                active: app.currentFilter === "all"
                onClicked: root.selectFilter("all")
            }

            SidebarItem {
                compact: root.compact
                iconName: "star"
                label: qsTrId("Favorites")
                count: app.favoritesCount
                active: app.currentFilter === "favorites"
                onClicked: root.selectFilter("favorites")
            }

            SidebarItem {
                compact: root.compact
                iconName: "clock"
                label: qsTrId("Recent")
                count: app.recentCount
                active: app.currentFilter === "recent"
                onClicked: root.selectFilter("recent")
            }

            SidebarItem {
                compact: root.compact
                iconName: "archive"
                label: qsTrId("Archived")
                count: app.archivedCount
                active: app.currentFilter === "archived"
                onClicked: root.selectFilter("archived")
            }

            SidebarItem {
                compact: root.compact
                iconName: "trash"
                label: qsTrId("Trash")
                count: app.trashCount
                active: app.currentFilter === "trash"
                onClicked: root.selectFilter("trash")
            }
        }

        Item { height: 18 }

        // Folders ---------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Text {
                visible: !root.compact
                text: qsTrId("Folders")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontCaption
                font.weight: Theme.weightMedium
                color: Theme.textFaint
                Layout.fillWidth: true
            }

            Item {
                visible: root.compact
                Layout.fillWidth: true
            }

            IconButton {
                iconName: "plus"
                text: qsTrId("New folder")
                buttonSize: 26
                iconSize: 14
                onClicked: root.newFolderRequested()
            }
        }

        Item { height: 4 }

        ListView {
            id: folderList
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 2
            model: app.folders
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Item {
                id: folderDelegate

                required property int folderId
                required property string name
                required property string folderColor
                required property int noteCount

                width: folderList.width
                height: 38

                readonly property bool active: app.currentFilter === "folder"
                                               && app.currentFolderId === folderId

                Rectangle {
                    anchors.fill: parent
                    radius: Theme.radiusSmall
                    color: folderDelegate.active
                           ? Theme.accentSoft
                           : folderMouse.containsMouse ? Theme.hover : "transparent"

                    Behavior on color { ColorAnimation { duration: Theme.durationFast } }

                    Rectangle {
                        visible: folderDelegate.active
                        width: 3
                        height: 16
                        radius: 2
                        color: "" + folderDelegate.folderColor
                        anchors.right: parent.right
                        anchors.rightMargin: 3
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.rightMargin: 8
                    anchors.leftMargin: 6
                    spacing: 9
                    layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight
                    visible: !root.compact

                    Rectangle {
                        width: 9
                        height: 9
                        radius: 5
                        color: folderDelegate.folderColor
                        Layout.alignment: Qt.AlignVCenter
                    }

                    Text {
                        text: folderDelegate.name
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontBody
                        font.weight: folderDelegate.active ? Theme.weightMedium : Theme.weightRegular
                        color: folderDelegate.active ? Theme.text : Theme.textSecondary
                        elide: Text.ElideMiddle
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                    }

                    Text {
                        text: localization.integer(folderDelegate.noteCount)
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textFaint
                        Layout.alignment: Qt.AlignVCenter
                    }

                    IconButton {
                        id: menuButton
                        visible: folderMouse.containsMouse || folderMenu.visible
                        iconName: "more"
                        text: qsTrId("Folder options")
                        buttonSize: 24
                        iconSize: 14
                        Layout.alignment: Qt.AlignVCenter
                        onClicked: folderMenu.popup(menuButton)
                    }
                }

                AppIcon {
                    visible: root.compact
                    anchors.centerIn: parent
                    name: "folder"
                    size: 19
                    color: folderDelegate.active ? Theme.accent : ("" + folderDelegate.folderColor)
                }

                MouseArea {
                    id: folderMouse
                    anchors.fill: parent
                    z: -1
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: Qt.PointingHandCursor
                    onClicked: function(mouse) {
                        if (mouse.button === Qt.RightButton)
                            folderMenu.popup();
                        else
                            root.selectFolder(folderDelegate.folderId);
                    }
                }

                ThemedMenu {
                    id: folderMenu

                    StyledMenuItem {
                        text: qsTrId("Rename and recolor")
                        iconName: "settings"
                        onTriggered: root.editFolderRequested(folderDelegate.folderId,
                                                              folderDelegate.name,
                                                              folderDelegate.folderColor)
                    }

                    StyledMenuItem {
                        text: qsTrId("Delete folder")
                        iconName: "trash"
                        destructive: true
                        onTriggered: root.deleteFolderRequested(folderDelegate.folderId,
                                                                folderDelegate.name)
                    }
                }
            }

            // Empty folder hint
            footer: Text {
                visible: folderList.count === 0 && !root.compact
                width: folderList.width
                topPadding: 8
                bottomPadding: 12
                text: qsTrId("No folders yet")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontCaption
                color: Theme.textFaint
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }

        // Footer ----------------------------------------------------------
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.divider
            Layout.bottomMargin: 10
        }

        SidebarItem {
            compact: root.compact
            iconName: "settings"
            label: qsTrId("Settings")
            active: false
            onClicked: root.settingsRequested()
        }

        SidebarItem {
            compact: root.compact
            iconName: "info"
            label: qsTrId("Shortcuts")
            active: false
            onClicked: root.shortcutsRequested()
        }

        SidebarItem {
            compact: root.compact
            iconName: settings.darkTheme ? "moon" : "sun"
            label: settings.darkTheme ? qsTrId("Light mode") : qsTrId("Dark mode")
            active: false
            onClicked: settings.darkTheme = !settings.darkTheme
        }

        Text {
            visible: !root.compact
            Layout.fillWidth: true
            Layout.topMargin: 8
            text: qsTrId("Version %1").arg(app.appVersion)
            font.family: Theme.fontFamily
            font.pixelSize: 10
            color: Theme.textFaint
            horizontalAlignment: Text.AlignHCenter
        }
    }
}
