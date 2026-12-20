import QtQuick
import QtQuick.Controls

CheckBox {
    id:box
    hoverEnabled:true
    focusPolicy:Qt.StrongFocus
    spacing:8
    padding:5
    indicator:Rectangle {
        implicitWidth:20;implicitHeight:20
        x:box.leftPadding;y:Math.round((box.height-height)/2)
        radius:5
        border.color:box.checked || box.hovered ? box.palette.highlight : box.palette.mid
        color:box.checked ? box.palette.highlight:box.palette.window
        SymbolIcon {anchors.centerIn:parent;glyph:"Check";side:16;ink:box.palette.highlightedText;visible:box.checked}
        Rectangle {
            anchors.fill:parent;anchors.margins:-4;radius:8
            visible:box.visualFocus;color:"transparent";border.width:2;border.color:box.palette.link
        }
    }
}