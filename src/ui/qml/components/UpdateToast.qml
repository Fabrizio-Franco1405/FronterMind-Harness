import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: toast
    property bool dismissed: false
    visible: updateVM.updateAvailable && !dismissed
    width: 320
    height: 76
    radius: 10
    color: theme.bgSidebar
    border.color: theme.accentColor
    border.width: 1
    z: 999

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        Rectangle {
            width: 4
            Layout.fillHeight: true
            radius: 2
            color: theme.accentColor
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                text: i18n.t.updateAvailable
                color: theme.textPrimary
                font.family: theme.fontFamily
                font.pixelSize: 13
                font.bold: true
            }

            Text {
                text: "FronterMind v" + updateVM.latestVersion + " " + i18n.t.updateToastBody
                color: theme.textSecondary
                font.family: theme.fontFamily
                font.pixelSize: 11
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }

        Button {
            text: i18n.t.updateViewBtn
            implicitHeight: 28
            onClicked: updateVM.openUpdatePage()
            background: Rectangle {
                radius: 6
                color: parent.hovered ? "#b4befe" : theme.accentColor
            }
            contentItem: Text {
                text: parent.text
                color: "#11111b"
                font.family: theme.fontFamily
                font.pixelSize: 11
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        Button {
            text: "×"
            implicitWidth: 24
            implicitHeight: 24
            onClicked: toast.dismissed = true
            background: Rectangle {
                radius: 6
                color: parent.hovered ? theme.bgSurface : "transparent"
            }
            contentItem: Text {
                text: parent.text
                color: theme.textSecondary
                font.pixelSize: 15
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}
