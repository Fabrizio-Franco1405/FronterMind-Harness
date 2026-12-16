import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    Layout.preferredWidth: 230
    Layout.fillHeight: true
    color: theme.bgSidebar

    property int currentIndex: 0

    Rectangle {
        width: 1
        height: parent.height
        color: theme.borderColor
        anchors.right: parent.right
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: 16
            spacing: 12

            Rectangle {
                width: 36; height: 36; radius: 9
                color: "#11111b"
                border.color: theme.accentColor
                border.width: 1
                clip: true

                Image {
                    anchors.fill: parent
                    anchors.margins: 3
                    sourceSize: Qt.size(64, 64)
                    source: "qrc:/assets/logo.svg"
                    fillMode: Image.PreserveAspectCrop
                    smooth: true
                }
            }

            ColumnLayout {
                spacing: 1
                Text {
                    text: "FronterMind"
                    color: theme.textPrimary
                    font.family: theme.fontFamily
                    font.pixelSize: 16
                    font.bold: true
                }
                Text {
                    text: "LOCAL AI HARNESS"
                    color: theme.textSecondary
                    font.family: theme.monoFontFamily
                    font.pixelSize: 9
                    font.letterSpacing: 1.2
                }
            }
        }

        Text {
            text: i18n.t.workspace
            color: theme.textSecondary
            font.family: theme.monoFontFamily
            font.pixelSize: 10
            font.bold: true
            Layout.leftMargin: 6
            Layout.bottomMargin: 4
        }

        NavButton {
            text: i18n.t.navChat
            iconName: "comment"
            isActive: root.currentIndex === 0
            onClicked: root.currentIndex = 0
        }

        NavButton {
            text: i18n.t.navModels
            iconName: "settings"
            isActive: root.currentIndex === 1
            onClicked: root.currentIndex = 1
        }

        NavButton {
            text: i18n.t.navHub
            iconName: "download"
            isActive: root.currentIndex === 2
            onClicked: root.currentIndex = 2
        }

        NavButton {
            text: i18n.t.navTools
            iconName: "tool"
            isActive: root.currentIndex === 3
            onClicked: root.currentIndex = 3
        }

        NavButton {
            text: i18n.t.navAppearance
            iconName: "paint-palette"
            isActive: root.currentIndex === 4
            onClicked: root.currentIndex = 4
        }

        Item { Layout.fillHeight: true }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 54
            radius: 10
            color: theme.bgBase
            border.color: engineVM.isLoadingModel
                          ? "#f9e2af"
                          : ((engineVM.processManager.isRunning || !engineVM.isManagedProcess)
                             ? "#a6e3a1"
                             : theme.borderColor)
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 10

                Rectangle {
                    width: 8; height: 8; radius: 4
                    color: engineVM.isLoadingModel
                           ? "#f9e2af"
                           : ((engineVM.processManager.isRunning || !engineVM.isManagedProcess)
                              ? "#a6e3a1"
                              : "#f38ba8")
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        text: engineVM.isLoadingModel
                              ? i18n.t.serverLoading
                              : (!engineVM.isManagedProcess
                                 ? i18n.t.serverExternal
                                 : (engineVM.processManager.isRunning ? i18n.t.serverActive : i18n.t.serverStopped))
                        color: theme.textPrimary
                        font.family: theme.fontFamily
                        font.pixelSize: 12
                        font.bold: true
                    }

                    Text {
                        text: engineVM.currentEngine
                        color: theme.textSecondary
                        font.family: theme.monoFontFamily
                        font.pixelSize: 10
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.topMargin: 4
            spacing: 4

            Text {
                text: "FronterMind v" + updateVM.currentVersion
                color: theme.textSecondary
                font.family: theme.monoFontFamily
                font.pixelSize: 11
                Layout.leftMargin: 4
            }

            Rectangle {
                visible: updateVM.updateAvailable
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                radius: 8
                color: updateMouse.containsMouse ? theme.bgSurface : theme.bgBase
                border.color: theme.accentColor
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 0

                    Text {
                        text: i18n.t.updateAvailable
                        color: theme.accentColor
                        font.family: theme.fontFamily
                        font.pixelSize: 11
                        font.bold: true
                    }
                    Text {
                        text: i18n.t.updateVersionPrefix + updateVM.latestVersion
                        color: theme.textSecondary
                        font.family: theme.monoFontFamily
                        font.pixelSize: 10
                    }
                }

                MouseArea {
                    id: updateMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: updateVM.openUpdatePage()
                }
            }
        }
    }
}
