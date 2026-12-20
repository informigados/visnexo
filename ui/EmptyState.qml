import QtQuick
import QtQuick.Controls

Column {
    id:empty
    required property var theme
    required property string glyph
    required property string heading
    required property string hint
    anchors.centerIn:parent
    width:Math.min(410,Math.max(0,parent.width-36))
    spacing:9
    Rectangle {
        visible:empty.parent.height>=165
        width:54;height:54;radius:16
        anchors.horizontalCenter:parent.horizontalCenter
        color:empty.theme.wash
        SymbolIcon {anchors.centerIn:parent;glyph:empty.glyph;side:27;ink:empty.theme.green}
    }
    Label {
        width:parent.width;text:empty.heading;font.pixelSize:17;font.weight:Font.DemiBold
        color:empty.theme.ink;horizontalAlignment:Text.AlignHCenter;wrapMode:Text.Wrap
    }
    Label {
        visible:empty.parent.height>85
        width:parent.width;text:empty.hint;horizontalAlignment:Text.AlignHCenter
        color:empty.theme.muted;wrapMode:Text.Wrap
    }
}