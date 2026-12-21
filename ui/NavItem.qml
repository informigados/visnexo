import QtQuick
import QtQuick.Controls

Button {
    id:tab
    required property var theme
    required property bool selected
    property bool horizontal:false
    property string glyph:text
    hoverEnabled:true
    focusPolicy:Qt.StrongFocus
    readonly property string accessibleTitle:qsTr(text)
    Accessible.name:accessibleTitle
    Accessible.role:Accessible.PageTab
    Accessible.selected:selected
    implicitHeight:horizontal ? 42:56
    implicitWidth:horizontal ? title.implicitWidth+49:Math.max(54,title.implicitWidth+8)
    padding:0
    background:Rectangle {
        radius:9
        color:tab.selected ? tab.theme.wash : tab.hovered || tab.down ? tab.theme.hoverFill : tab.theme.surface
        border.width:tab.visualFocus ? 2:0
        border.color:tab.theme.focusRing
        Behavior on color { enabled:tab.hovered && !tab.selected;ColorAnimation {duration:80} }
        Rectangle {
            anchors.horizontalCenter:parent.horizontalCenter;anchors.bottom:parent.bottom
            width:24;height:3;radius:1.5
            color:tab.theme.green;visible:tab.selected
        }
    }
    contentItem:Item {
        Grid {
            columns:tab.horizontal ? 2:1
            columnSpacing:7;rowSpacing:2
            anchors.centerIn:parent
            horizontalItemAlignment:Grid.AlignHCenter
            verticalItemAlignment:Grid.AlignVCenter
            SymbolIcon {glyph:tab.glyph;ink:tab.selected ? tab.theme.green:tab.theme.ink;side:19}
            Text {
                id:title
                text:tab.accessibleTitle; color:tab.selected ? tab.theme.green : tab.theme.ink
                font.family:tab.theme.interfaceFont;font.pixelSize:tab.horizontal ? 14:tab.theme.availableWidth<930 ? 12:13
                font.weight:tab.selected ? Font.Bold : Font.Medium
                Accessible.ignored:true
            }
        }
    }
}
