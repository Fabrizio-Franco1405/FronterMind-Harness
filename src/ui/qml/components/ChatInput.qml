// ============================================================================
// ARCHIVO: src/ui/qml/components/ChatInput.qml
// VIEWMODEL ASOCIADO: chatVM (ChatViewModel) y engineVM (EngineViewModel)
// ============================================================================
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../components"

Rectangle {
    id: root
    Layout.fillWidth: true
    implicitHeight: mainCol.implicitHeight + 24
    color: theme.bgBase

    Rectangle {
        width: parent.width
        height: 1
        color: theme.borderColor
        anchors.top: parent.top
    }

    ColumnLayout {
        id: mainCol
        anchors.fill: parent
        anchors.margins: 12
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        spacing: 8

        // Chip de archivo adjunto
        Rectangle {
            visible: chatVM.attachedFileName !== ""
            Layout.preferredHeight: 28
            Layout.preferredWidth: attachRow.implicitWidth + 20
            color: theme.bgSidebar
            border.color: theme.accentColor
            border.width: 1
            radius: 6

            RowLayout {
                id: attachRow
                anchors.centerIn: parent
                spacing: 8
                Icon { iconName: "file"; iconColor: theme.accentColor; iconSize: 13 }
                Text {
                    text: chatVM.attachedFileName
                    color: theme.textPrimary
                    font.family: theme.monoFontFamily
                    font.pixelSize: 12
                }
                MouseArea {
                    width: 16; height: 16
                    cursorShape: Qt.PointingHandCursor
                    onClicked: chatVM.clearAttachment()
                    Icon { anchors.centerIn: parent; iconName: "close"; iconColor: "#f38ba8"; iconSize: 11 }
                }
            }
        }

        // Caja de texto principal
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: Math.min(Math.max(50, inputScroll.contentHeight + 20), 160)
            color: theme.bgSidebar
            border.color: engineVM.isLoadingModel
                          ? "#f9e2af"
                          : (messageInput.activeFocus ? theme.accentColor : theme.borderColor)
            border.width: 1
            radius: 12
            opacity: engineVM.isLoadingModel ? 0.75 : 1.0
            Behavior on border.color { ColorAnimation { duration: 120 } }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 10
                spacing: 10

                Rectangle {
                    Layout.preferredWidth: 34
                    Layout.preferredHeight: 34
                    radius: 8
                    color: attachMouse.containsMouse && !engineVM.isLoadingModel ? theme.bgSurface : "transparent"

                    Icon {
                        anchors.centerIn: parent
                        iconName: "attachement"
                        iconColor: theme.textSecondary
                        iconSize: 16
                    }

                    MouseArea {
                        id: attachMouse
                        anchors.fill: parent
                        enabled: !engineVM.isLoadingModel
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: attachDialog.open()
                    }
                }

                ScrollView {
                    id: inputScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true

                    TextArea {
                        id: messageInput
                        enabled: !engineVM.isLoadingModel
                        placeholderText: engineVM.isLoadingModel
                                         ? "Cargando modelo en VRAM, espera un momento..."
                                         : "Escribe un mensaje o pega código... (Enter para enviar, Shift+Enter nueva línea)"
                        placeholderTextColor: engineVM.isLoadingModel ? "#f9e2af" : theme.textSecondary
                        color: theme.textPrimary
                        font.family: theme.fontFamily
                        font.pixelSize: 13
                        wrapMode: TextArea.Wrap
                        verticalAlignment: TextEdit.AlignVCenter
                        background: null
                        selectByMouse: true

                        Keys.onReturnPressed: (event) => {
                            if (event.modifiers & Qt.ShiftModifier) {
                                event.accepted = false
                            } else {
                                event.accepted = true
                                root.submit()
                            }
                        }
                    }
                }

                // Botón Enviar / Stop Generation
                Rectangle {
                    Layout.preferredWidth: 36
                    Layout.preferredHeight: 36
                    radius: 8
                    readonly property bool canSend: !engineVM.isLoadingModel
                                                    && (messageInput.text.trim().length > 0 || chatVM.attachedFileName !== "")
                                                    && !chatVM.isGenerating
                    color: chatVM.isGenerating
                           ? "#f38ba8"
                           : (canSend ? theme.accentColor : theme.bgSurface)
                    border.color: theme.borderColor
                    border.width: (canSend || chatVM.isGenerating) ? 0 : 1
                    Behavior on color { ColorAnimation { duration: 120 } }

                    Rectangle {
                        visible: chatVM.isGenerating
                        anchors.centerIn: parent
                        width: 11; height: 11; radius: 2
                        color: "#11111b"
                    }

                    Icon {
                        visible: !chatVM.isGenerating
                        anchors.centerIn: parent
                        iconName: "send"
                        iconColor: parent.canSend ? "#11111b" : theme.textSecondary
                        iconSize: 15
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: (parent.canSend || chatVM.isGenerating) ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: {
                            if (chatVM.isGenerating) {
                                chatVM.stopGeneration()
                            } else if (parent.canSend) {
                                root.submit()
                            }
                        }
                    }
                }
            }
        }
    }

    function submit() {
        if (chatVM.isGenerating || engineVM.isLoadingModel) return
        const txt = messageInput.text
        if (txt.trim() === "" && chatVM.attachedFileName === "") return
        messageInput.text = ""
        chatVM.sendMessage(txt)
    }

    FileDialog {
        id: attachDialog
        title: "Adjuntar archivo al contexto"
        onAccepted: chatVM.attachFile(selectedFile.toString())
    }
}
