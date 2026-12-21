import QtQuick
import QtQuick.Controls

CheckBox {
    id:box
    required property var batch
    required property var entry
    implicitWidth:38
    implicitHeight:38
    focusPolicy:Qt.StrongFocus
    checked:batch.has(entry)
    indicator:Rectangle {
        x:Math.round((box.width-width)/2); y:Math.round((box.height-height)/2)
        width:21; height:21; radius:5
        color:box.checked ? box.batch.host.green : box.hovered ? box.batch.host.wash : box.batch.host.surface
        border.width:box.visualFocus ? 2:1
        border.color:box.checked || box.hovered ? box.batch.host.green : box.batch.host.muted
        Rectangle {
            visible:box.visualFocus
            anchors.fill:parent; anchors.margins:-4; radius:8; color:"transparent"
            border.width:2; border.color:box.batch.host.info
        }
        Text {
            anchors.centerIn:parent; visible:box.checked
            color:box.batch.host.surface; font.family:box.batch.host.interfaceFont; font.pixelSize:15; font.bold:true
            text:"✓"
        }
    }
    Accessible.name:qsTr("Selecionar ")+(entry.title || entry.name || entry.text || entry.time || entry.id || entry.key || "item")
    onClicked:batch.toggle(entry)
}
