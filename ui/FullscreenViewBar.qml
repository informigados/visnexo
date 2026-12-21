import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id:bar
    required property var host
    required property var filters
    required property int effect
    required property bool processed
    required property bool filtering
    property string channelLabel:""
    property bool aiAvailable:false
    property bool aiSelected:false
    signal variantRequested()
    signal effectSelected(int index)
    signal aiRequested()
    implicitWidth:controls.implicitWidth+16
    height:controls.implicitHeight+12
    color:host.surface
    border.color:host.line
    radius:8

    RowLayout {
        id:controls
        anchors.fill:parent
        anchors.margins:6
        anchors.leftMargin:8
        anchors.rightMargin:8
        spacing:6
        Label {
            visible:bar.channelLabel.length>0
            text:bar.channelLabel
            color:bar.host.muted
            font.bold:true
        }
        AppButton {
            theme:bar.host
            text:bar.processed ? "Processada":"Original"
            glyph:"Comparar"
            selected:bar.processed
            implicitHeight:34
            enabled:bar.filtering
            Accessible.description:bar.aiSelected ? qsTr("Alternar o fundo da vista de IA") : qsTr("Alternar entre Original e Processada")
            onClicked:bar.variantRequested()
        }
        AppButton {
            theme:bar.host
            visible:bar.aiAvailable
            text:qsTr("IA local")
            glyph:"IA"
            compact:true
            selected:bar.aiSelected
            implicitHeight:34
            onClicked:bar.aiRequested()
        }
        Choice {
            objectName:bar.objectName+"Filter"
            visible:bar.processed && bar.filtering
            implicitWidth:248
            implicitHeight:34
            model:bar.filters
            currentIndex:bar.effect
            Accessible.name:qsTr("Filtro visual da imagem processada")
            onActivated:bar.effectSelected(currentIndex)
        }
    }
}
