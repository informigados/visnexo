import QtQuick
import QtQuick.Controls

TextField {
    id:field
    implicitHeight:38
    leftPadding:38;rightPadding:10
    Accessible.name:placeholderText
    selectByMouse:true
    background:Rectangle {
        radius:7
        color:field.palette.window
        border.color:field.activeFocus ? field.palette.link:field.palette.mid
        border.width:field.activeFocus ? 2:1
        SymbolIcon {anchors.verticalCenter:parent.verticalCenter;x:11;glyph:"Buscar";ink:field.palette.placeholderText}
    }
}