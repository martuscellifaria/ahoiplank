import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs

Window {
    id: picker_win
    width: theme.screen_width
    height: theme.screen_height
    flags: Qt.FramelessWindowHint
    color: "transparent"
    title: "Color picker"
    visible: false

    readonly property bool bar_on_top: theme.status_bar_position !== "bottom"

    // Resolve a palette color through the picker object.
    // While a row is hovered, its key already reports the previewed value
    // (the picker's set_color replaces the row value in place), so all
    // binding below is straightforward.
    function c(key, fallback) {
        if (!picker) {
            return fallback;
        }
        const v = picker.color_for(key);
        return v && v.length > 0 ? v : fallback;
    }

    readonly property string c_bg: c("bg", theme.bg)
    readonly property string c_bg_input: c("bg_input", theme.bg_input)
    readonly property string c_fg: c("fg", theme.fg)
    readonly property string c_fg_dim: c("fg_dim", theme.fg_dim)
    readonly property string c_border: c("border", theme.border)
    readonly property string c_selection: c("selection", theme.selection)
    readonly property string c_accent: c("accent", theme.accent)
    readonly property string c_sbar_bg: c("status_bar_bg", theme.status_bar_bg)
    readonly property string c_sbar_fg: c("status_bar_fg", theme.status_bar_fg)
    readonly property string c_sbar_pill: c("status_bar_pill", theme.status_bar_pill)

    Rectangle {
        anchors.fill: parent
        radius: theme.radius_window
        color: picker_win.c_bg
        border.color: picker_win.c_border
        border.width: theme.border_width

        Item {
            id: layout
            anchors.fill: parent
            anchors.margins: theme.layout_margin

            StatusBar {
                id: picker_bar
                visible: theme.status_bar_visible
                barStyle: theme.status_bar_style || "tmux"
                mode: "standard"
                modes: ["standard"]
                background: picker_win.c_sbar_bg
                foreground: picker_win.c_sbar_fg
                accent: picker_win.c_sbar_pill
                accentText: picker_win.c_bg
                barHeight: theme.status_bar_height
                radius: theme.radius_item
                pillPadding: theme.status_bar_pill_padding
                fontFamily: theme.font_family
                fontSize: theme.font_size_comment
                fontBold: theme.font_bold
                x: 0
                width: layout.width
                y: picker_win.bar_on_top ? 0 : layout.height - height
            }

            ColumnLayout {
                spacing: theme.layout_spacing
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: picker_bar.visible ? picker_bar.bottom : parent.top
                anchors.bottom: parent.bottom
                anchors.topMargin: picker_bar.visible ? theme.status_bar_gap : 0

                // --- search ---
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: searchInput.implicitHeight + 2 * theme.search_padding
                    radius: theme.radius_item
                    color: picker_win.c_bg_input
                    border.color: picker_win.c_border
                    border.width: theme.border_width

                    TextInput {
                        id: searchInput
                        anchors.fill: parent
                        anchors.margins: theme.search_padding
                        verticalAlignment: TextInput.AlignVCenter
                        color: picker_win.c_fg_dim
                        font.family: theme.font_family
                        font.pixelSize: theme.font_size_search
                        font.bold: theme.font_bold
                        clip: true
                        selectByMouse: true
                        onTextChanged: if (picker)
                            picker.set_search_text(text)

                        Text {
                            anchors.fill: parent
                            verticalAlignment: Text.AlignVCenter
                            text: "Filter colors…"
                            color: picker_win.c_fg_dim
                            opacity: 0.5
                            font: searchInput.font
                            visible: searchInput.text.length === 0
                        }

                        Keys.onEscapePressed: picker_win.visible = false
                    }
                }

                // --- rows ---
                ListView {
                    id: list
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: picker ? picker.count : 0
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Rectangle {
                        required property int index

                        readonly property string colorKey: picker ? picker.key_at(index) : ""
                        readonly property string colorValue: picker ? picker.value_at(index) : ""
                        readonly property bool rowDirty: picker ? picker.dirty_at(index) : false
                        readonly property bool rowHovered: picker ? picker.hovered_at(index) : false

                        width: list.width
                        height: theme.item_height
                        radius: theme.radius_item
                        color: rowHovered ? picker_win.c_selection : "transparent"

                        Rectangle {
                            id: swatch
                            anchors.left: parent.left
                            anchors.leftMargin: theme.item_padding
                            anchors.verticalCenter: parent.verticalCenter
                            width: theme.icon_size
                            height: theme.icon_size
                            radius: theme.radius_item
                            color: colorValue
                            border.color: picker_win.c_border
                            border.width: theme.border_width
                        }

                        Text {
                            anchors.left: swatch.right
                            anchors.leftMargin: theme.icon_spacing
                            anchors.verticalCenter: parent.verticalCenter
                            text: colorKey
                            color: picker_win.c_fg
                            font.family: theme.font_family
                            font.pixelSize: theme.font_size_title
                            font.bold: theme.font_bold
                        }

                        Text {
                            anchors.right: resetHint.left
                            anchors.rightMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            text: colorValue
                            color: rowDirty ? picker_win.c_accent : picker_win.c_fg_dim
                            font.family: theme.font_family
                            font.pixelSize: theme.font_size_comment
                            font.bold: theme.font_bold
                        }

                        Text {
                            id: resetHint
                            anchors.right: parent.right
                            anchors.rightMargin: theme.item_padding
                            anchors.verticalCenter: parent.verticalCenter
                            text: rowDirty ? "revert" : ""
                            visible: rowDirty
                            color: picker_win.c_fg_dim
                            font.family: theme.font_family
                            font.pixelSize: theme.font_size_comment
                            font.bold: theme.font_bold
                        }

                        HoverHandler {
                            onHoveredChanged: {
                                if (!picker) {
                                    return;
                                }
                                if (hovered) {
                                    picker.hover_row(index);
                                } else {
                                    picker.unhover_row();
                                }
                            }
                        }

                        TapHandler {
                            onTapped: {
                                if (!picker) {
                                    return;
                                }
                                colorDialog.targetRow = index;
                                colorDialog.initialColor = colorValue;
                                colorDialog.open();
                            }
                        }

                        TapHandler {
                            acceptedButtons: Qt.RightButton
                            onTapped: if (picker)
                                picker.reset_row(index)
                        }
                    }

                    HoverHandler {
                        onHoveredChanged: if (!hovered && picker)
                            picker.unhover_row()
                    }
                }

                // --- save bar ---
                RowLayout {
                    Layout.fillWidth: true
                    spacing: theme.layout_spacing

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: theme.item_height
                        radius: theme.radius_item
                        color: picker_win.c_bg_input
                        border.color: picker_win.c_border
                        border.width: theme.border_width

                        Text {
                            anchors.centerIn: parent
                            text: "Hover to preview · click to edit · right-click to revert"
                            color: picker_win.c_fg_dim
                            font.family: theme.font_family
                            font.pixelSize: theme.font_size_comment
                            font.bold: theme.font_bold
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: 120
                        Layout.preferredHeight: theme.item_height
                        radius: theme.radius_item
                        color: picker_win.c_sbar_pill
                        border.color: picker_win.c_border
                        border.width: theme.border_width

                        Text {
                            anchors.centerIn: parent
                            text: "Save"
                            color: picker_win.c_bg
                            font.family: theme.font_family
                            font.pixelSize: theme.font_size_title
                            font.bold: theme.font_bold
                        }

                        TapHandler {
                            onTapped: if (picker)
                                picker.save()
                        }
                    }
                }
            }
        }
    }

    ColorDialog {
        id: colorDialog
        title: "Pick a color"
        property int targetRow: -1
        property string initialColor: "#ffffffff"
        onAccepted: if (targetRow >= 0 && picker)
            picker.set_color(targetRow, color.toString())
    }

    Shortcut {
        sequence: "Esc"
        onActivated: picker_win.visible = false
    }

    Connections {
        target: picker
        function onSaveFailed(reason) {
            console.warn("color picker:", reason);
        }
        function onSaved() {
            picker_win.visible = false;
        }
        function onChanged() {
            if (picker) {
                list.model = 0;
                list.model = picker.count;
            }
        }
    }
}
