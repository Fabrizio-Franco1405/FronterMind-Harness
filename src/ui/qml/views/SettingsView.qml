import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../components"

Item {
    id: root

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        Item {
            width: parent.width
            implicitHeight: mainLayout.implicitHeight + 60

            ColumnLayout {
                id: mainLayout
                width: parent.width - 60
                x: 30
                y: 30
                spacing: 20

                // --- CABECERA Y CONTROLES RÁPIDOS DEL SERVIDOR ---
                RowLayout {
                    Layout.fillWidth: true
                    Layout.bottomMargin: 4
                    spacing: 12

                    ColumnLayout {
                        spacing: 4
                        Text {
                            text: i18n.t.settingsTitle
                            color: theme.textPrimary
                            font.family: theme.fontFamily
                            font.pixelSize: 26
                            font.bold: true
                        }
                        Text {
                            text: i18n.t.settingsSubtitle
                            color: theme.textSecondary
                            font.family: theme.fontFamily
                            font.pixelSize: 13
                        }
                    }

                    Item { Layout.fillWidth: true }

                    // Botón Iniciar Motor (100% centrado con padding: 0)
                    Button {
                        id: startBtn
                        padding: 0
                        topPadding: 0; bottomPadding: 0; leftPadding: 0; rightPadding: 0
                        enabled: !backend.engineManager.isRunning && backend.currentModel !== "Ninguno"
                        Layout.preferredHeight: 40
                        Layout.preferredWidth: 165

                        background: Rectangle {
                            color: startBtn.enabled
                                   ? (startBtn.hovered ? "#b8f0b3" : "#a6e3a1")
                                   : (backend.engineManager.isRunning ? "#1e3a2f" : theme.bgSurface)
                            radius: 8
                            border.color: backend.engineManager.isRunning ? "#a6e3a1" : "transparent"
                            border.width: backend.engineManager.isRunning ? 1 : 0
                            Behavior on color { ColorAnimation { duration: 120 } }
                        }

                        contentItem: Item {
                            Row {
                                anchors.centerIn: parent
                                spacing: 8
                                Icon {
                                    iconName: "play"
                                    iconColor: startBtn.enabled ? "#11111b" : (backend.engineManager.isRunning ? "#a6e3a1" : "#6c7086")
                                    iconSize: 14
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                                Text {
                                    text: backend.engineManager.isRunning ? i18n.t.settingsEngineActive : i18n.t.settingsStartEngine
                                    color: startBtn.enabled ? "#11111b" : (backend.engineManager.isRunning ? "#a6e3a1" : "#6c7086")
                                    font.family: theme.fontFamily
                                    font.bold: true
                                    font.pixelSize: 13
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                            }
                        }

                        onClicked: {
                            if (backend.localModels.length > 0) {
                                var currentAlias = backend.currentModel.split(" (")[0]
                                for (var i = 0; i < backend.localModels.length; i++) {
                                    if (backend.localModels[i].alias === currentAlias) {
                                        backend.engineManager.startServer(backend.enginePath, backend.localModels[i].path, backend.gpuLayers, backend.maxContext)
                                        break
                                    }
                                }
                            }
                        }
                    }

                    // Botón Detener Motor (100% centrado con padding: 0)
                    Button {
                        id: stopBtn
                        padding: 0
                        topPadding: 0; bottomPadding: 0; leftPadding: 0; rightPadding: 0
                        enabled: backend.engineManager.isRunning
                        Layout.preferredHeight: 40
                        Layout.preferredWidth: 155

                        background: Rectangle {
                            color: stopBtn.enabled ? (stopBtn.hovered ? "#f7a1b8" : "#f38ba8") : theme.bgSurface
                            radius: 8
                            Behavior on color { ColorAnimation { duration: 120 } }
                        }

                        contentItem: Item {
                            Row {
                                anchors.centerIn: parent
                                spacing: 8
                                Icon {
                                    iconName: "stop"
                                    iconColor: stopBtn.enabled ? "#11111b" : "#6c7086"
                                    iconSize: 14
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                                Text {
                                    text: i18n.t.settingsStopEngine
                                    color: stopBtn.enabled ? "#11111b" : "#6c7086"
                                    font.family: theme.fontFamily
                                    font.bold: true
                                    font.pixelSize: 13
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                            }
                        }

                        onClicked: backend.engineManager.stopServer()
                    }
                }

                // --- SECCIÓN 1: PARÁMETROS DEL BACKEND ---
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: backendCol.implicitHeight + 40
                    color: theme.bgSidebar
                    radius: 10
                    border.color: theme.borderColor
                    border.width: 1

                    ColumnLayout {
                        id: backendCol
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 14

                        RowLayout {
                            spacing: 8
                            Icon { iconName: "settings"; iconColor: theme.accentColor; iconSize: 15 }
                            Text {
                                text: i18n.t.settingsBackendTitle
                                color: theme.accentColor
                                font.family: theme.fontFamily
                                font.pixelSize: 15
                                font.bold: true
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            rowSpacing: 14
                            columnSpacing: 20

                            Text {
                                text: i18n.t.settingsEngineLabel
                                color: theme.textSecondary
                                font.family: theme.fontFamily
                                font.pixelSize: 13
                                Layout.preferredWidth: 170
                            }

                            ComboBox {
                                id: engineCombo
                                Layout.preferredWidth: 240
                                Layout.preferredHeight: 36
                                model: backend.availableEngines
                                currentIndex: backend.availableEngines.indexOf(backend.currentEngine)
                                onActivated: backend.currentEngine = currentText
                                contentItem: Text {
                                    leftPadding: 12
                                    text: engineCombo.displayText
                                    color: theme.textPrimary
                                    font.family: theme.fontFamily
                                    font.pixelSize: 13
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    color: theme.bgBase
                                    border.color: engineCombo.hovered ? theme.accentColor : theme.borderColor
                                    radius: 6
                                }
                                delegate: ItemDelegate {
                                    width: engineCombo.width
                                    height: 34
                                    contentItem: Text {
                                        leftPadding: 10
                                        text: modelData
                                        color: highlighted ? "#11111b" : theme.textPrimary
                                        font.family: theme.fontFamily
                                        font.pixelSize: 13
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                    background: Rectangle {
                                        color: highlighted ? theme.accentColor : theme.bgSidebar
                                    }
                                    highlighted: engineCombo.highlightedIndex === index
                                }
                                popup: Popup {
                                    y: engineCombo.height + 2
                                    width: engineCombo.width
                                    padding: 1
                                    contentItem: ListView {
                                        clip: true
                                        implicitHeight: contentHeight
                                        model: engineCombo.popup.visible ? engineCombo.delegateModel : null
                                        currentIndex: engineCombo.highlightedIndex
                                    }
                                    background: Rectangle {
                                        color: theme.bgSidebar
                                        border.color: theme.borderColor
                                        radius: 6
                                    }
                                }
                            }

                            Text {
                                text: i18n.t.settingsContextLabel
                                color: theme.textSecondary
                                font.family: theme.fontFamily
                                font.pixelSize: 13
                            }

                            RowLayout {
                                spacing: 10
                                TextField {
                                    Layout.preferredWidth: 140
                                    Layout.preferredHeight: 36
                                    leftPadding: 12
                                    text: backend.maxContext
                                    color: theme.textPrimary
                                    font.family: theme.monoFontFamily
                                    font.pixelSize: 13
                                    verticalAlignment: TextInput.AlignVCenter
                                    background: Rectangle { color: theme.bgBase; border.color: theme.borderColor; radius: 6 }
                                    validator: IntValidator { bottom: 512; top: 131072 }
                                    onEditingFinished: backend.maxContext = parseInt(text)
                                }

                                Repeater {
                                    model: [4096, 8192, 16384, 32768, 65536, 131072, 262144, 524288, 1048576]
                                    delegate: Rectangle {
                                        width: 56; height: 28; radius: 6
                                        color: backend.maxContext === modelData ? theme.accentColor : theme.bgBase
                                        border.color: theme.borderColor
                                        border.width: 1
                                        Text {
                                            anchors.centerIn: parent
                                            text: (modelData >= 1048576 ? "1M" : (modelData / 1024) + "K")
                                            color: backend.maxContext === modelData ? "#11111b" : theme.textSecondary
                                            font.family: theme.monoFontFamily
                                            font.pixelSize: 11
                                            font.bold: true
                                        }
                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: backend.maxContext = modelData
                                        }
                                    }
                                }
                            }

                            Text {
                                text: i18n.t.settingsBinaryLabel
                                color: theme.textSecondary
                                font.family: theme.fontFamily
                                font.pixelSize: 13
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                TextField {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 36
                                    leftPadding: 12
                                    text: backend.enginePath
                                    color: theme.textPrimary
                                    font.family: theme.monoFontFamily
                                    font.pixelSize: 12
                                    verticalAlignment: TextInput.AlignVCenter
                                    background: Rectangle { color: theme.bgBase; border.color: theme.borderColor; radius: 6 }
                                    onEditingFinished: backend.enginePath = text
                                    placeholderText: "/usr/bin/llama-server"
                                    placeholderTextColor: "#6c7086"
                                }
                                Button {
                                    padding: 0
                                    Layout.preferredHeight: 36
                                    Layout.preferredWidth: 40
                                    onClicked: binaryDialog.open()
                                    background: Rectangle { color: parent.hovered ? theme.bgSurface : theme.bgBase; border.color: theme.borderColor; radius: 6 }
                                    contentItem: Item {
                                        Icon { anchors.centerIn: parent; iconName: "folder-open"; iconColor: theme.textPrimary; iconSize: 15 }
                                    }
                                }
                            }
                        }
                    }
                }

                // --- SECCIÓN 2: BIBLIOTECA DE MODELOS LOCALES ---
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: modelsCol.implicitHeight + 40
                    color: theme.bgSidebar
                    radius: 10
                    border.color: theme.borderColor
                    border.width: 1

                    ColumnLayout {
                        id: modelsCol
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 14

                        RowLayout {
                            Layout.fillWidth: true
                            Icon { iconName: "database"; iconColor: theme.accentColor; iconSize: 15 }
                            Text {
                                text: i18n.t.settingsLocalModels + " (" + backend.localModels.length + ")"
                                color: theme.accentColor
                                font.family: theme.fontFamily
                                font.pixelSize: 15
                                font.bold: true
                            }
                            Item { Layout.fillWidth: true }

                            Button {
                                padding: 0
                                topPadding: 0; bottomPadding: 0; leftPadding: 0; rightPadding: 0
                                onClicked: addModelDialog.open()
                                Layout.preferredHeight: 34
                                Layout.preferredWidth: 145
                                background: Rectangle {
                                    color: parent.hovered ? "#b4befe" : theme.userBubbleColor
                                    radius: 6
                                }
                                contentItem: Item {
                                    Row {
                                        anchors.centerIn: parent
                                        spacing: 6
                                        Icon { iconName: "plus"; iconColor: "#11111b"; iconSize: 13; anchors.verticalCenter: parent.verticalCenter }
                                        Text {
                                            text: i18n.t.settingsAddModel
                                            color: "#11111b"
                                            font.family: theme.fontFamily
                                            font.pixelSize: 12
                                            font.bold: true
                                            anchors.verticalCenter: parent.verticalCenter
                                        }
                                    }
                                }
                            }
                        }

                        // --- RUTA DE INSTALACIÓN DE MODELOS DE LA APP ---
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Text {
                                text: i18n.t.settingsModelsDirLabel
                                color: theme.textSecondary
                                font.family: theme.fontFamily
                                font.pixelSize: 12
                            }
                            Text {
                                text: engineVM.modelsDir
                                color: theme.textPrimary
                                font.family: theme.monoFontFamily
                                font.pixelSize: 11
                                elide: Text.ElideMiddle
                                Layout.fillWidth: true
                            }
                            Button {
                                text: i18n.t.settingsChangeDir
                                implicitHeight: 28
                                onClicked: {
                                    engineVM.browseModelsDir()
                                    hubVM.refreshInstalled()
                                }
                                background: Rectangle {
                                    radius: 6
                                    color: parent.hovered ? theme.bgSurface : theme.bgBase
                                    border.color: theme.borderColor
                                    border.width: 1
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: theme.textPrimary
                                    font.family: theme.fontFamily
                                    font.pixelSize: 11
                                    leftPadding: 10
                                    rightPadding: 10
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }

                        // --- SECCIÓN 1: MODELOS INSTALADOS DESDE LA APLICACIÓN ---
                        Text {
                            text: i18n.t.settingsAppModels
                            color: theme.textSecondary
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                            font.bold: true
                            Layout.topMargin: 4
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Repeater {
                                model: backend.localModels

                                delegate: Rectangle {
                                    readonly property bool isAppModel: modelData.source === "app"
                                    readonly property bool isSelected: backend.currentModel.startsWith(modelData.alias + " (")
                                    visible: isAppModel
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: isAppModel ? 62 : 0
                                    color: theme.bgBase
                                    radius: 8
                                    border.color: isSelected ? "#a6e3a1" : theme.borderColor
                                    border.width: isSelected ? 1.5 : 1

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 14
                                        anchors.rightMargin: 12
                                        spacing: 10

                                        Rectangle {
                                            width: 34; height: 34; radius: 8
                                            color: isSelected ? "#1e3a2f" : theme.bgSidebar
                                            border.color: isSelected ? "#a6e3a1" : theme.accentColor
                                            Icon {
                                                anchors.centerIn: parent
                                                iconName: "download"
                                                iconColor: isSelected ? "#a6e3a1" : theme.accentColor
                                                iconSize: 15
                                            }
                                        }

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 2
                                            Text {
                                                text: modelData.alias
                                                color: theme.textPrimary
                                                font.family: theme.fontFamily
                                                font.pixelSize: 14
                                                font.bold: true
                                                elide: Text.ElideRight
                                                Layout.fillWidth: true
                                            }
                                            Text {
                                                text: modelData.path
                                                color: theme.textSecondary
                                                font.family: theme.monoFontFamily
                                                font.pixelSize: 11
                                                elide: Text.ElideMiddle
                                                Layout.fillWidth: true
                                            }
                                        }

                                        Button {
                                            text: i18n.t.settingsRenameAlias
                                            Layout.preferredHeight: 32
                                            onClicked: {
                                                renameModelDialog.targetPath = modelData.path
                                                renameAliasInput.text = modelData.alias
                                                renameModelDialog.open()
                                            }
                                            background: Rectangle {
                                                radius: 6
                                                color: parent.hovered ? theme.bgSurface : theme.bgSidebar
                                                border.color: theme.borderColor
                                                border.width: 1
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: theme.textPrimary
                                                font.family: theme.fontFamily
                                                font.pixelSize: 11
                                                leftPadding: 10
                                                rightPadding: 10
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }

                                        Button {
                                            padding: 0
                                            text: isSelected ? i18n.t.settingsSelected : i18n.t.settingsSelect
                                            enabled: !isSelected
                                            Layout.preferredWidth: 100
                                            Layout.preferredHeight: 32
                                            onClicked: backend.loadModel(modelData.alias, modelData.path)
                                            contentItem: Text {
                                                text: parent.text
                                                color: isSelected ? "#a6e3a1" : "#11111b"
                                                font.family: theme.fontFamily
                                                font.pixelSize: 12
                                                font.bold: true
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            background: Rectangle {
                                                color: isSelected ? "#1e3a2f" : "#a6e3a1"
                                                border.color: isSelected ? "#a6e3a1" : "transparent"
                                                radius: 6
                                            }
                                        }

                                        Button {
                                            text: i18n.t.hubUninstall
                                            Layout.preferredHeight: 32
                                            onClicked: {
                                                engineVM.uninstallAppModel(modelData.path)
                                                hubVM.refreshInstalled()
                                            }
                                            background: Rectangle {
                                                radius: 6
                                                color: parent.hovered ? "#eba0ac" : "#f38ba8"
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: "#11111b"
                                                font.family: theme.fontFamily
                                                font.pixelSize: 11
                                                font.bold: true
                                                leftPadding: 10
                                                rightPadding: 10
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // --- SECCIÓN 2: MODELOS EXTERNOS ---
                        Text {
                            text: i18n.t.settingsExternalModels
                            color: theme.textSecondary
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                            font.bold: true
                            Layout.topMargin: 8
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Repeater {
                                model: backend.localModels

                                delegate: Rectangle {
                                    readonly property bool isExternal: modelData.source !== "app"
                                    readonly property bool isSelected: backend.currentModel.startsWith(modelData.alias + " (")
                                    visible: isExternal
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: isExternal ? 62 : 0
                                    color: theme.bgBase
                                    radius: 8
                                    border.color: isSelected ? "#a6e3a1" : theme.borderColor
                                    border.width: isSelected ? 1.5 : 1

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 14
                                        anchors.rightMargin: 12
                                        spacing: 10

                                        Rectangle {
                                            width: 34; height: 34; radius: 8
                                            color: isSelected ? "#1e3a2f" : theme.bgSidebar
                                            border.color: isSelected ? "#a6e3a1" : theme.borderColor
                                            Icon {
                                                anchors.centerIn: parent
                                                iconName: "file"
                                                iconColor: isSelected ? "#a6e3a1" : theme.textSecondary
                                                iconSize: 15
                                            }
                                        }

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 2
                                            Text {
                                                text: modelData.alias
                                                color: theme.textPrimary
                                                font.family: theme.fontFamily
                                                font.pixelSize: 14
                                                font.bold: true
                                                elide: Text.ElideRight
                                                Layout.fillWidth: true
                                            }
                                            Text {
                                                text: modelData.path
                                                color: theme.textSecondary
                                                font.family: theme.monoFontFamily
                                                font.pixelSize: 11
                                                elide: Text.ElideMiddle
                                                Layout.fillWidth: true
                                            }
                                        }

                                        Button {
                                            text: i18n.t.settingsRenameAlias
                                            Layout.preferredHeight: 32
                                            onClicked: {
                                                renameModelDialog.targetPath = modelData.path
                                                renameAliasInput.text = modelData.alias
                                                renameModelDialog.open()
                                            }
                                            background: Rectangle {
                                                radius: 6
                                                color: parent.hovered ? theme.bgSurface : theme.bgSidebar
                                                border.color: theme.borderColor
                                                border.width: 1
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                color: theme.textPrimary
                                                font.family: theme.fontFamily
                                                font.pixelSize: 11
                                                leftPadding: 10
                                                rightPadding: 10
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }

                                        Button {
                                            padding: 0
                                            text: isSelected ? i18n.t.settingsSelected : i18n.t.settingsSelect
                                            enabled: !isSelected
                                            Layout.preferredWidth: 100
                                            Layout.preferredHeight: 32
                                            onClicked: backend.loadModel(modelData.alias, modelData.path)
                                            contentItem: Text {
                                                text: parent.text
                                                color: isSelected ? "#a6e3a1" : "#11111b"
                                                font.family: theme.fontFamily
                                                font.pixelSize: 12
                                                font.bold: true
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            background: Rectangle {
                                                color: isSelected ? "#1e3a2f" : "#a6e3a1"
                                                border.color: isSelected ? "#a6e3a1" : "transparent"
                                                radius: 6
                                            }
                                        }

                                        Rectangle {
                                            Layout.preferredWidth: 32
                                            Layout.preferredHeight: 32
                                            radius: 6
                                            color: delModelMouse.containsMouse ? theme.bgSurface : "transparent"
                                            border.color: delModelMouse.containsMouse ? "#f38ba8" : theme.borderColor
                                            border.width: 1

                                            Icon {
                                                anchors.centerIn: parent
                                                iconName: "trash"
                                                iconColor: "#f38ba8"
                                                iconSize: 14
                                            }

                                            MouseArea {
                                                id: delModelMouse
                                                anchors.fill: parent
                                                hoverEnabled: true
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: backend.removeModel(index)
                                            }
                                        }
                                    }
                                }
                            }

                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                Layout.topMargin: 12
                                Layout.bottomMargin: 12
                                text: i18n.t.settingsNoModels
                                color: theme.textSecondary
                                font.family: theme.fontFamily
                                font.pixelSize: 13
                                visible: backend.localModels.length === 0
                            }
                        }
                    }
                }

                // --- SECCIÓN 3: CONSOLA DE PROCESOS EN TIEMPO REAL ---
                Rectangle {
                    id: consoleCard
                    Layout.fillWidth: true
                    Layout.preferredHeight: 240
                    color: theme.bgDarkest
                    radius: 10
                    border.color: theme.borderColor
                    border.width: 1
                    clip: true

                    property bool logsCopied: false

                    Timer {
                        id: logCopyTimer
                        interval: 1800
                        onTriggered: consoleCard.logsCopied = false
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 38
                            color: theme.bgSidebar

                            Rectangle {
                                width: parent.width; height: 1
                                color: theme.borderColor
                                anchors.bottom: parent.bottom
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 14
                                anchors.rightMargin: 12
                                spacing: 10

                                Rectangle {
                                    width: 8; height: 8; radius: 4
                                    color: backend.engineManager.isRunning ? "#a6e3a1" : "#6c7086"
                                }

                                Text {
                                    text: i18n.t.settingsConsoleTitle
                                    color: theme.textSecondary
                                    font.family: theme.monoFontFamily
                                    font.pixelSize: 11
                                    font.bold: true
                                    Layout.fillWidth: true
                                }

                                Rectangle {
                                    Layout.preferredWidth: copyLogRow.implicitWidth + 18
                                    Layout.preferredHeight: 24
                                    radius: 6
                                    color: consoleCard.logsCopied
                                           ? "#1e3a2f"
                                           : (copyLogMouse.containsMouse ? theme.bgSurface : theme.bgBase)
                                    border.color: consoleCard.logsCopied ? "#a6e3a1" : theme.borderColor
                                    border.width: 1

                                    Row {
                                        id: copyLogRow
                                        anchors.centerIn: parent
                                        spacing: 6

                                        Icon {
                                            iconName: consoleCard.logsCopied ? "check-tick" : "copy"
                                            iconColor: consoleCard.logsCopied ? "#a6e3a1" : theme.textPrimary
                                            iconSize: 12
                                            anchors.verticalCenter: parent.verticalCenter
                                        }

                                        Text {
                                            text: consoleCard.logsCopied ? i18n.t.settingsCopied : i18n.t.settingsCopyConsole
                                            color: consoleCard.logsCopied ? "#a6e3a1" : theme.textPrimary
                                            font.family: theme.fontFamily
                                            font.pixelSize: 11
                                            font.bold: consoleCard.logsCopied
                                            anchors.verticalCenter: parent.verticalCenter
                                        }
                                    }

                                    MouseArea {
                                        id: copyLogMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            logArea.selectAll()
                                            logArea.copy()
                                            logArea.deselect()
                                            consoleCard.logsCopied = true
                                            logCopyTimer.restart()
                                        }
                                    }
                                }

                                Text {
                                    text: backend.engineManager.isRunning ? "ONLINE" : "OFFLINE"
                                    color: backend.engineManager.isRunning ? "#a6e3a1" : "#f38ba8"
                                    font.family: theme.monoFontFamily
                                    font.pixelSize: 10
                                    font.bold: true
                                }
                            }
                        }

                        ScrollView {
                            id: logScroll
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            anchors.margins: 12
                            clip: true

                            TextArea {
                                id: logArea
                                text: backend.engineManager.serverLog !== ""
                                      ? backend.engineManager.serverLog
                                      : i18n.t.settingsConsoleWaiting
                                color: theme.textSecondary
                                font.family: theme.monoFontFamily
                                font.pixelSize: 12
                                readOnly: true
                                selectByMouse: true
                                wrapMode: TextArea.Wrap
                                background: null
                                onTextChanged: {
                                    cursorPosition = length
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // --- MODAL PARA AÑADIR MODELO Y ALIAS ---
    Dialog {
        id: addModelDialog
        property string validationError: ""
        modal: true
        anchors.centerIn: parent
        width: 480
        implicitHeight: dialogHeader.implicitHeight + dialogContent.implicitHeight + topPadding + bottomPadding
        padding: 20
        onOpened: validationError = ""

        background: Rectangle {
            color: theme.bgBase
            radius: 10
            border.color: theme.borderColor
            border.width: 1
        }

        header: Rectangle {
            id: dialogHeader
            color: theme.bgSidebar
            implicitHeight: 44
            radius: 10
            Rectangle { width: parent.width; height: 10; color: theme.bgSidebar; anchors.bottom: parent.bottom }
            Rectangle { width: parent.width; height: 1; color: theme.borderColor; anchors.bottom: parent.bottom }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 20
                text: i18n.t.settingsRegisterTitle
                color: theme.textPrimary
                font.family: theme.fontFamily
                font.pixelSize: 15
                font.bold: true
            }
        }

        contentItem: ColumnLayout {
            id: dialogContent
            spacing: 14

            Text { text: i18n.t.settingsFilePathLabel; color: theme.textPrimary; font.family: theme.fontFamily; font.pixelSize: 13 }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                TextField {
                    id: pathInput
                    Layout.fillWidth: true
                    Layout.preferredHeight: 36
                    leftPadding: 12
                    placeholderText: i18n.t.settingsFilePathPlaceholder
                    placeholderTextColor: "#6c7086"
                    color: theme.textPrimary
                    font.family: theme.monoFontFamily
                    font.pixelSize: 12
                    verticalAlignment: TextInput.AlignVCenter
                    background: Rectangle { color: theme.bgSidebar; border.color: theme.borderColor; radius: 6 }
                    onTextChanged: {
                        addModelDialog.validationError = ""
                        if (aliasInput.text === "" && text.endsWith(".gguf")) {
                            var parts = text.split(String.fromCharCode(92)).join("/").split("/")
                            aliasInput.text = parts[parts.length - 1]
                        }
                    }
                }
                Button {
                    padding: 0
                    text: i18n.t.settingsBrowse
                    Layout.preferredWidth: 85
                    Layout.preferredHeight: 36
                    onClicked: fileDialog.open()
                    background: Rectangle { color: theme.bgSurface; border.color: theme.borderColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: theme.textPrimary; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
            }

            Text { text: i18n.t.settingsAliasLabel; color: theme.textPrimary; font.family: theme.fontFamily; font.pixelSize: 13 }

            TextField {
                id: aliasInput
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                leftPadding: 12
                placeholderText: i18n.t.settingsAliasPlaceholder
                placeholderTextColor: "#6c7086"
                color: theme.textPrimary
                font.family: theme.fontFamily
                font.pixelSize: 13
                verticalAlignment: TextInput.AlignVCenter
                background: Rectangle { color: theme.bgSidebar; border.color: theme.borderColor; radius: 6 }
                onTextChanged: addModelDialog.validationError = ""
            }

            Text {
                visible: addModelDialog.validationError.length > 0
                text: addModelDialog.validationError
                color: "#f38ba8"
                font.family: theme.fontFamily
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 10
                spacing: 10

                Item { Layout.fillWidth: true }

                Button {
                    padding: 0
                    text: i18n.t.settingsCancel
                    Layout.preferredWidth: 105
                    Layout.preferredHeight: 36
                    onClicked: addModelDialog.close()
                    background: Rectangle { color: theme.bgSurface; radius: 6 }
                    contentItem: Text { text: parent.text; color: theme.textPrimary; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
                Button {
                    padding: 0
                    text: i18n.t.settingsSaveModel
                    Layout.preferredWidth: 130
                    Layout.preferredHeight: 36
                    onClicked: {
                        var p = pathInput.text.trim()
                        var a = aliasInput.text.trim()
                        if (p.length === 0 && a.length === 0) {
                            addModelDialog.validationError = i18n.t.settingsErrEmptyFields
                            return
                        }
                        if (p.length === 0) {
                            addModelDialog.validationError = i18n.t.settingsErrMissingPath
                            return
                        }
                        if (!engineVM.isValidGgufPath(p)) {
                            addModelDialog.validationError = i18n.t.settingsInvalidGguf
                            return
                        }
                        if (a.length === 0) {
                            addModelDialog.validationError = i18n.t.settingsErrMissingAlias
                            return
                        }
                        backend.addModel(p, a)
                        pathInput.text = ""
                        aliasInput.text = ""
                        addModelDialog.validationError = ""
                        addModelDialog.close()
                    }
                    background: Rectangle { color: "#a6e3a1"; radius: 6 }
                    contentItem: Text { text: parent.text; color: "#11111b"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
            }
        }
    }

    // --- MODAL PARA RENOMBRAR ALIAS ---
    Dialog {
        id: renameModelDialog
        property string targetPath: ""
        modal: true
        anchors.centerIn: parent
        width: 440
        implicitHeight: renameHeader.implicitHeight + renameContent.implicitHeight + topPadding + bottomPadding
        padding: 20

        background: Rectangle {
            color: theme.bgBase
            radius: 10
            border.color: theme.borderColor
            border.width: 1
        }

        header: Rectangle {
            id: renameHeader
            color: theme.bgSidebar
            implicitHeight: 44
            radius: 10
            Rectangle { width: parent.width; height: 10; color: theme.bgSidebar; anchors.bottom: parent.bottom }
            Rectangle { width: parent.width; height: 1; color: theme.borderColor; anchors.bottom: parent.bottom }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 20
                text: i18n.t.settingsRenameTitle
                color: theme.textPrimary
                font.family: theme.fontFamily
                font.pixelSize: 15
                font.bold: true
            }
        }

        contentItem: ColumnLayout {
            id: renameContent
            spacing: 14

            TextField {
                id: renameAliasInput
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                leftPadding: 12
                color: theme.textPrimary
                font.family: theme.fontFamily
                font.pixelSize: 13
                verticalAlignment: TextInput.AlignVCenter
                background: Rectangle { color: theme.bgSidebar; border.color: theme.borderColor; radius: 6 }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Item { Layout.fillWidth: true }

                Button {
                    padding: 0
                    text: i18n.t.settingsCancel
                    Layout.preferredWidth: 100
                    Layout.preferredHeight: 34
                    onClicked: renameModelDialog.close()
                    background: Rectangle { color: theme.bgSurface; radius: 6 }
                    contentItem: Text { text: parent.text; color: theme.textPrimary; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }

                Button {
                    padding: 0
                    text: i18n.t.settingsSave
                    enabled: renameAliasInput.text.trim().length > 0
                    Layout.preferredWidth: 100
                    Layout.preferredHeight: 34
                    onClicked: {
                        engineVM.renameModel(renameModelDialog.targetPath, renameAliasInput.text.trim())
                        renameModelDialog.close()
                    }
                    background: Rectangle { color: parent.enabled ? "#a6e3a1" : theme.bgSurface; radius: 6 }
                    contentItem: Text { text: parent.text; color: "#11111b"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
            }
        }
    }

    FileDialog {
        id: fileDialog
        title: i18n.t.settingsRegisterTitle
        nameFilters: ["GGUF (*.gguf)", "* (*)"]
        onAccepted: {
            var p = selectedFile.toString().replace("file:///", "/").replace("file://", "")
            if (p.length >= 3 && p[0] === "/" && p[2] === ":") {
                p = p.substring(1)
            }
            pathInput.text = p
        }
    }

    FileDialog {
        id: binaryDialog
        title: i18n.t.settingsBinaryLabel
        onAccepted: backend.enginePath = selectedFile.toString()
    }
}
