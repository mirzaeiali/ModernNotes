import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: control

    signal backupRequested()
    signal restoreRequested()
    signal shortcutsRequested()

    property string languageQuery: ""

    // The timezone list is expensive to build (it computes an offset label for
    // every zone). Bind it once here instead of reading localization.timeZones
    // repeatedly for the model, the current index and the activation handler.
    readonly property var timeZoneModel: localization.timeZones

    width: Math.min(580, Overlay.overlay ? Overlay.overlay.width - 40 : 520)
    padding: 22
    modal: true
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape
    focus: true

    function indexOfCode(model, value) {
        for (var i = 0; i < model.length; ++i) {
            if (model[i].code === value)
                return i;
        }
        return -1;
    }

    function indexOfId(model, value) {
        for (var i = 0; i < model.length; ++i) {
            if (model[i].id === value)
                return i;
        }
        return -1;
    }

    function indexOfValue(model, value) {
        for (var i = 0; i < model.length; ++i) {
            if (model[i].value === value)
                return i;
        }
        return -1;
    }

    readonly property var languageModel: {
        var all = localization.languages;
        var query = control.languageQuery.trim().toLowerCase();
        if (query.length === 0)
            return all;
        var filtered = [];
        for (var i = 0; i < all.length; ++i) {
            var item = all[i];
            if (String(item.code).toLowerCase().indexOf(query) >= 0
                    || String(item.nativeName).toLowerCase().indexOf(query) >= 0)
                filtered.push(item);
        }
        return filtered;
    }

    readonly property var firstDayModel: {
        var names = localization.weekdayNames();
        var model = [{ value: -1, label: qsTrId("Regional default") }];
        for (var i = 0; i < names.length; ++i)
            model.push({ value: i + 1, label: names[i] });
        return model;
    }

    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        color: Theme.popover
        radius: Theme.radiusLarge
        border.width: 1
        border.color: Theme.borderStrong
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacingMd
        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

        RowLayout {
            Layout.fillWidth: true
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Text {
                Layout.fillWidth: true
                text: qsTrId("Settings")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontTitle
                font.weight: Theme.weightSemiBold
                color: Theme.text
            }

            IconButton {
                iconName: "close"
                text: qsTrId("Close")
                buttonSize: 30
                onClicked: control.reject()
            }
        }

        ScrollView {
            id: settingsScroll
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(inner.implicitHeight,
                Math.max(220, (Overlay.overlay ? Overlay.overlay.height : 700) - 190))
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

            ColumnLayout {
                id: inner
                width: settingsScroll.availableWidth
                spacing: Theme.spacingMd
                layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                // Language ----------------------------------------------
                SettingsSection {
                    title: qsTrId("Language")

                    AppTextField {
                        Layout.fillWidth: true
                        placeholderText: qsTrId("Search languages…")
                        text: control.languageQuery
                        onTextEdited: control.languageQuery = text
                    }

                    SettingCombo {
                        model: control.languageModel
                        textRole: "label"
                        currentIndex: control.indexOfCode(control.languageModel, localization.language)
                        onActivated: function(index) {
                            var item = control.languageModel[index];
                            if (item)
                                localization.language = item.code;
                            control.languageQuery = "";
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            text: localization.languageName
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontCaption
                            color: Theme.textFaint
                        }

                        Text {
                            text: qsTrId("Coverage: %1").arg(localization.coverageText(localization.language))
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontCaption
                            color: localization.coverageFor(localization.language) >= 99.9
                                   ? Theme.success : Theme.warning
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: localization.language !== "en"
                                 && localization.coverageFor(localization.language) < 99.9
                        text: qsTrId("Missing strings fall back to English. You can help translate ModernNotes on GitHub.")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textFaint
                        wrapMode: Text.WordWrap
                    }
                }

                // Region and numbers ------------------------------------
                SettingsSection {
                    title: qsTrId("Region and numbers")

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("Region")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                    }

                    SettingCombo {
                        model: localization.regions
                        textRole: "label"
                        currentIndex: control.indexOfCode(localization.regions, localization.region)
                        onActivated: function(index) {
                            var item = localization.regions[index];
                            if (item)
                                localization.region = item.code;
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("Numbering system")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                    }

                    SettingCombo {
                        model: localization.numberingSystems
                        textRole: "label"
                        currentIndex: control.indexOfId(localization.numberingSystems, localization.numberingSystem)
                        onActivated: function(index) {
                            var item = localization.numberingSystems[index];
                            if (item)
                                localization.numberingSystem = item.id;
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Text {
                                text: qsTrId("Decimal separator")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSmall
                                color: Theme.textMuted
                            }
                            AppTextField {
                                Layout.fillWidth: true
                                maximumLength: 2
                                text: localization.decimalSeparator
                                onEditingFinished: localization.decimalSeparator = text
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Text {
                                text: qsTrId("Thousands separator")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSmall
                                color: Theme.textMuted
                            }
                            AppTextField {
                                Layout.fillWidth: true
                                maximumLength: 2
                                text: localization.thousandsSeparator
                                onEditingFinished: localization.thousandsSeparator = text
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            text: qsTrId("Group thousands")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontBody
                            color: Theme.text
                        }

                        AppSwitch {
                            Layout.preferredWidth: 50
                            checked: localization.useGrouping
                            onToggled: localization.useGrouping = checked
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Text {
                                text: qsTrId("Currency")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSmall
                                color: Theme.textMuted
                            }
                            AppTextField {
                                Layout.fillWidth: true
                                maximumLength: 3
                                text: localization.currencyCode
                                onEditingFinished: localization.currencyCode = text
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Text {
                                text: qsTrId("Preview")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSmall
                                color: Theme.textMuted
                            }
                            Text {
                                Layout.fillWidth: true
                                text: { localization.revision; return localization.previewNumber(); }
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontBody
                                color: Theme.text
                                elide: Text.ElideRight
                            }
                            Text {
                                Layout.fillWidth: true
                                text: { localization.revision; return localization.previewCurrency(); }
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontCaption
                                color: Theme.textFaint
                                elide: Text.ElideRight
                            }
                        }
                    }
                }

                // Calendar ----------------------------------------------
                SettingsSection {
                    title: qsTrId("Calendar")

                    SettingCombo {
                        model: localization.calendars
                        textRole: "label"
                        currentIndex: control.indexOfId(localization.calendars, localization.calendar)
                        onActivated: function(index) {
                            var item = localization.calendars[index];
                            if (item)
                                localization.calendar = item.id;
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("Dates are formatted with the selected calendar. Stored timestamps are never changed.")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textFaint
                        wrapMode: Text.WordWrap
                    }

                    Text {
                        Layout.fillWidth: true
                        text: { localization.revision; return localization.previewLongDate(); }
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontBodyLarge
                        color: Theme.text
                        wrapMode: Text.WordWrap
                    }

                    Text {
                        Layout.fillWidth: true
                        text: { localization.revision; return localization.monthNames().join(" · "); }
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                    }
                }

                // Date and time -----------------------------------------
                SettingsSection {
                    title: qsTrId("Date and time")

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("Short date")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                    }
                    SettingCombo {
                        model: localization.dateStyles
                        textRole: "label"
                        currentIndex: control.indexOfId(localization.dateStyles, localization.shortDateStyle)
                        onActivated: function(index) {
                            var item = localization.dateStyles[index];
                            if (item)
                                localization.shortDateStyle = item.id;
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("Long date")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                    }
                    SettingCombo {
                        model: localization.dateStyles
                        textRole: "label"
                        currentIndex: control.indexOfId(localization.dateStyles, localization.longDateStyle)
                        onActivated: function(index) {
                            var item = localization.dateStyles[index];
                            if (item)
                                localization.longDateStyle = item.id;
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            text: qsTrId("24-hour time")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontBody
                            color: Theme.text
                        }
                        AppSwitch {
                            Layout.preferredWidth: 50
                            checked: localization.use24HourTime
                            onToggled: localization.use24HourTime = checked
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            Layout.fillWidth: true
                            text: qsTrId("Show seconds")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontBody
                            color: Theme.text
                        }
                        AppSwitch {
                            Layout.preferredWidth: 50
                            checked: localization.showSeconds
                            onToggled: localization.showSeconds = checked
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("First day of week")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                    }
                    SettingCombo {
                        model: control.firstDayModel
                        textRole: "label"
                        currentIndex: control.indexOfValue(control.firstDayModel, localization.firstDayOfWeek)
                        onActivated: function(index) {
                            var item = control.firstDayModel[index];
                            if (item)
                                localization.firstDayOfWeek = item.value;
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("Week numbering")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                    }
                    SettingCombo {
                        model: localization.weekNumberingOptions
                        textRole: "label"
                        currentIndex: control.indexOfId(localization.weekNumberingOptions, localization.weekNumbering)
                        onActivated: function(index) {
                            var item = localization.weekNumberingOptions[index];
                            if (item)
                                localization.weekNumbering = item.id;
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("Time zone")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSmall
                        color: Theme.textMuted
                    }
                    SettingCombo {
                        model: control.timeZoneModel
                        textRole: "label"
                        currentIndex: control.indexOfId(control.timeZoneModel, localization.timeZone)
                        onActivated: function(index) {
                            var item = control.timeZoneModel[index];
                            if (item)
                                localization.timeZone = item.id;
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                text: qsTrId("Short date")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontCaption
                                color: Theme.textFaint
                            }
                            Text {
                                Layout.fillWidth: true
                                text: { localization.revision; return localization.previewShortDate(); }
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontBody
                                color: Theme.text
                                elide: Text.ElideRight
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                text: qsTrId("Time")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontCaption
                                color: Theme.textFaint
                            }
                            Text {
                                Layout.fillWidth: true
                                text: { localization.revision; return localization.previewTime(); }
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontBody
                                color: Theme.text
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: { localization.revision; return localization.previewWeek(); }
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textFaint
                    }
                }

                // Appearance ---------------------------------------------
                SettingsSection {
                    title: qsTrId("Appearance")

                    RowLayout {
                        Layout.fillWidth: true
                        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                        ColumnLayout {
                            spacing: 1
                            Layout.fillWidth: true

                            Text {
                                Layout.fillWidth: true
                                text: qsTrId("Dark mode")
                                horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontBody
                                color: Theme.text
                            }
                            Text {
                                Layout.fillWidth: true
                                text: qsTrId("The graphite theme is the default.")
                                horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontCaption
                                color: Theme.textFaint
                            }
                        }

                        AppSwitch {
                            Layout.alignment: Qt.AlignVCenter
                            Layout.preferredWidth: 50
                            checked: settings.darkTheme
                            onToggled: settings.darkTheme = checked
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.divider }

                    RowLayout {
                        Layout.fillWidth: true
                        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                        ColumnLayout {
                            spacing: 1
                            Layout.fillWidth: true

                            Text {
                                Layout.fillWidth: true
                                text: qsTrId("List view")
                                horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontBody
                                color: Theme.text
                            }
                            Text {
                                Layout.fillWidth: true
                                text: qsTrId("Large cards or a compact list.")
                                horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontCaption
                                color: Theme.textFaint
                            }
                        }

                        RowLayout {
                            spacing: 4

                            IconButton {
                                iconName: "grid"
                                text: qsTrId("Card")
                                buttonSize: 30
                                iconSize: 15
                                checked: settings.listViewMode === 0
                                onClicked: settings.listViewMode = 0
                            }

                            IconButton {
                                iconName: "list"
                                text: qsTrId("Compact")
                                buttonSize: 30
                                iconSize: 15
                                checked: settings.listViewMode === 1
                                onClicked: settings.listViewMode = 1
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.divider }

                    RowLayout {
                        Layout.fillWidth: true
                        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                        ColumnLayout {
                            spacing: 1
                            Layout.fillWidth: true

                            Text {
                                Layout.fillWidth: true
                                text: qsTrId("Autosave")
                                horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontBody
                                color: Theme.text
                            }
                            Text {
                                Layout.fillWidth: true
                                text: qsTrId("Changes are saved while you type.")
                                horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontCaption
                                color: Theme.textFaint
                            }
                        }

                        AppSwitch {
                            Layout.alignment: Qt.AlignVCenter
                            Layout.preferredWidth: 50
                            checked: settings.autosaveEnabled
                            onToggled: settings.autosaveEnabled = checked
                        }
                    }
                }

                // Database -----------------------------------------------
                SettingsSection {
                    title: qsTrId("Database")

                    Text {
                        Layout.fillWidth: true
                        text: app.databasePath
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textSecondary
                        wrapMode: Text.WrapAnywhere
                        maximumLineCount: 2
                        elide: Text.ElideMiddle
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("Size: %1").arg(app.databaseSizeLabel)
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textFaint
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: 2
                        spacing: Theme.spacingSm
                        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                        ActionButton {
                            text: qsTrId("Backup")
                            iconName: "export"
                            compact: true
                            onClicked: control.backupRequested()
                        }

                        ActionButton {
                            text: qsTrId("Restore")
                            iconName: "import"
                            compact: true
                            onClicked: control.restoreRequested()
                        }

                        Item { Layout.fillWidth: true }
                    }
                }

                // About --------------------------------------------------
                SettingsSection {
                    title: qsTrId("About")

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("ModernNotes version %1").arg(app.appVersion)
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontBody
                        color: Theme.text
                    }

                    Text {
                        Layout.fillWidth: true
                        text: qsTrId("Built with Qt 6 and QML. The Vazirmatn font is bundled under the SIL OFL license. All data stays on this device.")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textFaint
                        wrapMode: Text.WordWrap
                        lineHeight: 1.6
                    }

                    ActionButton {
                        Layout.topMargin: 4
                        text: qsTrId("Shortcuts")
                        iconName: "info"
                        compact: true
                        onClicked: control.shortcutsRequested()
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Item { Layout.fillWidth: true }

            ActionButton {
                text: qsTrId("Close")
                variant: "ghost"
                onClicked: control.reject()
            }
        }
    }
}
