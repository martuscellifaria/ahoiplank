import QtQuick
import QtQuick.Layouts

Window {
    id: picker_win
    width: theme.screen_width
    height: theme.screen_height
    flags: Qt.FramelessWindowHint
    color: "transparent"
    title: "Theme picker"
    visible: false

    readonly property int previewIndex: {
        if (!picker)
            return -1;
        const name = picker.previewedTheme;
        if (name.length === 0)
            return -1;
        for (let i = 0; i < picker.count; ++i) {
            if (picker.name_at(i) === name)
                return i;
        }
        return -1;
    }

    readonly property string previewedBg: previewIndex >= 0 ? picker.bg_at(previewIndex) : theme.bg
    readonly property string previewedBgInput: previewIndex >= 0 ? picker.bg_input_at(previewIndex) : theme.bg_input
    readonly property string previewedFg: previewIndex >= 0 ? picker.fg_at(previewIndex) : theme.fg
    readonly property string previewedFgDim: previewIndex >= 0 ? picker.fg_dim_at(previewIndex) : theme.fg_dim
    readonly property string previewedBorder: previewIndex >= 0 ? picker.border_at(previewIndex) : theme.border
    readonly property string previewedSelection: previewIndex >= 0 ? picker.selection_at(previewIndex) : theme.selection
    readonly property string previewedAccent: previewIndex >= 0 ? picker.accent_at(previewIndex) : theme.accent

    function previewIndexAt(row) {
        if (!picker || row < 0 || row >= picker.count) {
            return;
        }
        picker.hover_row(row);
    }

    function selectDefaultRow() {
        if (!picker || picker.count <= 0) {
            list.currentIndex = -1;
            if (picker) {
                picker.unhover_row();
            }
            return;
        }

        let target = 0;
        for (let i = 0; i < picker.count; ++i) {
            if (picker.is_current_at(i)) {
                target = i;
                break;
            }
        }

        list.currentIndex = target;
        list.positionViewAtIndex(target, ListView.Contain);
        previewIndexAt(target);
    }

    Rectangle {
        anchors.fill: parent
        radius: theme.radius_window
        color: picker_win.previewedBg
        border.color: picker_win.previewedBorder
        border.width: theme.border_width

        Item {
            id: layout
            anchors.fill: parent
            anchors.margins: theme.layout_margin

            ColumnLayout {
                spacing: theme.layout_spacing
                anchors.fill: parent

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: searchInput.implicitHeight + 2 * theme.search_padding
                    radius: theme.radius_item
                    color: picker_win.previewedBgInput
                    border.color: picker_win.previewedBorder
                    border.width: theme.border_width

                    TextInput {
                        id: searchInput
                        anchors.fill: parent
                        anchors.margins: theme.search_padding
                        verticalAlignment: TextInput.AlignVCenter
                        color: picker_win.previewedFgDim
                        font.family: theme.font_family
                        font.pixelSize: theme.font_size_search
                        font.bold: theme.font_bold
                        clip: true
                        selectByMouse: true
                        onTextChanged: {
                            if (picker) {
                                picker.set_search_text(text);
                            }
                            selectDefaultRow();
                        }

                        Text {
                            anchors.fill: parent
                            verticalAlignment: Text.AlignVCenter
                            text: "Filter themes…"
                            color: picker_win.previewedFgDim
                            opacity: 0.5
                            font: searchInput.font
                            visible: searchInput.text.length === 0
                        }

                        Keys.onEscapePressed: picker_win.visible = false
                        Keys.onDownPressed: {
                            event.accepted = true;
                            if (!picker || picker.count === 0)
                                return;
                            const next = list.currentIndex < 0 ? 0 : Math.min(picker.count - 1, list.currentIndex + 1);
                            list.currentIndex = next;
                            list.positionViewAtIndex(next, ListView.Contain);
                            previewIndexAt(next);
                        }
                        Keys.onUpPressed: {
                            event.accepted = true;
                            if (!picker || picker.count === 0)
                                return;
                            const prev = list.currentIndex < 0 ? picker.count - 1 : Math.max(0, list.currentIndex - 1);
                            list.currentIndex = prev;
                            list.positionViewAtIndex(prev, ListView.Contain);
                            previewIndexAt(prev);
                        }
                        Keys.onReturnPressed: {
                            event.accepted = true;
                            if (!picker || list.currentIndex < 0)
                                return;
                            picker.apply_row(list.currentIndex);
                        }
                        Keys.onEnterPressed: {
                            event.accepted = true;
                            if (!picker || list.currentIndex < 0)
                                return;
                            picker.apply_row(list.currentIndex);
                        }
                    }
                }

                ListView {
                    id: list
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: picker ? picker.count : 0
                    currentIndex: -1
                    boundsBehavior: Flickable.StopAtBounds
                    highlightFollowsCurrentItem: true
                    highlightMoveDuration: 100

                    delegate: Rectangle {
                        required property int index

                        readonly property string themeName: picker ? picker.name_at(index) : ""
                        readonly property bool isCurrent: picker ? picker.is_current_at(index) : false

                        width: list.width
                        height: theme.item_height
                        radius: theme.radius_item
                        color: ListView.isCurrentItem ? picker_win.previewedSelection : "transparent"

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: theme.item_padding
                            anchors.verticalCenter: parent.verticalCenter
                            text: themeName
                            color: picker_win.previewedFg
                            font.family: theme.font_family
                            font.pixelSize: theme.font_size_title
                            font.bold: theme.font_bold
                        }

                        Text {
                            anchors.right: parent.right
                            anchors.rightMargin: theme.item_padding
                            anchors.verticalCenter: parent.verticalCenter
                            text: isCurrent ? "current" : ""
                            visible: isCurrent
                            color: picker_win.previewedFgDim
                            font.family: theme.font_family
                            font.pixelSize: theme.font_size_comment
                            font.bold: theme.font_bold
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                list.currentIndex = index;
                                previewIndexAt(index);
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: theme.item_height
                    radius: theme.radius_item
                    color: picker_win.previewedBgInput
                    border.color: picker_win.previewedBorder
                    border.width: theme.border_width

                    Text {
                        anchors.centerIn: parent
                        text: picker ? (picker.previewedTheme.length > 0 ? "Previewing: " + picker.previewedTheme + ". Enter to apply." : "No themes selected.") : "no picker"
                        color: picker_win.previewedFgDim
                        font.family: theme.font_family
                        font.pixelSize: theme.font_size_comment
                        font.bold: theme.font_bold
                    }
                }
            }
        }
    }

    Shortcut {
        sequence: "Esc"
        onActivated: picker_win.visible = false
    }

    Connections {
        target: picker
        function onApplyFailed(reason) {
            console.warn("theme picker:", reason);
        }
        function onThemeApplied(name) {
            picker_win.visible = false;
        }
        function onChanged() {
            if (picker) {
                const prevIndex = list.currentIndex;
                list.model = 0;
                list.model = picker.count;
                if (prevIndex >= 0 && prevIndex < picker.count) {
                    list.currentIndex = prevIndex;
                } else {
                    selectDefaultRow();
                }
            }
        }
    }

    onVisibleChanged: {
        if (visible) {
            searchInput.forceActiveFocus();
            selectDefaultRow();
        }
    }
}
