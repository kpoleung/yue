import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 520
    height: 420
    minimumWidth: 420
    minimumHeight: 360
    visible: true
    title: "Yue"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; onActivated: backend.primaryAction() }

    function stateLabel() {
        if (backend.modelState === "running") return qsTr("Running")
        if (backend.modelState === "loading") return qsTr("Loading")
        if (backend.modelState === "missing") return qsTr("Model files are missing.")
        return qsTr("Stopped")
    }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 28
            spacing: 18

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 8
                radius: Math.min(4, theme.radius)
                color: theme.accent
            }

            Label {
                text: "Yue"
                color: "white"
                font.pixelSize: 32
                font.bold: true
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Hold Left Alt and speak. Let go to type into the focused window.")
                wrapMode: Text.WordWrap
                color: "#d7d7dc"
                font.pixelSize: 16
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: theme.radius
                color: "#17171b"
                border.color: "#2a2a30"
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 8

                    Label {
                        text: qsTr("Model")
                        color: "#9a9aa3"
                        font.pixelSize: 12
                    }
                    Label {
                        text: win.stateLabel()
                        color: theme.accent
                        font.pixelSize: 18
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: backend.detail.length > 0 && backend.modelState !== "missing"
                        text: backend.detail
                        wrapMode: Text.WordWrap
                        color: "#d7d7dc"
                    }
                    Label {
                        text: qsTr("Last transcript")
                        color: "#9a9aa3"
                        font.pixelSize: 12
                    }
                    Label {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        text: backend.lastTranscript.length ? backend.lastTranscript : qsTr("Nothing yet")
                        wrapMode: Text.WordWrap
                        color: "white"
                        font.pixelSize: 16
                    }
                }
            }

            Button {
                Layout.alignment: Qt.AlignLeft
                text: backend.modelState === "running" || backend.modelState === "loading"
                      ? qsTr("Unload model") : qsTr("Load model")
                Material.roundedScale: theme.radius
                onClicked: backend.primaryAction()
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
                Label { text: qsTr("Space — Load or unload the model"); color: "#d7d7dc" }
                Label { text: qsTr("? — Show shortcuts"); color: "#d7d7dc" }
                Label { text: qsTr("Q — Quit"); color: "#d7d7dc" }
                Label { text: qsTr("Left Alt — Speak, then let go"); color: theme.accent }
            }

            MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }
        }
    }
}
