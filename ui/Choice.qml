import QtQuick
import QtQuick.Controls

ComboBox {
    id:box
    property bool translateOptions:true
    property var optionLabel:null
    property int popupWidth:width
    popup.width:popupWidth
    popup.x:width-popupWidth
    displayText:translateOptions ? qsTr(currentText):currentText
    hoverEnabled:true
    implicitHeight:38
    implicitWidth:Math.max(100,implicitContentWidth+leftPadding+rightPadding)
    leftPadding:11
    rightPadding:31
    focusPolicy:Qt.StrongFocus
    delegate:ItemDelegate {
        id:option
        required property int index
        required property var model
        objectName:box.objectName ? box.objectName+"Option"+index : ""
        width:ListView.view.width
        implicitHeight:Math.max(36,implicitContentHeight+12)
        readonly property bool current:box.currentIndex===index
        highlighted:box.highlightedIndex===index
        hoverEnabled:box.hoverEnabled
        text:box.optionLabel ? box.optionLabel(String(model[box.textRole]),index):box.translateOptions ? qsTr(String(model[box.textRole])):model[box.textRole]
        Accessible.selected:current
        leftPadding:10
        rightPadding:current ? 30:10
        contentItem:Text {
            id:caption
            text:option.text
            textFormat:Text.PlainText
            font.family:box.font.family
            font.pixelSize:box.font.pixelSize
            font.weight:option.current ? Font.DemiBold:Font.Normal
            verticalAlignment:Text.AlignVCenter
            elide:Text.ElideRight
            color:option.highlighted ? box.palette.highlightedText:box.palette.text
        }
        background:Rectangle {
            color:option.highlighted ? box.palette.highlight:box.palette.button
            SymbolIcon {
                anchors.right:parent.right
                anchors.rightMargin:9
                anchors.verticalCenter:parent.verticalCenter
                visible:option.current
                glyph:"Check";side:16
                ink:option.highlighted ? box.palette.highlightedText:box.palette.highlight
            }
        }
        ToolTip.visible:highlighted && caption.truncated && box.popup.visible
        ToolTip.text:text
        ToolTip.delay:450
    }
    indicator:SymbolIcon {
        x:box.width-width-9; y:Math.round((box.height-height)/2)
        glyph:box.down ? "Subir":"Descer";side:16
        ink:box.enabled ? box.palette.text : box.palette.placeholderText
    }
    background:Rectangle {
        radius:7
        color:box.enabled ? box.palette.base:box.palette.window
        border.width:box.visualFocus ? 2:1
        border.color:box.visualFocus || box.down ? box.palette.link : box.hovered ? box.palette.text : box.palette.mid
    }
    ToolTip.text:displayText
    ToolTip.visible:(hovered || visualFocus) && !down && displayText.length>0 && contentItem.implicitWidth>availableWidth
    ToolTip.delay:450
}
