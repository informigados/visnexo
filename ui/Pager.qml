import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id:bar
    required property var host
    required property var records
    required property var view
    property string suffix:""
    property int page:0
    readonly property int limit:[10,25,50][size.currentIndex] || 10
    readonly property int pages:Math.max(1,Math.ceil(records.length/limit))
    readonly property var items:records.slice(page*limit,(page+1)*limit)
    onPagesChanged:page=Math.min(page,pages-1)
    onPageChanged:view.positionViewAtBeginning()
    visible:records.length>10
    Layout.fillWidth:true
    spacing:8
    Label {
        text:(bar.page*bar.limit+1)+"–"+Math.min((bar.page+1)*bar.limit,bar.records.length)+qsTr(" de ")+bar.records.length+qsTr(" itens")
        color:bar.host.muted
    }
    Item { Layout.fillWidth:true }
    Label { text:qsTr("Por página"); color:bar.host.muted }
    Choice { id:size; Accessible.name:qsTr("Itens por página"); model:[10,25,50]; implicitWidth:80; onActivated:bar.page=0 }
    AppButton { theme:bar.host; text:"Anterior"; Accessible.name:qsTr("Página anterior"); compact:true; enabled:bar.page>0; onClicked:bar.page-- }
    Label { text:qsTr("Página ")+(bar.page+1)+qsTr(" de ")+bar.pages; font.weight:Font.DemiBold; color:bar.host.ink }
    AppButton { theme:bar.host; objectName:"next"+bar.suffix; text:"Próxima"; Accessible.name:qsTr("Próxima página"); compact:true; enabled:bar.page+1<bar.pages; onClicked:bar.page++ }
}