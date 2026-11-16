// ============================================================================
// ARCHIVO: src/ui/qml/Main.qml
// RESPONSABILIDAD: Ventana raíz con restricción de dimensiones mínimas,
// estructura maestra (Sidebar + StackLayout de Vistas + StatusBar).
// ============================================================================
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"
import "views"

Window {
    id: mainWindow
    visible: true
    title: "FronterMind - Harness"
    color: theme.bgBase

    // --- SECCIÓN 1: DIMENSIONES INICIALES Y TOPE MÍNIMO ESTRICTO ---
    width: 1280
    height: 820
    minimumWidth: 1080
    minimumHeight: 680

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // --- SECCIÓN 2: CUERPO CENTRAL (SIDEBAR + ÁREA DE VISTAS) ---
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Sidebar {
                id: sidebar
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: sidebar.currentIndex

                ChatView {}
                SettingsView {}
                ToolsMcpView {}
                AppearanceView {}
            }
        }

        // --- SECCIÓN 3: BARRA DE TELEMETRÍA INFERIOR ---
        StatusBar {
            Layout.fillWidth: true
        }
    }
}
