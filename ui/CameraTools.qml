import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id:tools
    required property var host
    required property var tile
    required property var recorder
    required property var gallery
    required property var picture
    required property var selector
    signal configureSource()
    signal configureAnalysis()
    parent:Overlay.overlay
    width:Math.min(438,host.width-28)
    height:Math.min(host.height-20,body.implicitHeight+2*padding)
    onHeightChanged:if(opened)y=Math.max(8,Math.min(y,host.height-height-8))
    padding:16
    margins:8
    modal:false
    focus:true
    objectName:"cameraTools"+tile.index
    readonly property bool live:!!tile.state.running && !!tile.state.frames && !tile.stalled
    readonly property var info:tile.streamInfo
    readonly property bool adjustable:info.items.length>1
    readonly property bool motor:tile.canPan || tile.canZoom
    function showAt(button){
        const pos=button.mapToItem(parent,button.width,button.height)
        x=Math.max(10,Math.min(pos.x-width,host.width-width-10))
        y=Math.max(10,Math.min(pos.y+4,host.height-height-10))
        open()
    }
    function move(direction){
        if(!tile.channel.ptz(direction))host.alert("Confira a conexão e a máscara de privacidade.")
    }
    background:Rectangle {radius:12;color:tools.host.surface;border.color:tools.host.line}
    component Btn:AppButton {theme:tools.host;implicitHeight:34}
    component Motor:Btn {
        required property string command
        compact:true
        enabled:tools.live && !tools.info.busy && !tools.tile.motorBusy && (command==="stop" ||
            (!tools.tile.masked && ((command==="in" || command==="out") ? tools.tile.canZoom : tools.tile.canPan)))
        onClicked:tools.move(command)
    }
    contentItem:ScrollView {
        clip:true
        contentWidth:availableWidth
        contentHeight:body.implicitHeight
        ScrollBar.horizontal.policy:ScrollBar.AlwaysOff
        ColumnLayout {
        id:body
        width:tools.availableWidth-8
        spacing:9
        RowLayout {
            Label {
                text:"C"+(tools.tile.index+1)+"  ·  "+(tools.tile.registered || tools.tile.title)
                font.bold:true;font.pixelSize:16;Layout.fillWidth:true;elide:Text.ElideRight;textFormat:Text.PlainText
            }
            Btn {text:"Ocultar";glyph:"Fechar";onClicked:tools.close()}
        }
        RowLayout {
            Btn {text:"Fonte";glyph:"Menu";Layout.fillWidth:true;onClicked:{tools.close();tools.configureSource()}}
            Btn {text:"Ajustes";Layout.fillWidth:true;onClicked:{tools.close();tools.configureAnalysis()}}
            Btn {text:tools.tile.ai ? "IA ligada":"Ativar IA";glyph:"IA";selected:tools.tile.ai;onClicked:tools.tile.toggleAI()}
        }
        Rectangle {Layout.fillWidth:true;height:1;color:tools.host.line}
        Label {text:qsTr("Imagem recebida  ·  ")+(tools.tile.state.frames ? tools.tile.state.inputResolution : qsTr("Sem imagem"));font.bold:true}
        RowLayout {
            visible:tools.adjustable
            Label {text:tools.info.usb ? qsTr("Câmera USB"):qsTr("Perfil ONVIF");Layout.preferredWidth:100}
            Choice {
                id:sourceQuality
                objectName:"sourceQuality"+tools.tile.index
                Layout.fillWidth:true;implicitWidth:155
                model:tools.info.items
                currentIndex:tools.info.index
                enabled:tools.live && !tools.info.busy && !tools.tile.active && !tools.tile.motorBusy
                Accessible.name:qsTr("Resolução da fonte")
                onActivated:{
                    const choice=currentIndex
                    currentIndex=Qt.binding(()=>tools.info.index)
                    if(choice!==tools.info.index && !tools.tile.channel.switchQuality(choice))
                        tools.host.alert("Aguarde o canal ficar disponível para trocar a resolução.","warning")
                }
            }
        }
        RowLayout {
            Label {text:qsTr("Prévia local");Layout.preferredWidth:tools.adjustable ? 100:88}
            Choice {
                id:quality
                objectName:"previewQuality"+tools.tile.index
                model:["Nativa","SD · 640 px","HD · 1280 px","Full HD · 1920 px","UHD · 3840 px"]
                Layout.fillWidth:true
                currentIndex:tools.tile.quality
                Accessible.name:qsTr("Limite do lado maior da imagem exibida")
                onActivated:tools.tile.quality=currentIndex
            }
            Btn {text:"Preencher";compact:true;selected:tools.picture.crop;onClicked:{tools.picture.crop=!tools.picture.crop;tools.picture.panX=0;tools.picture.panY=0}}
            Btn {text:"Restaurar";compact:true;onClicked:tools.picture.reset()}
        }
        Label {
            Layout.fillWidth:true;wrapMode:Text.WordWrap;color:tools.info.busy || tools.tile.active ? tools.host.warning:tools.host.info;font.pixelSize:13
            text:tools.info.busy ? qsTr("Verificando a nova imagem. A transmissão pode pausar por alguns segundos.") :
                tools.adjustable && tools.tile.active ? qsTr("A gravação mantém a fonte atual. A prévia pode ser alterada.") :
                tools.adjustable ? qsTr("A fonte afeta a análise e a gravação. A prévia ajusta apenas a tela.") :
                qsTr("A prévia altera apenas a tela. Esta fonte não oferece outros perfis compatíveis.")
        }
        RowLayout {
            Btn {text:"Foto";glyph:"Capturas";enabled:!!tools.tile.state.frames && !tools.gallery.saving
                onClicked:tools.gallery.capture(tools.tile.index,tools.selector.currentIndex===1 && tools.tile.filtering)}
            Btn {text:"15 s";glyph:"Clipe";enabled:tools.live && !tools.info.busy && !tools.tile.active;onClicked:tools.recorder.quick(tools.tile.index,true)}
            Btn {text:tools.tile.active ? "Finalizar":"Gravar";Layout.fillWidth:true
                glyph:tools.tile.active ? "Parar":"Gravações";primary:!tools.tile.active;danger:tools.tile.active
                enabled:tools.tile.active || (tools.live && !tools.info.busy)
                onClicked:tools.recorder.quick(tools.tile.index,false)}
        }
        Label {
            Layout.fillWidth:true;elide:Text.ElideMiddle;font.pixelSize:13;color:tools.tile.active ? tools.host.success:tools.host.muted
            text:tools.tile.active ? tools.host.statusText(tools.tile.recordStatus) :
                qsTr("Gravação manual da original  ·  ")+(tools.recorder.folder.toString() || qsTr("Escolha a pasta ao iniciar"))
        }
        Rectangle {Layout.fillWidth:true;height:1;color:tools.host.line}
        Label {
            Layout.fillWidth:true;wrapMode:Text.WordWrap
            text:!tools.motor ? qsTr("PTZ físico indisponível neste perfil") : tools.tile.masked ? qsTr("PTZ bloqueado pela máscara de privacidade") :
                tools.tile.motorBusy ? qsTr("Aguardando a câmera…") : qsTr("PTZ físico  ·  ajuste por toque")
            color:!tools.motor ? tools.host.muted : tools.tile.masked ? tools.host.warning:tools.host.info
        }
        RowLayout {
            visible:tools.motor;Layout.alignment:Qt.AlignHCenter
            Motor {text:qsTr("Esquerda");glyph:"Anterior";command:"left"}
            Motor {text:"Subir";command:"up"}
            Motor {text:"Parar";command:"stop";danger:true}
            Motor {text:"Descer";command:"down"}
            Motor {text:qsTr("Direita");glyph:"Próxima";command:"right"}
            Motor {text:qsTr("Zoom físico −");glyph:"Reduzir";command:"out"}
            Motor {text:qsTr("Zoom físico +");glyph:"Aproximar";command:"in"}
        }
        }
    }
}