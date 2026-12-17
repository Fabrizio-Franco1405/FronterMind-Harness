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

    width: 1280
    height: 820
    minimumWidth: 1280
    minimumHeight: 680

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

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
                HubView {}
                ToolsMcpView {}
                AppearanceView {}
            }
        }

        StatusBar {
            Layout.fillWidth: true
        }
    }

    UpdateToast {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: 20
        anchors.bottomMargin: 44
    }
}
