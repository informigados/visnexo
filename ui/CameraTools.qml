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
    property bool processed:false
    property var visualFilters:[]
    property int visualFilter:0
    property bool ptzOnly:false
    property string controlKey:String(tile.index)
    property point ptzPosition:Qt.point(-1,-1)
    signal configureSource()
    signal configureAnalysis()
    signal variantRequested()
    signal effectSelected(int index)
    parent:Overlay.overlay
    width:Math.min(438,host.width-28)
    height:Math.min(host.height-20,body.implicitHeight+2*padding)
    onHeightChanged:if(opened)place(x,y)
    padding:16
    margins:8
    modal:false
    focus:true
    closePolicy:ptzOnly ? Popup.CloseOnEscape:Popup.CloseOnEscape | Popup.CloseOnPressOutside
    objectName:"cameraTools"+tile.index
    readonly property bool live:!!tile.state.running && !!tile.state.frames && !tile.stalled
    readonly property var info:tile.streamInfo
    readonly property bool adjustable:info.items.length>1
    readonly property bool motor:tile.canPan || tile.canZoom
    function place(left,top){
        x=Math.max(8,Math.min(left,parent.width-width-8))
        y=Math.max(8,Math.min(top,parent.height-height-8))
    }
    function showAt(button,motorOnly){
        ptzOnly=!!motorOnly
        const pos=button.mapToItem(parent,button.width,button.height)
        if(ptzOnly && ptzPosition.x>=0)place(ptzPosition.x,ptzPosition.y)
        else if(ptzOnly)place(pos.x+12,12)
        else place(pos.x-width,pos.y+4)
        open()
    }
    Connections {
        target:tools.parent
        function onWidthChanged(){if(tools.opened)tools.place(tools.x,tools.y)}
        function onHeightChanged(){if(tools.opened)tools.place(tools.x,tools.y)}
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
                text:tools.ptzOnly ? qsTr("Controles de PTZ físico")+" · C"+(tools.tile.index+1) :
                     "C"+(tools.tile.index+1)+"  ·  "+tools.tile.title
                font.bold:true;font.pixelSize:16;Layout.fillWidth:true;elide:Text.ElideRight;textFormat:Text.PlainText
                Layout.preferredHeight:34
                verticalAlignment:Text.AlignVCenter
                objectName:"cameraToolsDrag"+tools.controlKey
                ToolTip.visible:grip.containsMouse && !grip.pressed
                ToolTip.delay:450
                ToolTip.text:qsTr("Arraste para mover o painel")
                MouseArea {
                    id:grip
                    anchors.fill:parent
                    hoverEnabled:true
                    preventStealing:true
                    cursorShape:pressed ? Qt.ClosedHandCursor:Qt.SizeAllCursor
                    property point start
                    property point pressPoint
                    onPressed:mouse=>{
                        start=Qt.point(tools.x,tools.y)
                        pressPoint=mapToItem(tools.parent,mouse.x,mouse.y)
                    }
                    onPositionChanged:mouse=>{
                        if(!pressed)return
                        const pos=mapToItem(tools.parent,mouse.x,mouse.y)
                        tools.place(start.x+pos.x-pressPoint.x,start.y+pos.y-pressPoint.y)
                        if(tools.ptzOnly)tools.ptzPosition=Qt.point(tools.x,tools.y)
                    }
                }
            }
            Btn {text:"Ocultar";glyph:"Fechar";onClicked:tools.close()}
        }
        ColumnLayout {
        visible:!tools.ptzOnly
        Layout.fillWidth:true
        spacing:9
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
                objectName:"sourceQuality"+tools.controlKey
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
            visible:tools.visualFilters.length>0
            Btn {
                text:tools.processed ? "Processada":"Original"
                glyph:"Olho"
                Accessible.description:qsTr("Alternar entre Original e Processada")
                onClicked:tools.variantRequested()
            }
            Choice {
                Layout.fillWidth:true
                model:tools.visualFilters
                currentIndex:tools.visualFilter
                enabled:tools.processed
                Accessible.name:qsTr("Filtro visual")
                onActivated:tools.effectSelected(currentIndex)
            }
        }
        RowLayout {
            Label {text:qsTr("Prévia local");Layout.preferredWidth:tools.adjustable ? 100:88}
            Choice {
                id:quality
                objectName:"previewQuality"+tools.controlKey
                model:["Nativa","SD · 640 px","HD · 1280 px","Full HD · 1920 px","UHD · 3840 px"]
                Layout.fillWidth:true
                currentIndex:tools.tile.quality
                Accessible.name:qsTr("Limite do lado maior da imagem exibida")
                onActivated:tools.tile.quality=currentIndex
            }
            Btn {text:"Preencher";compact:true;enabled:!!tools.picture;selected:!!tools.picture?.crop;onClicked:{tools.picture.crop=!tools.picture.crop;tools.picture.panX=0;tools.picture.panY=0}}
            Btn {text:"Restaurar";compact:true;enabled:!!tools.picture;onClicked:tools.picture.reset()}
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
                onClicked:tools.gallery.capture(tools.tile.index,tools.processed && tools.tile.filtering)}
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
        }
        Label {
            Layout.fillWidth:true;wrapMode:Text.WordWrap
            text:!tools.motor ? qsTr("PTZ físico indisponível neste perfil. Abra um perfil ONVIF compatível em Fonte.") : tools.tile.masked ? qsTr("PTZ bloqueado pela máscara de privacidade") :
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
        CheckField {
            visible:tools.tile.canPan
            enabled:!tools.tile.motorBusy
            text:qsTr("Inverter esquerda e direita")
            checked:tools.tile.channel.ptzPanInverted
            onToggled:tools.tile.channel.ptzPanInverted=checked
        }
        }
    }
}
