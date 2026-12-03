import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 600
    height: 820
    minimumWidth: 480
    minimumHeight: 640
    visible: !startHidden
    title: "CantonWhisper"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool capture: false
    property bool confirmDelete: false
    property string keyNote: ""

    function choose(code) {
        if (backend.setHotkey(code))
            win.keyNote = ""
        else
            win.keyNote = qsTr("Use Left Alt, Ctrl, Caps Lock, or F1–F12.")
    }

    function stateLabel() {
        if (backend.modelState === "running") return qsTr("Running")
        if (backend.modelState === "loading") return qsTr("Loading")
        if (backend.modelState === "missing") return qsTr("Model files are missing.")
        return qsTr("Stopped")
    }

    function whenText(ms) {
        var unused = translator.language
        return new Date(ms).toLocaleString(Qt.locale(), "yyyy-MM-dd hh:mm")
    }

    Shortcut { sequence: "?"; enabled: !win.capture; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; enabled: !win.capture; context: Qt.ApplicationShortcut; onActivated: backend.requestQuit() }
    Shortcut { sequence: "Space"; enabled: !win.capture; context: Qt.ApplicationShortcut; onActivated: backend.primaryAction() }

    onCaptureChanged: if (capture) captureItem.forceActiveFocus()
    onClosing: function(close) {
        if (backend.stayResident) {
            close.accepted = false
            win.hide()
        }
    }

    Item {
        id: captureItem
        focus: win.capture
        Keys.onPressed: function(event) {
            var code = backend.hotkeyFromQt(event.key)
            if (code > 0)
                win.choose(code)
            else
                win.keyNote = qsTr("Use Left Alt, Ctrl, Caps Lock, or F1–F12.")
            win.capture = false
            event.accepted = true
        }
    }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        Flickable {
            id: scroll
            anchors.fill: parent
            contentHeight: page.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: page
                width: scroll.width
                anchors.margins: 0

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 28
                    Layout.rightMargin: 28
                    Layout.topMargin: 28
                    Layout.bottomMargin: 28
                    spacing: 12

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 8
                        radius: Math.min(4, theme.radius)
                        color: theme.accent
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Image {
                            Layout.preferredWidth: 40
                            Layout.preferredHeight: 40
                            source: backend.iconWhite ? "qrc:/icons/hongkong-white.png" : "qrc:/icons/hongkong-black.png"
                            sourceSize.width: 80
                            sourceSize.height: 80
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            mipmap: true
                        }
                        Label {
                            text: "CantonWhisper"
                            color: "white"
                            font.pixelSize: 28
                            font.bold: true
                        }
                    }

                    Label { text: qsTr("Icon"); color: "#9a9aa3"; font.pixelSize: 12 }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 8
                        Button {
                            text: qsTr("Follow the desktop")
                            highlighted: backend.iconStyle === "auto"
                            Material.roundedScale: theme.radius
                            onClicked: backend.setIconStyle("auto")
                        }
                        Button {
                            text: qsTr("White")
                            highlighted: backend.iconStyle === "white"
                            Material.roundedScale: theme.radius
                            onClicked: backend.setIconStyle("white")
                        }
                        Button {
                            text: qsTr("Black")
                            highlighted: backend.iconStyle === "black"
                            Material.roundedScale: theme.radius
                            onClicked: backend.setIconStyle("black")
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("White is for a dark desktop. Black is for a light one. Follow the desktop switches with the Omarchy theme.")
                        wrapMode: Text.WordWrap
                        color: "#9a9aa3"
                        font.pixelSize: 12
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Hong Kong icon from Flaticon")
                        wrapMode: Text.WordWrap
                        color: "#d7d7dc"
                        font.pixelSize: 13
                    }
                    Label {
                        Layout.fillWidth: true
                        text: "https://www.flaticon.com/free-icon/hong-kong_16317220"
                        wrapMode: Text.WrapAnywhere
                        color: theme.accent
                        font.pixelSize: 13
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Hold %1 and speak. Let go to type into the focused window.").arg(backend.hotkeyName)
                        wrapMode: Text.WordWrap
                        color: "#d7d7dc"
                        font.pixelSize: 16
                    }

                    Label { text: qsTr("Recent"); color: "#9a9aa3"; font.pixelSize: 12 }

                    Label {
                        visible: backend.history.length === 0
                        text: qsTr("Nothing yet")
                        color: "white"
                        font.pixelSize: 16
                    }

                    Repeater {
                        model: backend.history
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            implicitHeight: row.implicitHeight + 24
                            radius: theme.radius
                            color: "#17171b"
                            border.color: "#2a2a30"
                            border.width: 1

                            ColumnLayout {
                                id: row
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 10
                                spacing: 4

                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        Layout.fillWidth: true
                                        text: win.whenText(modelData.ms)
                                        color: "#9a9aa3"
                                        font.pixelSize: 12
                                    }
                                    Button {
                                        text: qsTr("Copy")
                                        flat: true
                                        Material.roundedScale: theme.radius
                                        onClicked: backend.copyHistory(index)
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.text
                                    wrapMode: Text.WordWrap
                                    color: "white"
                                    font.pixelSize: 16
                                }
                                Label {
                                    visible: !modelData.hasAudio
                                    text: qsTr("Audio deleted")
                                    color: "#9a9aa3"
                                    font.pixelSize: 12
                                }
                            }
                        }
                    }

                    Label { text: qsTr("Record key"); color: "#9a9aa3"; font.pixelSize: 12 }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Hold this key alone. Another key during the hold cancels it.")
                        wrapMode: Text.WordWrap
                        color: "#d7d7dc"
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 8

                        Repeater {
                            model: [
                                { label: "Left Alt", code: 64 },
                                { label: "Left Ctrl", code: 37 },
                                { label: "Right Ctrl", code: 105 },
                                { label: "Caps Lock", code: 66 }
                            ]
                            delegate: Button {
                                required property var modelData
                                text: modelData.label
                                highlighted: backend.hotkeyCode === modelData.code
                                Material.roundedScale: theme.radius
                                onClicked: win.choose(modelData.code)
                            }
                        }

                        Button {
                            text: qsTr("Press F1–F12")
                            highlighted: win.capture || (backend.hotkeyCode >= 67 && backend.hotkeyCode <= 76) || backend.hotkeyCode === 95 || backend.hotkeyCode === 96
                            Material.roundedScale: theme.radius
                            onClicked: win.capture = true
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Right Alt stays Superwhisper. Shift still switches the input method. Super still opens the menu.")
                        wrapMode: Text.WordWrap
                        color: "#9a9aa3"
                        font.pixelSize: 12
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: win.keyNote.length > 0
                        text: win.keyNote
                        wrapMode: Text.WordWrap
                        color: theme.accent
                    }

                    Label { text: qsTr("Recordings"); color: "#9a9aa3"; font.pixelSize: 12 }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Saved audio")
                        color: "white"
                        font.pixelSize: 16
                    }
                    Label {
                        Layout.fillWidth: true
                        text: backend.cacheDir
                        wrapMode: Text.WrapAnywhere
                        color: "#d7d7dc"
                        font.pixelSize: 13
                    }
                    Label {
                        Layout.fillWidth: true
                        text: {
                            var unused = translator.language
                            return qsTr("%1 MB of %2 MB").arg(Number(backend.cacheUsedMb).toLocaleString(Qt.locale(), "f", 1)).arg(Math.round(limitSlider.value))
                        }
                        color: theme.accent
                        font.pixelSize: 16
                    }
                    Slider {
                        id: limitSlider
                        Layout.fillWidth: true
                        from: 20
                        to: 1000
                        stepSize: 20
                        onPressedChanged: if (!pressed) backend.setCacheLimitMb(Math.round(value))
                        Component.onCompleted: value = backend.cacheLimitMb
                        Connections {
                            target: backend
                            function onChanged() {
                                if (!limitSlider.pressed)
                                    limitSlider.value = backend.cacheLimitMb
                            }
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Audio files are kept in this folder. When they pass the limit, the oldest ones are deleted. The three lines above stay, so you can still copy them.")
                        wrapMode: Text.WordWrap
                        color: "#9a9aa3"
                        font.pixelSize: 12
                    }

                    RowLayout {
                        visible: !win.confirmDelete
                        Button {
                            text: qsTr("Delete recordings")
                            Material.roundedScale: theme.radius
                            onClicked: win.confirmDelete = true
                        }
                    }
                    ColumnLayout {
                        visible: win.confirmDelete
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Delete the saved audio?")
                            wrapMode: Text.WordWrap
                            color: "white"
                        }
                        RowLayout {
                            Button {
                                text: qsTr("Delete")
                                Material.roundedScale: theme.radius
                                onClicked: {
                                    backend.clearRecordings()
                                    win.confirmDelete = false
                                }
                            }
                            Button {
                                text: qsTr("Cancel")
                                Material.roundedScale: theme.radius
                                onClicked: win.confirmDelete = false
                            }
                        }
                    }

                    Label { text: qsTr("Model"); color: "#9a9aa3"; font.pixelSize: 12 }
                    Label { text: win.stateLabel(); color: theme.accent; font.pixelSize: 18 }
                    Label {
                        Layout.fillWidth: true
                        visible: backend.detail.length > 0 && backend.modelState !== "missing"
                        text: backend.detail
                        wrapMode: Text.WordWrap
                        color: "#d7d7dc"
                    }
                    Button {
                        text: backend.modelState === "running" || backend.modelState === "loading"
                              ? qsTr("Unload model") : qsTr("Load model")
                        Material.roundedScale: theme.radius
                        onClicked: backend.primaryAction()
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Close hides this window. The icon stays in the bar.")
                        wrapMode: Text.WordWrap
                        color: "#9a9aa3"
                        font.pixelSize: 12
                    }
                }
            }
        }

        Rectangle {
            anchors.fill: parent
            visible: win.helpVisible
            color: "#cc0e0e10"

            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width - 64
                spacing: 10

                Label { text: qsTr("Shortcuts"); color: "white"; font.pixelSize: 22; font.bold: true }
                Label { Layout.fillWidth: true; wrapMode: Text.WordWrap; text: qsTr("%1 — Speak, then let go").arg(backend.hotkeyName); color: theme.accent }
                Label { Layout.fillWidth: true; wrapMode: Text.WordWrap; text: qsTr("Space — Load or unload the model"); color: "#d7d7dc" }
                Label { text: qsTr("? — Show shortcuts"); color: "#d7d7dc" }
                Label { text: qsTr("Q — Quit"); color: "#d7d7dc" }
                Label { Layout.fillWidth: true; wrapMode: Text.WordWrap; text: qsTr("Close hides this window. The icon stays in the bar."); color: "#d7d7dc" }
            }

            MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }
        }
    }
}
