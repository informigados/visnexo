import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "." as Visnexo
import QtQuick.Dialogs

ColumnLayout {
    id:library
    required property var host
    Clip { id:clip; parent:Overlay.overlay; host:library.host; objectName:"clipDialog" }
    RecordingTimeline {
        id:timeline
        objectName:"recordingTimeline"
        parent:Overlay.overlay
        host:library.host
        onPlaySegment:(file,frame)=>clip.showAt(file,frame)
    }
    Dialog {
        id:calendar
        parent:Overlay.overlay
        property date month:new Date()
        modal:true; anchors.centerIn:parent; width:410; height:390
        contentItem:ColumnLayout {
            RowLayout {
                Btn { text:"Anterior"; compact:true; onClicked:calendar.month=new Date(calendar.month.getFullYear(),calendar.month.getMonth()-1,1) }
                Label { text:calendar.month.toLocaleDateString(Qt.locale(languages.code.replace("-","_")),"MMMM yyyy"); Layout.fillWidth:true; horizontalAlignment:Text.AlignHCenter }
                Btn { text:"Próxima"; compact:true; onClicked:calendar.month=new Date(calendar.month.getFullYear(),calendar.month.getMonth()+1,1) }
            }
            DayOfWeekRow { locale:Qt.locale(languages.code.replace("-","_")); Layout.fillWidth:true }
            MonthGrid {
                locale:Qt.locale(languages.code.replace("-","_"))
                Layout.fillHeight:true; Layout.fillWidth:true
                month:calendar.month.getMonth(); year:calendar.month.getFullYear()
                onClicked:date=>{ search.text=Qt.formatDate(date,"yyyy-MM-dd");calendar.close() }
            }
            Btn { text:"Todas as datas"; glyph:"Restaurar"; onClicked:{search.clear();calendar.close()} }
        }
    }
    property var files:[]
    property url currentFile
    property url folder:studio.recordingFolder(false)
    property url secondaryFolder:studio.recordingFolder(true)
    property int copyStatus:0
    function openEvent(key){
        const result=studio.recordingForEvent(key)
        if(result.state==="ready"){clip.showAt(result.url,result.frame);return}
        const messages={
            legacy:qsTr("Este evento foi salvo antes do vínculo com gravações."),
            missing:qsTr("Nenhum trecho finalizado cobre o momento do evento."),
            offline:qsTr("O trecho está registrado, mas o arquivo está indisponível."),
            ambiguous:qsTr("Mais de um trecho corresponde ao evento. Confira as gravações da sessão.")
        }
        host.alert(messages[result.state] || qsTr("Não foi possível consultar a gravação do evento."),"warning")
    }
    property var spaceByFolder:({})
    property var warnedVolumes:({})
    property int activeCount:0
    function spaceText(folder){
        const data=spaceByFolder[folder.toString()]
        if(!data || data.free===undefined)return qsTr("Espaço disponível desconhecido")
        const locale=Qt.locale(languages.code.replace("-","_"))
        return qsTr("%1 GiB livres de %2 GiB neste volume")
            .arg((data.free/1073741824).toLocaleString(locale,"f",1))
            .arg((data.total/1073741824).toLocaleString(locale,"f",1))
    }
    function refreshSpace(){
        const next={}
        const warned={}
        const destinations=[folder,secondaryFolder]
        for(let i=0;i<recorders.count;i++){
            const control=recorders.itemAt(i)
            if(control?.active)destinations.push(control.writingTo,control.writingSecondary)
        }
        for(const dest of destinations){
            const key=dest.toString()
            if(!key || next[key])continue
            const data=studio.recordingSpace(dest)
            next[key]=data
            if(data.low && !warned[data.volume]){
                warned[data.volume]=true
                if(!warnedVolumes[data.volume])host.alert(qsTr("Pouco espaço para gravações no volume %1.").arg(data.volume),"warning")
            }
        }
        spaceByFolder=next
        warnedVolumes=warned
    }
    Timer {interval:15000;repeat:true;triggeredOnStart:true;running:library.visible || library.activeCount>0;onTriggered:library.refreshSpace()}
    function chooseFolder(value,secondary){
        if(!studio.saveRecordingFolder(value,secondary)){
            host.alert("Escolha uma pasta existente e diferente do outro destino.","warning")
            return false
        }
        if(secondary){
            secondaryFolder=value
            copyStatus=0
        } else {
            folder=value
            files=[]
            reload()
        }
        refreshSpace()
        return true
    }
    property bool busy:false
    property int pendingChannel:-1
    property string pendingSession:""
    property bool pendingShort:false
    property bool pendingManual:true
    function quick(index,shortClip){
        const control=recorders.itemAt(index)
        if(!control || pendingChannel>=0)return
        if(control.active){control.finish();return}
        if(!control.live || !control.session){host.alert("Aguarde uma imagem da fonte.");return}
        if(folder.toString()){control.start(true,shortClip);return}
        chooseStartFolder(control,true,shortClip)
    }
    function chooseStartFolder(control,manual,shortClip){
        if(pendingChannel>=0)return
        pendingChannel=control.index;pendingShort=shortClip;pendingManual=manual;pendingSession=control.session
        quickFolder.open()
    }
    FolderDialog {
        id:quickFolder
        title:qsTr("Escolha a pasta para iniciar a gravação")
        onRejected:library.pendingChannel=-1
        onAccepted:{
            const control=recorders.itemAt(library.pendingChannel)
            library.pendingChannel=-1
            if(!control || !control.live || control.session!==library.pendingSession || control.active){
                library.host.alert("A fonte mudou. Confira o canal antes de gravar.")
                return
            }
            if(library.chooseFolder(selectedFolder,false))control.start(library.pendingManual,library.pendingShort)
        }
    }
    property bool again:false
    function reload(){
        if(!folder.toString()) return
        if(busy){again=true;return}
        busy=true
        studio.scan(folder)
    }
    component Btn:AppButton { theme:library.host }
    Connections {
        target:studio
        function onTrimmed(file){if(file.toString()) library.reload()}
        function onListing(items){
            library.busy=false
            if(library.again){library.again=false;library.reload()}
            else library.files=items
        }
    }
    FolderDialog {
        id:destination
        title:qsTr("Destino principal")
        onAccepted:library.chooseFolder(selectedFolder,false)
    }
    FolderDialog {
        id:secondaryDestination
        title:qsTr("Destino secundário")
        onAccepted:library.chooseFolder(selectedFolder,true)
    }
    Dialog {
        id:destinations
        objectName:"recordingDestinations"
        anchors.centerIn:parent
        width:Math.min(640,library.host.width-48)
        modal:true
        title:qsTr("Destinos de gravação")
        onOpened:library.refreshSpace()
        footer:DialogButtonBox {
            Btn {text:"Fechar";glyph:"Fechar";DialogButtonBox.buttonRole:DialogButtonBox.RejectRole}
        }
        contentItem:ColumnLayout {
            spacing:12
            Label {text:qsTr("Destino principal");font.bold:true}
            RowLayout {
                Label {text:library.folder.toString() || qsTr("Escolha uma pasta");Layout.fillWidth:true;elide:Text.ElideMiddle}
                Btn {text:"Pasta";onClicked:destination.open()}
            }
            Label {visible:!!library.folder.toString();text:library.spaceText(library.folder)
                color:library.spaceByFolder[library.folder.toString()]?.low ? library.host.warning:library.host.muted}
            Label {text:qsTr("Destino secundário");font.bold:true}
            RowLayout {
                Label {text:library.secondaryFolder.toString() || qsTr("Desativado");Layout.fillWidth:true;elide:Text.ElideMiddle}
                Btn {text:"Pasta";onClicked:secondaryDestination.open()}
                Btn {text:"Desativar cópia";glyph:"Fechar";enabled:!!library.secondaryFolder.toString();onClicked:library.chooseFolder("",true)}
            }
            Label {visible:!!library.secondaryFolder.toString();text:library.spaceText(library.secondaryFolder)
                color:library.spaceByFolder[library.secondaryFolder.toString()]?.low ? library.host.warning:library.host.muted}
            Label {
                Layout.fillWidth:true
                wrapMode:Text.WordWrap
                color:library.host.muted
                text:qsTr("O destino principal recebe a gravação. O secundário recebe uma cópia quando cada arquivo é fechado. Para OneDrive ou Google Drive, escolha uma pasta sincronizada. O espaço mostrado é o do volume local. Veja a cota e o envio na aplicação de sincronização.")
            }
            Label {
                visible:library.copyStatus!==0
                Layout.fillWidth:true
                wrapMode:Text.WordWrap
                color:library.copyStatus===1 ? library.host.success:library.host.warning
                text:library.copyStatus===1 ? qsTr("Último segmento copiado para a pasta secundária.") :
                      qsTr("A cópia secundária falhou. O vídeo principal foi mantido. Use Exportar para tentar novamente.")
            }
        }
    }
    FolderDialog { id:copyTo; onAccepted:studio.exportRecording(library.currentFile,selectedFolder) }
    RowLayout {
        Label { text:qsTr("Gravações"); font.pixelSize:24; font.bold:true }
        Label { text:library.folder.toString() || qsTr("Escolha a pasta de trabalho"); elide:Text.ElideMiddle; Layout.fillWidth:true; color:library.host.muted }
        Btn { text:"Pasta"; glyph:"Pasta"; onClicked:destination.open() }
        Btn { text:"Destinos"; onClicked:destinations.open() }
        Btn { text:"Localizar"; glyph:"Link"; enabled:!!library.folder.toString(); onClicked:Qt.openUrlExternally(library.folder) }
        Btn { text:"Ajuda";compact:true;onClicked:library.host.openHelp(6) }
    }
    Rectangle {
        color:library.host.surface; radius:12; border.color:library.host.line; Layout.fillWidth:true
        implicitHeight:controls.implicitHeight+20
        ColumnLayout {
            id:controls
            anchors.fill:parent; anchors.margins:10
            RowLayout {
                Choice { id:channelBox; model:library.host.channelNames; implicitWidth:125 }
                Label {text:library.folder.toString() ? library.spaceText(library.folder):qsTr("AVI  ·  MJPEG sem áudio")
                    Layout.fillWidth:true;elide:Text.ElideRight
                    color:library.spaceByFolder[library.folder.toString()]?.low ? library.host.warning:library.host.muted}
                Btn { text:"Mosaico"; onClicked:library.host.page=5 }
            }
            StackLayout {
                currentIndex:channelBox.currentIndex
                Repeater {
                    id:recorders
                    model:channels.length
                    ColumnLayout {
                        id:control
                        objectName:"recControl"+index
                        required property int index
                        readonly property var channel:channels[index]
                        property bool active:false
                        property bool paused:false
                        property bool live:false
                        property string message:"Pronto"
                        property url writingTo
                        property url writingSecondary
                        property string session:""
                        property bool finiteClip:false
                        property var options:defaultOptions()
                        property int clipIndex:1
                        function finish(){
                            control.channel.endRecording()
                        }
                        function start(manual,shortClip){
                            if(active || !live)return
                            let opts=preferences()
                            if(manual){opts.mode=0;opts.processed=false}
                            opts.clipSeconds=shortClip===true ? 15:Number(shortClip)||0
                            if(opts.clipSeconds){
                                opts.mode=0
                                opts.seconds=opts.clipSeconds
                            }
                            opts.secondary=library.secondaryFolder
                            if(!channel.record(library.folder,opts)){
                                library.host.alert("Confira a fonte, a pasta e os módulos selecionados")
                                return
                            }
                            writingTo=library.folder;writingSecondary=library.secondaryFolder
                            if(!active)library.activeCount++
                            active=true;paused=false;message="Abrindo…"
                            finiteClip=opts.clipSeconds>0
                            library.refreshSpace()
                        }
                        property string registered:channel.registeredName()
                        function defaultOptions(){
                            return {mode:0,processed:false,fps:10,side:0,seconds:300,pre:2,post:5,from:480,to:1080}
                        }
                        function preferences(){return Object.assign({},options)}
                        function changeOption(key,value){
                            const updated=preferences()
                            updated[key]=value
                            options=updated
                        }
                        function restore(v){
                            options=Object.assign(defaultOptions(),v)
                            message=v.mode===undefined ? "Pronto":"Perfil de gravação carregado"
                        }
                        Connections {
                            target:control.channel
                            function onRecordingProfileLoaded(v){control.restore(v)}
                            function onRegistrationChanged(name){control.registered=name}
                            function onUpdateView(state){control.live=state.running;control.session=state.meta && state.meta.session || ""}
                            function onRecording(text,running){
                                if(control.active!==running)library.activeCount+=running ? 1:-1
                                control.message=text; control.active=running
                                if(!running){
                                    control.finiteClip=false
                                    control.paused=false
                                    library.host.alert("C"+(control.index+1)+" · "+library.host.statusText(text),text==="Encerrada" ? "success":library.host.severity(text))
                                }
                            }
                            function onVideoSaved(file){if(library.visible) library.reload()}
                            function onSecondaryCopyFinished(file,copied){
                                library.copyStatus=copied ? 1:2
                                if(library.visible)library.reload()
                                if(!copied)library.host.alert("A cópia secundária falhou. O vídeo principal foi mantido. Você pode repetir a cópia na lista de gravações.","warning")
                            }
                        }
                        Loader {
                            Layout.fillWidth:true
                            active:library.visible && control.index===channelBox.currentIndex
                            sourceComponent:ColumnLayout {
                                RowLayout {
                                    enabled:!control.active
                                    Choice {id:mode; Accessible.name:qsTr("Modo de gravação");model:["Contínua","Movimento","Detecção IA","Diária"]; implicitWidth:151;currentIndex:control.options.mode;onActivated:control.changeOption("mode",currentIndex)}
                                    Choice {id:variant; Accessible.name:qsTr("Imagem a gravar");model:["Original","Processada"]; implicitWidth:132;currentIndex:control.options.processed ? 1:0;onActivated:control.changeOption("processed",currentIndex===1)}
                                    Choice {id:fps; Accessible.name:qsTr("Taxa de quadros de gravação");model:["5 FPS","10 FPS","15 FPS","25 FPS","30 FPS"]; implicitWidth:100;currentIndex:[5,10,15,25,30].indexOf(control.options.fps);onActivated:control.changeOption("fps",[5,10,15,25,30][currentIndex])}
                                    Choice {id:resolution; Accessible.name:qsTr("Resolução da gravação");model:["Nativa","Até 1280 px","Até 640 px"]; implicitWidth:136;currentIndex:[0,1280,640].indexOf(control.options.side);onActivated:control.changeOption("side",[0,1280,640][currentIndex])}
                                    Choice {id:segment; Accessible.name:qsTr("Duração por arquivo");model:["1 min","5 min","15 min","30 min"]; Layout.fillWidth:true;currentIndex:[60,300,900,1800].indexOf(control.options.seconds);onActivated:control.changeOption("seconds",[60,300,900,1800][currentIndex])
                                        displayText:qsTr("%1 por arquivo").arg(qsTr(currentText))}
                                }
                                Label {
                                    Layout.fillWidth:true;wrapMode:Text.WordWrap;color:library.host.muted
                                    text:mode.currentIndex===0 ?
                                        qsTr("Contínua grava até você finalizar. O tempo por arquivo só define quando um novo AVI começa.") :
                                        qsTr("O tempo por arquivo divide a gravação em partes. O modo escolhido define quando gravar.")
                                }
                                RowLayout {
                                    enabled:!control.active
                                    visible:mode.currentIndex===1 || mode.currentIndex===2
                                    Label {text:qsTr("Pré-evento (s)")}
                                    SpinBox {from:0;to:10;value:control.options.pre;onValueModified:control.changeOption("pre",value)}
                                    Label {text:qsTr("Pós-evento (s)")}
                                    SpinBox {from:1;to:60;value:control.options.post;onValueModified:control.changeOption("post",value)}
                                    Label {text:qsTr("Prévia de até 64 MiB"); color:library.host.muted}
                                }
                                RowLayout {
                                    enabled:!control.active; visible:mode.currentIndex===3
                                    Label {text:qsTr("Início")}
                                    SpinBox {id:startH;to:23;value:Math.floor(control.options.from/60);editable:true;onValueModified:control.changeOption("from",value*60+startM.value)}
                                    SpinBox {id:startM;to:59;value:control.options.from%60;editable:true;onValueModified:control.changeOption("from",startH.value*60+value)}
                                    Label {text:qsTr("Fim")}
                                    SpinBox {id:endH;to:23;value:Math.floor(control.options.to/60);editable:true;onValueModified:control.changeOption("to",value*60+endM.value)}
                                    SpinBox {id:endM;to:59;value:control.options.to%60;editable:true;onValueModified:control.changeOption("to",endH.value*60+value)}
                                    Label {text:qsTr("Hora local")}
                                }
                                RowLayout {
                                    Label {
                                        Layout.fillWidth:true; elide:Text.ElideMiddle
                                        text:control.active ? (control.paused ? qsTr("Pausada") : library.host.statusText(control.message))+"  ·  "+control.writingTo :
                                            library.host.statusText(control.message)+(control.writingTo.toString() ? "  ·  "+control.writingTo :
                                                control.live ? "" : qsTr("  ·  Abra uma fonte no Mosaico"))
                                        ToolTip.visible:statusHover.hovered && truncated
                                        ToolTip.text:text
                                        HoverHandler {id:statusHover}
                                        color:control.paused ? library.host.warning:library.host.severity(control.message)==="error" ? library.host.danger:control.active ? library.host.success:library.host.muted
                                    }
                                    Btn {
                                        visible:!control.active && !!control.registered
                                        text:"Salvar perfil";glyph:"Salvar registro"
                                        onClicked:{
                                            const ok=control.channel.saveRecordingProfile(control.preferences())
                                            control.message=ok ? qsTr("Perfil salvo para ")+control.registered:qsTr("Falha ao salvar perfil")
                                            library.host.alert(control.message,ok ? "success":"error")
                                        }
                                    }
                                    Btn {
                                        visible:!control.active; text:mode.currentIndex===0 ? "Gravar continuamente":"Iniciar gravação"; glyph:"Gravações"; primary:true
                                        enabled:control.live && !!control.session
                                        onClicked:library.folder.toString() ? control.start(false,false):library.chooseStartFolder(control,false,false)
                                    }
                                    Choice {
                                        id:clipDuration
                                        visible:!control.active
                                        implicitWidth:84
                                        model:["5 s","15 s","30 s","1 min","2 min","5 min","10 min"]
                                        currentIndex:control.clipIndex
                                        onActivated:control.clipIndex=currentIndex
                                        Accessible.name:qsTr("Duração do clipe")
                                    }
                                    Btn {
                                        visible:!control.active
                                        text:"Gravar clipe"; glyph:"Clipe"
                                        compact:library.width<850
                                        enabled:control.live && !!library.folder.toString()
                                        onClicked:control.start(false,[5,15,30,60,120,300,600][clipDuration.currentIndex])
                                    }
                                    Btn { visible:control.active && !control.finiteClip; text:control.paused ? "Retomar" : "Pausar"; glyph:control.paused ? "Próxima" : "Pausar"; onClicked:{control.paused=!control.paused;control.channel.pauseRecording(control.paused)} }
                                    Btn { visible:control.active; text:"Finalizar"; danger:true; glyph:"Parar"; onClicked:control.finish() }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    RowLayout {
        Visnexo.SearchField { id:search; Layout.fillWidth:true; placeholderText:qsTr("Pesquisar por data (AAAA-MM-DD), hora (HH-mm) ou nome"); onTextChanged:pager.page=0 }
        Btn { text:"Calendário"; compact:true; onClicked:calendar.open() }
        Btn { objectName:"openRecordingTimeline";text:"Linha do tempo";glyph:"Histórico";compact:library.width<920;onClicked:timeline.showChannel(filter.currentIndex-1) }
        Choice {id:filter;implicitWidth:110;Accessible.name:qsTr("Filtrar por canal"); model:["Todos"].concat(library.host.channelCodes); onActivated:pager.page=0}
        Btn {text:library.busy ? "Buscando…" : "Atualizar"; glyph:"Atualizar"; enabled:!library.busy; onClicked:library.reload()}
    }
    Batch {id:selection; pager:pager; kind:"videos"; enabled:!library.busy; onCompleted:library.reload()}
    ListView {
        id:list
        Layout.fillHeight:true; Layout.fillWidth:true; clip:true; spacing:4
        model:pager.items
        EmptyState {theme:library.host;visible:!list.count;glyph:"Gravações"
            heading:library.busy ? qsTr("Buscando gravações"):library.folder.toString() ? qsTr("Nenhum vídeo encontrado"):qsTr("Escolha uma pasta")
            hint:library.folder.toString() ? qsTr("Confira os filtros e se a gravação já foi finalizada."):qsTr("Use o botão Pasta para acessar vídeos ou definir onde as gravações serão salvas.")
        }
        ScrollBar.vertical:ScrollBar {}
        delegate:Rectangle {
            required property var modelData
            width:list.width-12; height:54; radius:8; color:selection.has(modelData) ? library.host.wash:library.host.surface
            border.color:selection.has(modelData) ? library.host.green:library.host.line
            RowLayout {
                anchors.fill:parent; anchors.margins:8
                SelectRow {batch:selection;entry:modelData}
                ColumnLayout {
                    Layout.fillWidth:true;Layout.minimumWidth:0;spacing:2
                    Label {text:modelData.name;elide:Text.ElideMiddle;Layout.fillWidth:true}
                    Label {visible:modelData.copyState>0;Layout.fillWidth:true;elide:Text.ElideRight;font.pixelSize:12
                        text:[ "",qsTr("Cópia em andamento"),qsTr("Cópia secundária concluída"),qsTr("Cópia secundária falhou") ][modelData.copyState] || ""
                        color:modelData.copyState===3 ? library.host.warning:library.host.muted}
                }
                Label {text:modelData.mb<1 ? Math.ceil(modelData.mb*1024)+" KiB" : modelData.mb.toFixed(1)+" MiB"; color:library.host.muted}
                Btn {text:"Reproduzir no monitor"; glyph:"Monitor"; compact:true; enabled:!library.host.activeSource; onClicked:{studio.file(modelData.url);library.host.page=0}}
                Btn {text:"Selecionar trecho"; glyph:"Trecho"; compact:true; onClicked:clip.showFile(modelData.url)}
                Btn {text:"Repetir cópia";glyph:"Atualizar";compact:true;visible:modelData.copyState===3
                    onClicked:{
                        if(studio.retryRecordingCopy(modelData.url))library.reload()
                        else library.host.alert(qsTr("Confira o arquivo original ou aguarde a cópia atual."),"warning")
                    }}
                Btn {text:"Exportar"; compact:true; onClicked:{library.currentFile=modelData.url;copyTo.open()}}
                Btn {text:"Lixeira"; compact:true; enabled:!library.host.activeSource; onClicked:{
                    if(studio.trashFile(modelData.url)) library.reload()
                    else library.host.alert("Confira as permissões e se a pasta fica na unidade da lixeira")
                }}
            }
        }
    }
    Pager {id:pager; host:library.host; view:list; suffix:"Videos"; records:library.files.filter(f=>(filter.currentIndex<1 || f.name.startsWith("Visnexo_"+filter.currentText+"_")) && f.name.toLowerCase().includes(search.text.toLowerCase()))}
}
