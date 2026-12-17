import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: theme.bgBase

    property int activeTab: 0

    Component.onCompleted: {
        if (hubVM.searchResults.length === 0) {
            hubVM.setSearchQuery("")
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                spacing: 2
                Text {
                    text: i18n.t.hubTitle
                    color: theme.textPrimary
                    font.family: theme.fontFamily
                    font.pixelSize: 22
                    font.bold: true
                }
                Text {
                    text: root.activeTab === 0
                          ? i18n.t.hubSubtitleExplore
                          : i18n.t.hubSubtitleInstalled + " (" + hubVM.installedModels.length + ")"
                    color: theme.textSecondary
                    font.family: theme.fontFamily
                    font.pixelSize: 12
                }
            }

            Item { Layout.fillWidth: true }

            RowLayout {
                spacing: 6

                Button {
                    text: i18n.t.hubTabExplore
                    implicitHeight: 34
                    onClicked: {
                        root.activeTab = 0
                        hubVM.clearSelection()
                    }
                    background: Rectangle {
                        radius: 8
                        color: root.activeTab === 0 ? theme.accentColor : theme.bgSidebar
                        border.color: theme.borderColor
                        border.width: 1
                    }
                    contentItem: Text {
                        text: parent.text
                        color: root.activeTab === 0 ? "#11111b" : theme.textPrimary
                        font.family: theme.fontFamily
                        font.pixelSize: 12
                        font.bold: true
                        leftPadding: 14
                        rightPadding: 14
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                Button {
                    text: i18n.t.hubTabInstalled + " (" + hubVM.installedModels.length + ")"
                    implicitHeight: 34
                    onClicked: {
                        root.activeTab = 1
                        hubVM.refreshInstalled()
                    }
                    background: Rectangle {
                        radius: 8
                        color: root.activeTab === 1 ? theme.accentColor : theme.bgSidebar
                        border.color: theme.borderColor
                        border.width: 1
                    }
                    contentItem: Text {
                        text: parent.text
                        color: root.activeTab === 1 ? "#11111b" : theme.textPrimary
                        font.family: theme.fontFamily
                        font.pixelSize: 12
                        font.bold: true
                        leftPadding: 14
                        rightPadding: 14
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
        }

        Rectangle {
            visible: root.activeTab === 0 && hubVM.selectedModelId.length === 0
            Layout.fillWidth: true
            Layout.preferredHeight: 42
            radius: 9
            color: theme.bgSidebar
            border.color: searchInput.activeFocus ? theme.accentColor : theme.borderColor
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 8

                TextInput {
                    id: searchInput
                    Layout.fillWidth: true
                    color: theme.textPrimary
                    font.family: theme.fontFamily
                    font.pixelSize: 13
                    clip: true
                    onTextChanged: hubVM.setSearchQuery(text)

                    Text {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        text: i18n.t.hubSearchPlaceholder
                        color: theme.textSecondary
                        font.family: theme.fontFamily
                        font.pixelSize: 13
                        visible: searchInput.text.length === 0
                    }
                }

                BusyIndicator {
                    running: hubVM.isSearching
                    visible: hubVM.isSearching
                    implicitWidth: 16
                    implicitHeight: 16
                }
            }
        }

        Rectangle {
            visible: hubVM.isDownloading
            Layout.fillWidth: true
            Layout.preferredHeight: 62
            radius: 10
            color: theme.bgSidebar
            border.color: theme.accentColor
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 14

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 5
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: i18n.t.hubDownloading + " " + hubVM.downloadingFile
                            color: theme.textPrimary
                            font.family: theme.fontFamily
                            font.pixelSize: 12
                            font.bold: true
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                        }
                        Text {
                            text: hubVM.downloadSizeText + "  •  " + hubVM.downloadSpeedText + "  •  ETA: " + hubVM.downloadEtaText
                            color: theme.accentColor
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                        }
                    }
                    ProgressBar {
                        Layout.fillWidth: true
                        value: hubVM.downloadProgress
                    }
                }

                Button {
                    text: i18n.t.hubCancel
                    implicitHeight: 30
                    onClicked: hubVM.cancelDownload()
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

        // --- VISTA 1: CATÁLOGO ---
        ListView {
            id: catalogList
            visible: root.activeTab === 0 && hubVM.selectedModelId.length === 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8
            clip: true
            model: hubVM.searchResults
            ScrollBar.vertical: ScrollBar {}

            delegate: Rectangle {
                required property var modelData
                width: catalogList.width
                height: 68
                radius: 10
                color: cardMouse.containsMouse ? theme.bgSurface : theme.bgSidebar
                border.color: cardMouse.containsMouse ? theme.accentColor : theme.borderColor
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3
                        Text {
                            text: modelData.id
                            color: theme.textPrimary
                            font.family: theme.fontFamily
                            font.pixelSize: 14
                            font.bold: true
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Text {
                            text: modelData.tagsText
                            color: theme.textSecondary
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }

                    ColumnLayout {
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 2
                        Text {
                            text: modelData.downloads + " " + i18n.t.hubDownloads
                            color: theme.textPrimary
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                            horizontalAlignment: Text.AlignRight
                            Layout.alignment: Qt.AlignRight
                        }
                        Text {
                            text: modelData.likes + " " + i18n.t.hubLikes + "  •  " + i18n.t.hubViewQuants
                            color: theme.accentColor
                            font.family: theme.fontFamily
                            font.pixelSize: 11
                            horizontalAlignment: Text.AlignRight
                            Layout.alignment: Qt.AlignRight
                        }
                    }
                }

                MouseArea {
                    id: cardMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: hubVM.selectModel(modelData.id)
                }
            }
        }

        // --- VISTA 2: DETALLE CON BARRA STICKY SIEMPRE VISIBLE ---
        ColumnLayout {
            visible: root.activeTab === 0 && hubVM.selectedModelId.length > 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // BARRA FIJA SUPERIOR (NO SCROLLEA)
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 54
                radius: 9
                color: theme.bgSidebar
                border.color: theme.borderColor
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 12

                    Button {
                        text: i18n.t.hubBack
                        implicitHeight: 32
                        onClicked: hubVM.clearSelection()
                        background: Rectangle {
                            radius: 7
                            color: parent.hovered ? theme.bgSurface : theme.bgBase
                            border.color: theme.borderColor
                            border.width: 1
                        }
                        contentItem: Text {
                            text: parent.text
                            color: theme.textPrimary
                            font.family: theme.fontFamily
                            font.pixelSize: 12
                            font.bold: true
                            leftPadding: 12
                            rightPadding: 12
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Text {
                            text: hubVM.selectedModelId
                            color: theme.textPrimary
                            font.family: theme.fontFamily
                            font.pixelSize: 16
                            font.bold: true
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Text {
                            text: hubVM.quantFiles.length + " " + i18n.t.hubFilesSorted
                            color: theme.textSecondary
                            font.family: theme.fontFamily
                            font.pixelSize: 11
                        }
                    }
                }
            }

            // CONTENIDO SCROLLEABLE DEBAJO DE LA BARRA FIJA
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                BusyIndicator {
                    anchors.centerIn: parent
                    running: hubVM.isLoadingDetail
                    visible: hubVM.isLoadingDetail
                }

                Flickable {
                    anchors.fill: parent
                    visible: !hubVM.isLoadingDetail
                    contentWidth: width
                    contentHeight: detailCol.implicitHeight + 24
                    clip: true
                    ScrollBar.vertical: ScrollBar {}

                    ColumnLayout {
                        id: detailCol
                        width: parent.width
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            spacing: 12

                            Text { text: i18n.t.hubColBits; Layout.preferredWidth: 58; color: theme.textSecondary; font.family: theme.monoFontFamily; font.pixelSize: 10; font.bold: true }
                            Text { text: i18n.t.hubColQuant; Layout.preferredWidth: 88; color: theme.textSecondary; font.family: theme.monoFontFamily; font.pixelSize: 10; font.bold: true }
                            Text { text: i18n.t.hubColFile; Layout.fillWidth: true; color: theme.textSecondary; font.family: theme.monoFontFamily; font.pixelSize: 10; font.bold: true }
                            Text { text: i18n.t.hubColSize; Layout.preferredWidth: 84; horizontalAlignment: Text.AlignRight; color: theme.textSecondary; font.family: theme.monoFontFamily; font.pixelSize: 10; font.bold: true }
                            Text { text: i18n.t.hubColVram; Layout.preferredWidth: 96; horizontalAlignment: Text.AlignRight; color: theme.textSecondary; font.family: theme.monoFontFamily; font.pixelSize: 10; font.bold: true }
                            Text { text: i18n.t.hubColAction; Layout.preferredWidth: 104; horizontalAlignment: Text.AlignHCenter; color: theme.textSecondary; font.family: theme.monoFontFamily; font.pixelSize: 10; font.bold: true }
                        }

                        Repeater {
                            model: hubVM.quantFiles

                            Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 50
                                radius: 8
                                color: theme.bgSidebar
                                border.color: modelData.isInstalled ? "#a6e3a1" : theme.borderColor
                                border.width: 1

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    spacing: 12

                                    Rectangle {
                                        Layout.preferredWidth: 58
                                        Layout.preferredHeight: 24
                                        radius: 5
                                        color: theme.bgBase
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData.bitsLabel
                                            color: theme.textPrimary
                                            font.family: theme.monoFontFamily
                                            font.pixelSize: 11
                                            font.bold: true
                                        }
                                    }

                                    Rectangle {
                                        Layout.preferredWidth: 88
                                        Layout.preferredHeight: 24
                                        radius: 5
                                        color: theme.bgSurface
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData.quantTag
                                            color: theme.accentColor
                                            font.family: theme.monoFontFamily
                                            font.pixelSize: 11
                                            font.bold: true
                                        }
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.filename
                                        color: theme.textPrimary
                                        font.family: theme.monoFontFamily
                                        font.pixelSize: 12
                                        elide: Text.ElideMiddle
                                    }

                                    Text {
                                        Layout.preferredWidth: 84
                                        horizontalAlignment: Text.AlignRight
                                        text: modelData.sizeText
                                        color: theme.textPrimary
                                        font.family: theme.monoFontFamily
                                        font.pixelSize: 12
                                    }

                                    Text {
                                        Layout.preferredWidth: 96
                                        horizontalAlignment: Text.AlignRight
                                        text: "~" + modelData.vramText
                                        color: "#a6e3a1"
                                        font.family: theme.monoFontFamily
                                        font.pixelSize: 12
                                    }

                                    Button {
                                        Layout.preferredWidth: 104
                                        implicitHeight: 30
                                        visible: !modelData.isInstalled
                                        enabled: !hubVM.isDownloading
                                        text: i18n.t.hubDownload
                                        onClicked: hubVM.downloadQuant(hubVM.selectedModelId, modelData.filename, modelData.downloadUrl)
                                        background: Rectangle {
                                            radius: 6
                                            color: parent.enabled ? (parent.hovered ? "#b4befe" : theme.accentColor) : theme.borderColor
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
                                        Layout.preferredWidth: 104
                                        implicitHeight: 30
                                        visible: modelData.isInstalled
                                        text: i18n.t.hubUninstall
                                        onClicked: hubVM.uninstallQuant(hubVM.selectedModelId, modelData.filename)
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
                                            horizontalAlignment: Text.AlignHCenter
                                            verticalAlignment: Text.AlignVCenter
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            Layout.topMargin: 12
                            text: i18n.t.hubModelCard
                            color: theme.textSecondary
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                            font.bold: true
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: readmeBlocksCol.implicitHeight + 36
                            radius: 10
                            color: theme.bgSidebar
                            border.color: theme.borderColor
                            border.width: 1

                            ColumnLayout {
                                id: readmeBlocksCol
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 18
                                spacing: 10

                                Repeater {
                                    model: hubVM.readmeBlocks

                                    delegate: Item {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        implicitHeight: modelData.type === "code" ? codeBox.implicitHeight : htmlBlock.implicitHeight

                                        // Bloque de código nativo estilizado
                                        Rectangle {
                                            id: codeBox
                                            visible: modelData.type === "code"
                                            width: parent.width
                                            implicitHeight: codeCol.implicitHeight + 20
                                            radius: 8
                                            color: theme.bgBase
                                            border.color: theme.borderColor
                                            border.width: 1

                                            ColumnLayout {
                                                id: codeCol
                                                anchors.left: parent.left
                                                anchors.right: parent.right
                                                anchors.top: parent.top
                                                anchors.margins: 10
                                                spacing: 6

                                                Text {
                                                    visible: modelData.lang !== undefined && modelData.lang.length > 0
                                                    text: modelData.lang || ""
                                                    color: theme.accentColor
                                                    font.family: theme.monoFontFamily
                                                    font.pixelSize: 10
                                                    font.bold: true
                                                }

                                                TextEdit {
                                                    Layout.fillWidth: true
                                                    text: modelData.content || ""
                                                    textFormat: TextEdit.PlainText
                                                    wrapMode: TextEdit.WrapAnywhere
                                                    readOnly: true
                                                    selectByMouse: true
                                                    color: theme.textPrimary
                                                    selectionColor: theme.accentColor
                                                    selectedTextColor: "#11111b"
                                                    font.family: theme.monoFontFamily
                                                    font.pixelSize: 12
                                                }
                                            }
                                        }

                                        // Bloque HTML ligero (evita el bug de recorte al hacer scroll)
                                        TextEdit {
                                            id: htmlBlock
                                            visible: modelData.type !== "code"
                                            width: parent.width
                                            text: modelData.type !== "code" ? (modelData.content || "") : ""
                                            textFormat: TextEdit.RichText
                                            wrapMode: TextEdit.WordWrap
                                            readOnly: true
                                            selectByMouse: true
                                            color: theme.textPrimary
                                            selectionColor: theme.accentColor
                                            selectedTextColor: "#11111b"
                                            font.family: theme.fontFamily
                                            font.pixelSize: 13
                                            onLinkActivated: (link) => Qt.openUrlExternally(link)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // --- VISTA 3: INSTALADOS ---
        ListView {
            id: installedList
            visible: root.activeTab === 1
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8
            clip: true
            model: hubVM.installedModels
            ScrollBar.vertical: ScrollBar {}

            Text {
                anchors.centerIn: parent
                visible: hubVM.installedModels.length === 0
                text: i18n.t.hubNoInstalled
                color: theme.textSecondary
                font.family: theme.fontFamily
                font.pixelSize: 13
            }

            delegate: Rectangle {
                required property var modelData
                width: installedList.width
                height: 58
                radius: 8
                color: theme.bgSidebar
                border.color: "#a6e3a1"
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 14
                    spacing: 12

                    Rectangle {
                        Layout.preferredWidth: 58
                        Layout.preferredHeight: 24
                        radius: 5
                        color: theme.bgBase
                        Text {
                            anchors.centerIn: parent
                            text: modelData.bitsLabel
                            color: theme.textPrimary
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                            font.bold: true
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: 88
                        Layout.preferredHeight: 24
                        radius: 5
                        color: theme.bgSurface
                        Text {
                            anchors.centerIn: parent
                            text: modelData.quantTag
                            color: theme.accentColor
                            font.family: theme.monoFontFamily
                            font.pixelSize: 11
                            font.bold: true
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Text {
                            text: modelData.filename
                            color: theme.textPrimary
                            font.family: theme.monoFontFamily
                            font.pixelSize: 12
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                        }
                        Text {
                            text: modelData.modelId + "  •  " + modelData.sizeText + "  •  VRAM: ~" + modelData.vramText
                            color: theme.textSecondary
                            font.family: theme.fontFamily
                            font.pixelSize: 11
                        }
                    }

                    Button {
                        text: i18n.t.hubUninstall
                        implicitHeight: 30
                        onClicked: hubVM.uninstallQuant(modelData.modelId, modelData.filename)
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
                            leftPadding: 12
                            rightPadding: 12
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }
        }
    }
}
