// ============================================================================
// ARCHIVO: src/ui/qml/components/NavButton.qml
// RESPONSABILIDAD ÚNICA (SRP): Botón de navegación lateral con indicador activo
// e icono vectorial.
// ============================================================================
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    Layout.fillWidth: true
    Layout.preferredHeight: 40
    radius: 8

    // --- SECCIÓN 1: API PÚBLICA DEL COMPONENTE ---
    property string text: ""
    property string iconName: ""
    property string icon: ""
    property bool isActive: false
    signal clicked()

    // Color de fondo reactivo según estado activo o hover
    color: root.isActive
           ? theme.bgSurface
           : (mouseArea.containsMouse ? Qt.rgba(1, 1, 1, 0.04) : "transparent")
    border.color: root.isActive ? theme.borderColor : "transparent"
    border.width: root.isActive ? 1 : 0

    Behavior on color { ColorAnimation { duration: 120 } }

    // --- SECCIÓN 2: BARRA INDICADORA IZQUIERDA (ACTIVO) ---
    Rectangle {
        visible: root.isActive
        width: 3
        height: 18
        radius: 2
        color: theme.accentColor
        anchors.left: parent.left
        anchors.leftMargin: 4
        anchors.verticalCenter: parent.verticalCenter
    }

    // --- SECCIÓN 3: CONTENIDO (ICONO + TEXTO) ---
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 12
        spacing: 12

        Icon {
            iconName: root.iconName !== "" ? root.iconName : root.icon
            iconColor: root.isActive ? theme.accentColor : theme.textSecondary
            iconSize: 16
            Layout.alignment: Qt.AlignVCenter
        }

        Text {
            text: root.text
            color: root.isActive ? theme.textPrimary : theme.textSecondary
            font.family: theme.fontFamily
            font.pixelSize: 13
            font.bold: root.isActive
            elide: Text.ElideRight
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
        }
    }

    // --- SECCIÓN 4: INTERACCIÓN DE RATÓN ---
    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
