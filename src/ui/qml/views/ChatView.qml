// ============================================================================
// ARCHIVO: src/ui/qml/views/ChatView.qml
// VIEWMODEL ASOCIADO: chatVM (ChatViewModel) y engineVM (EngineViewModel)
// ============================================================================
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../components"
import FronterMind.Components.MarkdownViewer

Item {
    id: root

    // ========================================================================
    // SECCIÓN 1: DIÁLOGO NATIVO DE SELECCIÓN DE PROYECTO (WORKSPACE)
    // ========================================================================
    FolderDialog {
        id: workspaceDialog
        title: "Seleccionar carpeta del proyecto (Workspace)"
        onAccepted: backend.workspacePath = selectedFolder.toString()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ====================================================================
        // SECCIÓN 2: CABECERA SUPERIOR (TÍTULO, PRESUPUESTO DE TOKENS Y MODELO)
        // ====================================================================
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 72
            color: theme.bgBase

            Rectangle {
                width: parent.width
                height: 1
                color: theme.borderColor
                anchors.bottom: parent.bottom
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 30
                anchors.rightMargin: 30
                spacing: 16

                // --- 2.1: Título de la Vista y Medidor de Contexto (Tokens) ---
                ColumnLayout {
                    spacing: 4
                    Text {
                        text: i18n.t.chatHeader
                        color: theme.textPrimary
                        font.family: theme.fontFamily
                        font.pixelSize: 18
                        font.bold: true
                    }

                    RowLayout {
                        spacing: 10
                        Icon { iconName: "database"; iconColor: theme.accentColor; iconSize: 11 }
                        Text {
                            text: backend.usedTokens + " / " + (backend.maxContext >= 1048576 ? "1M" : (backend.maxContext >= 1024 && backend.maxContext % 1024 === 0 ? (backend.maxContext / 1024) + "K" : backend.maxContext)) + " tokens"
                            color: theme.textSecondary
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                        }
                        Rectangle {
                            width: 60; height: 5; radius: 3
                            color: theme.bgSurface
                            Rectangle {
                                width: Math.min(parent.width, (backend.usedTokens / Math.max(1, backend.maxContext)) * parent.width)
                                height: parent.height
                                radius: 3
                                color: (backend.usedTokens / Math.max(1, backend.maxContext)) > 0.85 ? "#f38ba8" : theme.accentColor
                                Behavior on width { NumberAnimation { duration: 180 } }
                            }
                        }
                    }
                }

                // --- 2.2: Botón Selector de Carpeta de Trabajo (Workspace) ---
                Rectangle {
                    Layout.preferredHeight: 34
                    Layout.preferredWidth: Math.min(320, wsRow.implicitWidth + 24)
                    radius: 8
                    color: wsMouse.containsMouse ? theme.bgSurface : theme.bgSidebar
                    border.color: wsMouse.containsMouse ? theme.accentColor : theme.borderColor
                    border.width: 1

                    RowLayout {
                        id: wsRow
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 8

                        Icon { iconName: "folder-open"; iconColor: theme.accentColor; iconSize: 14 }
                        Text {
                            text: backend.workspacePath
                            color: theme.textPrimary
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                            elide: Text.ElideLeft
                            Layout.fillWidth: true
                        }
                    }

                    MouseArea {
                        id: wsMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: workspaceDialog.open()
                    }
                }

                Item { Layout.fillWidth: true }

                // --- 2.3: Selector Desplegable de Modelo GGUF Activo ---
                Text {
                    text: i18n.t.chatModelLabel
                    color: theme.textSecondary
                    font.family: theme.fontFamily
                    font.pixelSize: 13
                }

                ComboBox {
                    id: modelSelector
                    Layout.preferredWidth: 220
                    Layout.preferredHeight: 36
                    model: backend.localModels
                    textRole: "alias"

                    function syncCurrentModelIndex() {
                        for (var i = 0; i < backend.localModels.length; ++i) {
                            var item = backend.localModels[i]
                            if (backend.currentModel.indexOf(item.alias + " (") === 0) {
                                currentIndex = i
                                return
                            }
                        }
                    }

                    Component.onCompleted: syncCurrentModelIndex()
                    Connections {
                        target: backend
                        function onCurrentModelChanged() { modelSelector.syncCurrentModelIndex() }
                        function onLocalModelsChanged() { modelSelector.syncCurrentModelIndex() }
                    }

                    onActivated: (index) => {
                        var m = backend.localModels[index]
                        backend.loadModel(m.alias, m.path)
                    }
                    contentItem: Text {
                        leftPadding: 12
                        rightPadding: 24
                        text: modelSelector.currentIndex >= 0 ? modelSelector.textAt(modelSelector.currentIndex) : "Seleccionar modelo"
                        color: theme.textPrimary
                        font.family: theme.fontFamily
                        font.pixelSize: 13
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: theme.bgSidebar
                        border.color: modelSelector.hovered ? theme.accentColor : theme.borderColor
                        radius: 8
                    }
                }

                // --- 2.4: Botón para Limpiar Historial de Conversación ---
                Rectangle {
                    id: chatEngineToggleBtn
                    visible: engineVM.isManagedProcess
                    readonly property bool engineActive: engineVM.processManager.isRunning || engineVM.isLoadingModel
                    Layout.preferredWidth: 34
                    Layout.preferredHeight: 34
                    radius: 8
                    color: engineToggleMouse.containsMouse
                           ? (engineActive ? "#3a1e28" : "#1e3a2f")
                           : theme.bgSidebar
                    border.color: engineActive ? "#f38ba8" : "#a6e3a1"
                    border.width: 1

                    Icon {
                        anchors.centerIn: parent
                        iconName: chatEngineToggleBtn.engineActive ? "stop" : "play"
                        iconColor: chatEngineToggleBtn.engineActive ? "#f38ba8" : "#a6e3a1"
                        iconSize: 14
                    }

                    MouseArea {
                        id: engineToggleMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (chatEngineToggleBtn.engineActive) {
                                engineVM.processManager.stopServer()
                            } else if (engineVM.localModels.length > 0) {
                                var chosen = engineVM.localModels[0]
                                for (var i = 0; i < engineVM.localModels.length; ++i) {
                                    var m = engineVM.localModels[i]
                                    if (engineVM.currentModel.startsWith(m.alias + " (")) {
                                        chosen = m
                                        break
                                    }
                                }
                                engineVM.loadModel(chosen.alias, chosen.path)
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 36
                    Layout.preferredHeight: 36
                    radius: 8
                    color: clearMouse.containsMouse ? theme.bgSurface : theme.bgSidebar
                    border.color: clearMouse.containsMouse ? "#f38ba8" : theme.borderColor
                    border.width: 1

                    Icon {
                        anchors.centerIn: parent
                        iconName: "trash"
                        iconColor: "#f38ba8"
                        iconSize: 15
                    }

                    MouseArea {
                        id: clearMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.clearChat()
                    }
                }
            }
        }

        // ====================================================================
        // SECCIÓN 3: CONTENEDOR CENTRAL DEL CHAT (BIENVENIDA + LISTA INCREMENTAL)
        // ====================================================================
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: theme.bgBase

            // --- 3.1: Pantalla de Bienvenida (Visible cuando no hay mensajes) ---
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 14
                visible: messageList.count === 0

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    width: 72; height: 72; radius: 18
                    color: "#11111b"
                    border.color: theme.accentColor
                    border.width: 1
                    clip: true

                    Image {
                        anchors.fill: parent
                        anchors.margins: 4
                        sourceSize: Qt.size(128, 128)
                        source: "qrc:/assets/logo.svg"
                        fillMode: Image.PreserveAspectCrop
                        smooth: true
                    }
                }

                Text {
                    text: i18n.t.chatWelcome
                    color: theme.textPrimary
                    font.family: theme.fontFamily
                    font.pixelSize: 24
                    font.bold: true
                    Layout.alignment: Qt.AlignHCenter
                }

                Text {
                    text: i18n.t.chatActiveProject + backend.workspacePath
                    color: theme.textSecondary
                    font.family: theme.monoFontFamily
                    font.pixelSize: 12
                    Layout.alignment: Qt.AlignHCenter
                }
            }

            // --- 3.2: Lista Dinámica Incremental de Mensajes (Sin Parpadeo) ---
            ListView {
                id: messageList
                anchors.fill: parent
                clip: true
                spacing: 12
                cacheBuffer: 2000
                model: chatVM.messageModel
                visible: count > 0
                topMargin: 28; bottomMargin: 0; leftMargin: 30; rightMargin: 30

                // Footer invisible que garantiza el margen inferior también en auto-scroll
                footer: Item {
                    width: messageList.width
                    height: 32
                }

                // Función auxiliar que baja hasta el final real (incluyendo el footer)
                function scrollToBottom() {
                    if (contentHeight > height) {
                        contentY = originY + contentHeight - height
                    }
                }

                // Control de Auto-Scroll inteligente
                property bool autoScroll: true
                readonly property bool isNearBottom: contentHeight <= height || (contentY + height >= originY + contentHeight - 45)

                onContentYChanged: {
                    if (dragging || flicking) {
                        autoScroll = isNearBottom
                    }
                }
                onMovementEnded: autoScroll = isNearBottom
                onContentHeightChanged: {
                    if (autoScroll) Qt.callLater(scrollToBottom)
                }
                onCountChanged: {
                    if (autoScroll) Qt.callLater(scrollToBottom)
                }

                Connections {
                    target: chatVM
                    function onIsGeneratingChanged() {
                        if (chatVM.isGenerating) {
                            messageList.autoScroll = true
                            Qt.callLater(messageList.scrollToBottom)
                        }
                    }
                }

                ScrollBar.vertical: ScrollBar {
                    id: vScrollBar
                    policy: ScrollBar.AsNeeded
                    onActiveChanged: {
                        if (!active) messageList.autoScroll = messageList.isNearBottom
                    }
                }

                delegate: Item {
                    width: messageList.width - 60
                    height: bubble.height + (actionRow.visible ? 28 : 0)

                    readonly property string msgText: model.messageText
                    readonly property bool isUser: msgText.startsWith("Tú:")
                    readonly property bool isTool: msgText.startsWith("Tool:")
                    readonly property bool isSystem: msgText.startsWith("Sistema:")
                    readonly property bool isThinking: msgText.startsWith("Agente: ") && msgText.endsWith("...")
                    readonly property bool isMarkdown: !isUser && !isSystem && !isThinking && !isTool

                    // --- 3.2.2: Perfil de Avatar ---
                    Rectangle {
                        id: avatar
                        visible: !isTool
                        width: 34; height: 34; radius: 9
                        color: isUser ? theme.userBubbleColor : "#11111b"
                        border.color: isUser ? "transparent" : theme.accentColor
                        border.width: isUser ? 0 : 1
                        clip: true
                        anchors.left: isUser ? undefined : parent.left
                        anchors.right: isUser ? parent.right : undefined
                        anchors.top: parent.top

                        Icon {
                            visible: isUser
                            anchors.centerIn: parent
                            iconName: "user"
                            iconColor: "#11111b"
                            iconSize: 16
                        }

                        Image {
                            visible: !isUser
                            anchors.fill: parent
                            anchors.margins: 2
                            sourceSize: Qt.size(64, 64)
                            source: "qrc:/assets/logo.svg"
                            fillMode: Image.PreserveAspectCrop
                            smooth: true
                        }
                    }

                    // --- 3.2.3: Burbuja ---
                    Rectangle {
                        id: bubble
                        readonly property real maxBubbleWidth: parent.width * 0.85

                        width: (isSystem || isThinking || isTool)
                               ? Math.min(maxBubbleWidth, statusRow.implicitWidth + 28)
                               : (isUser
                                  ? Math.min(parent.width * 0.78, userText.implicitWidth + 28)
                                  : Math.min(maxBubbleWidth, markdownView.implicitWidth + 28))
                        height: (isSystem || isThinking || isTool)
                                ? Math.max(isTool ? 28 : 36, statusText.implicitHeight + (isTool ? 10 : 18))
                                : (isUser ? userText.implicitHeight + 24 : markdownView.implicitHeight + 28)
                        radius: isTool ? 6 : 12

                        anchors.top: parent.top
                        anchors.left: isUser ? undefined : (isTool ? parent.left : avatar.right)
                        anchors.right: isUser ? avatar.left : undefined
                        anchors.leftMargin: isUser ? 0 : (isTool ? 48 : 14)
                        anchors.rightMargin: isUser ? 14 : 0

                        color: isUser
                               ? theme.userBubbleColor
                               : (isTool ? theme.bgSidebar : (isThinking ? theme.bgSidebar : theme.bgSurface))
                        border.color: isUser
                                      ? theme.userBubbleColor
                                      : (isSystem ? "#f38ba8" : theme.borderColor)
                        border.width: isUser ? 0 : 1

                        RowLayout {
                            id: statusRow
                            visible: isSystem || isThinking || isTool
                            x: 12
                            anchors.verticalCenter: parent.verticalCenter
                            width: Math.min(bubble.maxBubbleWidth - 24, statusText.implicitWidth + 26)
                            spacing: 8

                            Rectangle {
                                visible: isTool
                                width: 6; height: 6; radius: 3
                                color: "#a6e3a1"
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Icon {
                                visible: !isTool
                                iconName: isThinking ? "hourglass" : "warning"
                                iconColor: isThinking ? theme.accentColor : "#f38ba8"
                                iconSize: 14
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Text {
                                id: statusText
                                Layout.fillWidth: true
                                text: msgText.replace("Sistema: ", "").replace("Agente: ", "").replace("Tool: ", "")
                                color: isTool ? theme.textSecondary : (isThinking ? theme.textPrimary : "#f38ba8")
                                font.family: isTool ? theme.monoFontFamily : theme.fontFamily
                                font.italic: isThinking
                                font.pixelSize: isTool ? 12 : 13
                                wrapMode: Text.Wrap
                            }
                        }

                        Text {
                            id: userText
                            visible: isUser
                            x: 14; y: 12
                            width: parent.width - 28
                            text: msgText.replace("Tú: ", "")
                            color: "#11111b"
                            font.family: theme.fontFamily
                            font.pixelSize: theme.baseFontSize
                            font.weight: Font.Medium
                            wrapMode: Text.Wrap
                            lineHeight: 1.25
                        }

                        MarkdownView {
                            id: markdownView
                            visible: isMarkdown
                            x: 14; y: 14
                            maxAvailableWidth: bubble.maxBubbleWidth - 28
                            width: bubble.width - 28
                            markdownText: isMarkdown ? msgText.replace("Agente: ", "") : ""
                        }
                    }

                    // --- 3.2.7: Barra de Acciones (Copiar / Regenerar) ---
                    RowLayout {
                        id: actionRow
                        visible: isMarkdown && !chatVM.isGenerating
                        anchors.top: bubble.bottom
                        anchors.topMargin: 4
                        anchors.left: bubble.left
                        spacing: 12

                        Rectangle {
                            width: copyRespRow.implicitWidth + 14
                            height: 22
                            radius: 5
                            color: copyRespMouse.containsMouse ? theme.bgSurface : "transparent"

                            RowLayout {
                                id: copyRespRow
                                anchors.centerIn: parent
                                spacing: 5
                                Icon { iconName: "copy"; iconColor: theme.textSecondary; iconSize: 11 }
                                Text {
                                    text: i18n.t.chatCopy
                                    color: theme.textSecondary
                                    font.family: theme.fontFamily
                                    font.pixelSize: 11
                                }
                            }
                            MouseArea {
                                id: copyRespMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: chatVM.copyMessageToClipboard(msgText)
                            }
                        }

                        Rectangle {
                            visible: index === messageList.count - 1
                            width: retryRow.implicitWidth + 14
                            height: 22
                            radius: 5
                            color: retryMouse.containsMouse ? theme.bgSurface : "transparent"

                            RowLayout {
                                id: retryRow
                                anchors.centerIn: parent
                                spacing: 5
                                Icon { iconName: "refresh"; iconColor: theme.accentColor; iconSize: 11 }
                                Text {
                                    text: i18n.t.chatRegenerate
                                    color: theme.accentColor
                                    font.family: theme.fontFamily
                                    font.pixelSize: 11
                                }
                            }
                            MouseArea {
                                id: retryMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: chatVM.regenerateLastResponse()
                            }
                        }
                    }
                }
            }

            // --- 3.3: Botón Flotante "Volver abajo" ---
            Rectangle {
                id: scrollToBottomBtn
                visible: messageList.count > 0 && !messageList.isNearBottom
                width: 38
                height: 38
                radius: 19
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 16
                anchors.horizontalCenter: parent.horizontalCenter
                z: 10

                color: scrollBtnMouse.containsMouse ? theme.accentColor : theme.bgSidebar
                border.color: theme.accentColor
                border.width: 1
                Behavior on color { ColorAnimation { duration: 120 } }

                Icon {
                    anchors.centerIn: parent
                    iconName: "chevron-down"
                    iconColor: scrollBtnMouse.containsMouse ? "#11111b" : theme.textPrimary
                    iconSize: 16
                }

                MouseArea {
                    id: scrollBtnMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        messageList.autoScroll = true
                        messageList.scrollToBottom()
                    }
                }
            }
        }

        // ====================================================================
        // SECCIÓN 4: BARRA INFERIOR DE ENTRADA DE MENSAJES Y ARCHIVOS ADJUNTOS
        // ====================================================================
        ChatInput {
            Layout.fillWidth: true
        }
    }
}
