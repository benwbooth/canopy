import QtQuick
import QtQuick.Controls.Basic

CheckBox {
    id: c
    property string tip: ""
    property var nextCheckState: null
    hoverEnabled: true
    spacing: 8
    indicator: Rectangle {
        x: c.leftPadding
        anchors.verticalCenter: parent.verticalCenter
        width: 16; height: 16; radius: 4
        color: (c.checked || c.checkState === 1 || c.checkState === 2) ? Theme.accent : Theme.field
        border.width: (c.checked || c.checkState === 1 || c.checkState === 2) ? 0 : 1
        border.color: Theme.separator
        GLabel {
            anchors.centerIn: parent
            text: c.checkState === 1 ? "−" : "✓"
            color: "white"
            visible: c.checked || c.checkState === 1 || c.checkState === 2
            font.pixelSize: 12
        }
    }
    contentItem: GLabel {
        leftPadding: c.indicator.width + c.spacing
        text: c.text
        wrapMode: Text.Wrap
        elide: Text.ElideNone
    }
    GTip { visible: c.hovered && c.tip !== ""; text: c.tip }
}
