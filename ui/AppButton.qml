import QtQuick
import QtQuick.Controls
import "Icons.js" as Icons

Button {
    id:btn
    required property var theme
    property bool primary:false
    property bool selected:false
    property bool flatStyle:false
    property bool compact:false
    property bool danger:false
    property string glyph:text
    readonly property bool hasIcon:Icons.path(glyph)!==""
    readonly property bool iconOnly:compact && hasIcon
    readonly property color accent:!enabled ? theme.muted : danger ? theme.danger :
        primary ? theme.actionInk : selected ? theme.green : theme.ink
    implicitHeight:38
    implicitWidth:iconOnly ? 40 : caption.implicitWidth+(hasIcon ? 45:22)
    padding:0
    hoverEnabled:true
    focusPolicy:Qt.StrongFocus
    property bool translateCaption:true
    readonly property string translated:translateCaption ? qsTr(text):text
    Accessible.name:translated
    Accessible.description:selected ? qsTr("Selecionado") : ""
    ToolTip.visible:enabled && (hovered || visualFocus) && (iconOnly || caption.truncated)
    ToolTip.delay:350
    ToolTip.text:translated
    background:Rectangle {
        radius:8
        color:!btn.enabled ? (btn.flatStyle ? "transparent":btn.theme.disabledFill) :
              btn.danger ? (btn.hovered || btn.down ? btn.theme.dangerWash:btn.theme.surface) :
              btn.primary ? (btn.down || btn.hovered ? btn.theme.actionHover:btn.theme.action) :
              btn.selected ? btn.theme.wash : btn.hovered || btn.down ? btn.theme.hoverFill :
              btn.flatStyle ? "transparent":btn.theme.surface
        border.width:btn.visualFocus ? 2:1
        border.color:btn.visualFocus ? btn.theme.focusRing : btn.down ? btn.theme.green :
            btn.selected ? btn.theme.green : btn.flatStyle || btn.primary ? "transparent" :
            btn.hovered ? btn.theme.edge : btn.theme.line
        Behavior on color {enabled:btn.hovered; ColorAnimation {duration:80}}
    }
    contentItem:Item {
        Row {
            anchors.centerIn:parent
            spacing:6
            SymbolIcon {glyph:btn.glyph;ink:btn.accent;anchors.verticalCenter:parent.verticalCenter}
            Text {
                id:caption
                visible:!btn.iconOnly
                width:Math.max(0,Math.min(implicitWidth,btn.width-(btn.hasIcon ? 34:10)))
                elide:Text.ElideRight
                anchors.verticalCenter:parent.verticalCenter
                text:btn.translated;textFormat:Text.PlainText
                color:btn.accent
                font.family:btn.theme.interfaceFont;font.pixelSize:14;font.weight:Font.DemiBold
                Accessible.ignored:true
            }
        }
    }
}
