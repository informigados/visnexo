import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id:bar
    required property var host
    property string kind:"info"
    property string message:""
    readonly property string heading:kind==="error" ? qsTr("Erro") : kind==="warning" ? qsTr("Atenção") : kind==="success" ? qsTr("Concluído") : qsTr("Informação")
    readonly property color tone:host.tone(kind)
    property var backlog:[]
    parent:Overlay.overlay
    width:Math.min(540,host.width-36)
    padding:14
    x:(host.width-width)/2
    y:host.height-height-18
    closePolicy:Popup.NoAutoClose
    modal:false
    focus:false
    function notify(text,severity){
        if(!text)return
        if(visible && text===message){timeout.restart();return}
        if(visible && (kind==="error" || kind==="warning") && severity!=="error"){
            backlog=backlog.slice(-3).concat([{text:text,severity:severity}])
            return
        }
        kind=severity
        message=text
        open()
        timeout.restart()
    }
    function clear(){backlog=[];close()}
    onClosed:{
        timeout.stop()
        if(backlog.length){
            let next=backlog[0]
            backlog=backlog.slice(1)
            notify(next.text,next.severity)
        }
    }
    Timer {
        id:timeout
        interval:bar.kind==="error" ? 11000 : bar.kind==="warning" ? 8500:5000
        onTriggered:{if(pointer.hovered || dismiss.activeFocus)restart();else bar.close()}
    }
    background:Rectangle {
        radius:10;color:bar.host.toneFill(bar.kind)
        border.color:bar.tone
        HoverHandler {id:pointer}
    }
    contentItem:RowLayout {
        spacing:12
        Accessible.role:Accessible.AlertMessage
        Accessible.name:bar.heading+". "+qsTr(bar.message)
        SymbolIcon {
            Layout.preferredHeight:22;Layout.preferredWidth:22
            glyph:bar.kind==="warning" ? "Aviso" : bar.kind==="success" ? "Sucesso" : bar.kind==="error" ? "Erro":"Sobre"
            ink:bar.tone
        }
        ColumnLayout {
            Layout.fillWidth:true;spacing:3
            Label {text:bar.heading;color:bar.tone;font.bold:true}
            Label {
                text:qsTr(bar.message);textFormat:Text.PlainText;Layout.fillWidth:true
                wrapMode:Text.Wrap;color:bar.host.ink
            }
        }
        AppButton { id:dismiss; theme:bar.host;compact:true;flatStyle:true;text:"Fechar aviso";glyph:"Fechar";onClicked:bar.close() }
    }
    enter:Transition { NumberAnimation {property:"opacity";from:0;to:1;duration:120} }
}
