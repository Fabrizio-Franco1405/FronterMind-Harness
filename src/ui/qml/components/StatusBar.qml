// ============================================================================
// ARCHIVO: src/ui/qml/components/StatusBar.qml
// VIEWMODEL ASOCIADO: telemetryVM (TelemetryViewModel)
// ============================================================================
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    Layout.fillWidth: true
    Layout.preferredHeight: 32
    color: theme.bgDarkest

    // Línea divisoria superior
    Rectangle {
        width: parent.width
        height: 1
        color: theme.borderColor
        anchors.top: parent.top
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 16

        // --- SECCIÓN 1: MEMORIA DEL PROCESO FRONTERMIND ---
        Rectangle {
            Layout.preferredHeight: 22
            Layout.preferredWidth: appMemRow.implicitWidth + 16
            radius: 5
            color: theme.bgSidebar
            border.color: theme.borderColor
            border.width: 1

            RowLayout {
                id: appMemRow
                anchors.centerIn: parent
                spacing: 6

                Rectangle {
                    width: 6; height: 6; radius: 3
                    color: "#f38ba8"
                }

                Text {
                    text: "App: " + telemetryVM.appMemory
                    color: theme.textPrimary
                    font.family: theme.monoFontFamily
                    font.pixelSize: 11
                }
            }
        }

        Item { Layout.fillWidth: true }

        // --- SECCIÓN 2: TELEMETRÍA GLOBAL DEL SISTEMA (CPU / RAM / VRAM) ---
        RowLayout {
            spacing: 14

            Text {
                text: "CPU: <font color='#a6e3a1'><b>" + telemetryVM.cpuUsage + "</b></font>"
                color: theme.textSecondary
                textFormat: Text.StyledText
                font.family: theme.monoFontFamily
                font.pixelSize: 11
            }

            Text { text: "|"; color: theme.borderColor; font.pixelSize: 11 }

            Text {
                text: "RAM: <font color='#89b4fa'><b>" + telemetryVM.ramUsage + "</b></font>"
                color: theme.textSecondary
                textFormat: Text.StyledText
                font.family: theme.monoFontFamily
                font.pixelSize: 11
            }

            Text { text: "|"; color: theme.borderColor; font.pixelSize: 11 }

            Text {
                text: "VRAM: <font color='#cba6f7'><b>" + telemetryVM.vramUsage + "</b></font>"
                color: theme.textSecondary
                textFormat: Text.StyledText
                font.family: theme.monoFontFamily
                font.pixelSize: 11
            }
        }
    }
}
