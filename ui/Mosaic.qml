import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtCore

ColumnLayout {
    id:wall
    required property var host
    required property var recordings
    required property var photoGallery
    required property var primaryAnalysis
    function openSource(index){
        const card=cards.itemAt(index)
        if(card)card.openSource()
    }
    function captureVisible(){
        let indices=[]
        for(let i=0;i<cards.count;i++){
            if(!cards.itemAt(i).visible)continue
            const info=channels[i].health()
            if(info.running && info.ready && !info.stalled)indices.push(i)
        }
        photoGallery.captureGroup(indices)
    }
    objectName:"mosaicWall"
    property int displayIndex:-1
    readonly property bool clean:host.presenting
    readonly property int isolated:clean ? displayIndex:solo
    readonly property var layouts:[
        {title:"4  ·  Grade 2 × 2",cols:2,rows:2},
        {title:"2  ·  Lado a lado",cols:2,rows:1},
        {title:"4  ·  Destaque 1 + 3",cols:2,rows:2},
        {title:"1  ·  Individual",cols:1,rows:1},
        {title:"6  ·  Grade 3 × 2",cols:3,rows:2},
        {title:"8  ·  Grade 4 × 2",cols:4,rows:2},
        {title:"10  ·  Grade 5 × 2",cols:5,rows:2},
        {title:"12  ·  Grade 4 × 3",cols:4,rows:3},
        {title:"15  ·  Grade 5 × 3",cols:5,rows:3},
        {title:"16  ·  Grade 4 × 4",cols:4,rows:4}
    ]
    readonly property var layoutSpec:layouts[arrangement]
    readonly property int capacity:layoutSpec.cols*layoutSpec.rows
    property int solo:-1
    property int arrangement:0
    property int primary:0
    property int secondary:1
    property bool activeOnly:false
    property bool presentationTools:true
    property string activeGroupId:""
    property var savedGroups:studio.mosaicGroups()
    readonly property var currentGroup:savedGroups.find(group=>group.id===activeGroupId) || null
    function reloadGroups(){
        savedGroups=studio.mosaicGroups()
        if(activeGroupId && !currentGroup)activateGroup("")
    }
    function activateGroup(id){
        activeGroupId=id
        pageIndex=0
    }
    function channelLabel(index){
        const card=cards.itemAt(index)
        const label=card ? card.registered || card.title:""
        return host.channelCodes[index]+(label && label!==host.channelNames[index] ? " · "+label:"")
    }
    Settings {
        category:"Mosaic"
        property alias arrangement:wall.arrangement
        property alias primary:wall.primary
        property alias secondary:wall.secondary
        property alias activeOnly:wall.activeOnly
        property alias presentationTools:wall.presentationTools
        property alias activeGroupId:wall.activeGroupId
    }
    property int pageIndex:0
    property bool rotatePages:false
    readonly property int rotationSeconds:15
    property var runningChannels:({})
    property var recordingChannels:({})
    property bool stalledOnly:false
    readonly property var scopeChannels:{
        const ordered=currentGroup ? Array.from(currentGroup.members):channels.map((channel,index)=>(index+primary)%channels.length)
        if(!currentGroup && arrangement===1 && secondary!==primary){
            ordered.splice(ordered.indexOf(secondary),1)
            ordered.splice(1,0,secondary)
        }
        return ordered
    }
    readonly property var stalledChannels:scopeChannels.filter(index=>runningChannels[index] && cards.itemAt(index)?.stalled)
    readonly property int videoCount:scopeChannels.filter(index=>runningChannels[index] && cards.itemAt(index)?.hasVideo &&
                                                                 !cards.itemAt(index)?.stalled).length
    readonly property int recordingCount:scopeChannels.filter(index=>recordingChannels[index]).length
    readonly property var orderedChannels:stalledOnly ? stalledChannels :
        activeOnly ? scopeChannels.filter(index=>runningChannels[index]):scopeChannels
    readonly property int pageCount:Math.max(1,Math.ceil(orderedChannels.length/capacity))
    readonly property var pageChannels:orderedChannels.slice(pageIndex*capacity,(pageIndex+1)*capacity)
    onPageCountChanged:pageIndex=Math.min(pageIndex,pageCount-1)
    onPageIndexChanged:if(pageRotation?.running)pageRotation.restart()
    onCleanChanged:if(!clean)rotatePages=false
    onArrangementChanged:pageIndex=0
    onActiveOnlyChanged:pageIndex=0
    onStalledOnlyChanged:pageIndex=0
    onPrimaryChanged:pageIndex=0
    onSecondaryChanged:pageIndex=0
    function channelFlags(flags,index,enabled){
        if(!!flags[index]===enabled)return flags
        const next=Object.assign({},flags)
        if(enabled) next[index]=true
        else delete next[index]
        return next
    }
    Timer {
        id:pageRotation
        objectName:"mosaicPageRotation"
        interval:wall.rotationSeconds*1000
        repeat:true
        running:wall.rotatePages && wall.visible && wall.clean && wall.isolated<0 &&
                !wall.stalledOnly && wall.pageCount>1
        onTriggered:wall.pageIndex=(wall.pageIndex+1)%wall.pageCount
    }
    Timer {
        interval:1000;repeat:true;triggeredOnStart:true
        running:wall.visible && Object.keys(wall.runningChannels).length>0
        onTriggered:{
            for(const index of Object.keys(wall.runningChannels)){
                const card=cards.itemAt(Number(index))
                if(card)card.stalled=card.channel.videoStalled()
            }
        }
    }
    Shortcut { sequence:"PgUp"; enabled:wall.visible && wall.isolated<0 && wall.pageIndex>0; onActivated:--wall.pageIndex }
    Shortcut { sequence:"PgDown"; enabled:wall.visible && wall.isolated<0 && wall.pageIndex+1<wall.pageCount; onActivated:++wall.pageIndex }
    function chooseFirst(n){
        if(n===secondary) secondary=primary
        primary=n
    }
    function chooseSecond(n){
        if(n===primary) primary=secondary
        secondary=n
    }
    property bool pickedInPresentation:false
    readonly property bool singleFocus:solo>=0 && capacity===1
    function advance(n){
        if(clean){
            if(isolated<0 && capacity>1){
                pickedInPresentation=true
                displayIndex=n
            }else host.leavePresentation()
        }else if(solo===n)host.present(n)
        else solo=n
    }
    function toggleSolo(n){
        if(clean)host.leavePresentation()
        else solo=solo<0 ? n : -1
    }
    function bounds(n,w,h){
        const gap=clean ? 2:8
        const hidden=Qt.rect(0,0,0,0)
        if(isolated>=0) return n===isolated ? Qt.rect(0,0,w,h):hidden
        const rank=pageChannels.indexOf(n)
        if(rank<0)return hidden
        if(arrangement===2){
            const side=Math.max(246,Math.round(w*0.31))
            const small=(h-2*gap)/3
            if(rank===0) return Qt.rect(0,0,w-side-gap,h)
            return Qt.rect(w-side,(rank-1)*(small+gap),side,small)
        }
        const cols=layoutSpec.cols,rows=layoutSpec.rows
        const x=rank%cols,y=Math.floor(rank/cols)
        const cw=(w+gap)/cols,ch=(h+gap)/rows
        return Qt.rect(Math.round(x*cw),Math.round(y*ch),Math.round((x+1)*cw)-Math.round(x*cw)-gap,
                       Math.round((y+1)*ch)-Math.round(y*ch)-gap)
    }
    component Btn:AppButton {theme:wall.host}
    Central {id:hub;host:wall.host}
    MosaicGroups {id:groups;host:wall.host;mosaic:wall;objectName:"mosaicGroupsDialog"}
    RowLayout {
        visible:!wall.clean
        Label { elide:Text.ElideRight; text:qsTr("Mosaico"); font.pixelSize:24; font.bold:true; Layout.fillWidth:true }
        Choice {
            model:wall.layouts.map(l=>l.title)
            implicitWidth:188
            visible:wall.solo<0
            currentIndex:wall.arrangement
            Accessible.name:qsTr("Disposição das câmeras")
            onActivated:wall.arrangement=currentIndex
        }
        Choice {
            model:wall.host.channelCodes; implicitWidth:82
            visible:wall.solo<0 && !wall.currentGroup
            currentIndex:wall.primary
            Accessible.name:qsTr("Primeiro canal da grade")
            ToolTip.visible:hovered;ToolTip.text:qsTr("Primeiro canal da grade")
            onActivated:wall.chooseFirst(currentIndex)
        }
        Choice {
            model:wall.host.channelCodes; implicitWidth:82
            visible:wall.solo<0 && wall.arrangement===1 && !wall.currentGroup
            currentIndex:wall.secondary
            Accessible.name:qsTr("Segundo canal")
            onActivated:wall.chooseSecond(currentIndex)
        }
        Btn {
            objectName:"mosaicGroups"
            text:"Conjuntos";glyph:"Mosaico";compact:wall.width<1150
            visible:wall.solo<0;selected:!!wall.currentGroup
            onClicked:groups.open()
        }
        Btn {text:"Voltar ao mosaico"; glyph:"Mosaico";visible:wall.solo>=0;onClicked:wall.solo=-1}
        Btn {text:"Tela cheia";compact:true;onClicked:wall.host.present(wall.solo)}
        Btn { compact:wall.width<880; text:"Central de câmeras"; glyph:"Monitor"; onClicked:hub.open() }
        Btn {text:"Capturar visíveis";glyph:"Capturas";compact:wall.width<1150;enabled:!wall.photoGallery.saving;onClicked:wall.captureVisible()}
        Btn { text:"Gravações";compact:wall.width<1000; onClicked:host.page=6 }
    }
    Item {
        id:grid
        Layout.fillHeight:true; Layout.fillWidth:true
        Rectangle { anchors.fill:parent; color:wall.clean ? "black":wall.host.bg }
        Label {
            anchors.centerIn:parent
            visible:(wall.stalledOnly || wall.activeOnly) && wall.isolated<0 && wall.orderedChannels.length===0
            text:wall.stalledOnly ? qsTr("Nenhum canal sem novos quadros"):qsTr("Nenhum canal ativo")
            color:wall.clean ? "#e1e9ef":wall.host.muted
        }
        Repeater {
            id:cards
            model:channels.length
            Rectangle {
                id:card
                required property int index
                readonly property var channel:channels[index]
                property var state:({frames:0,running:false,message:"Sem fonte"})
                property var result:({})
                property string title:channel.aliasName()
                property bool ai:index===0 ? wall.host.aiOn : false
                property bool busy:false
                property bool active:false
                property string recordStatus:""
                property var streamInfo:channel.streamOptions()
                property int quality:0
                property int localFilter:0
                readonly property int selectedFilter:index===0 ? wall.host.selectedFilter:localFilter
                function applyFilter(effect){
                    if(index===0)wall.host.selectFilter(effect)
                    else {
                        channel.selectFilter(effect)
                        localFilter=effect
                    }
                }
                readonly property int previewSide:[0,640,1280,1920,3840][quality]
                property bool canPan:false
                property bool canZoom:false
                property bool motorBusy:false
                function openSource(){
                    usb.model=channel.devices()
                    setup.open()
                }
                readonly property bool masked:index ? settings.masked:wall.primaryAnalysis.masked
                readonly property bool filtering:index ? settings.filtering:wall.primaryAnalysis.filtering
                function toggleAI(){
                    if(index===0)wall.host.aiOn=!wall.host.aiOn
                    else {ai=!ai;channel.enableAI(ai)}
                }
                onVisibleChanged:if(!visible && tools.opened)tools.close()
                Connections {
                    target:wall
                    function onPresentationToolsChanged(){if(wall.clean && !wall.presentationTools && tools.opened)tools.close()}
                }
                property var profiles:[]
                objectName:"mosaicCard"+index
                property string registered:channel.registeredName()
                property bool stalled:false
                readonly property bool hasVideo:!!state.frames
                readonly property rect cell:wall.bounds(index,grid.width,grid.height)
                readonly property bool small:wall.isolated<0 && ((wall.capacity>=6 && wall.host.width<wall.layoutSpec.cols*380) || (wall.arrangement===2 && wall.primary!==index))
                visible:cell.width>0 && cell.height>0
                // Keep hidden rows laid out independently of the size of their controls.
                x:cell.x;y:cell.y
                width:Math.max(0,cell.width)
                height:cell.height>0 ? cell.height:200
                color:wall.clean ? "black":wall.host.surface; radius:wall.clean ? 0:10; border.width:wall.clean ? 0:1; border.color:wall.host.line
                Connections {
                    target:card.channel
                    function onRegistrationChanged(name){card.registered=name}
                    function onProfileLoaded(v){
                        if(card.index){
                            card.ai=false
                            settings.restore(v)
                            card.localFilter=v.filter
                        }
                    }
                    function onUpdateView(data){
                        if(card.index && wall.host.page===1 && card.state.eventCount!==data.eventCount) wall.host.reloadEvents()
                        if(card.index && wall.host.page===3 && !data.running) wall.host.sessionRows=studio.history()
                        if(!data.running || data.revision!==card.state.revision)card.stalled=false
                        wall.runningChannels=wall.channelFlags(wall.runningChannels,card.index,!!data.running)
                        card.state=data
                    }
                    function onRecording(text,active){
                        card.active=active
                        card.recordStatus=text
                        wall.recordingChannels=wall.channelFlags(wall.recordingChannels,card.index,active)
                    }
                    function onQualityChanged(){card.streamInfo=card.channel.streamOptions()}
                    function onPtzChanged(pan,zoom,busy){card.canPan=pan;card.canZoom=zoom;card.motorBusy=busy}
                    function onAiResult(data){
                        card.result=data
                        if(data.error && card.index>0){
                            card.ai=false
                            wall.host.alert(qsTr("IA indisponível no canal ")+(card.index+1),"error")
                        }
                    }
                    function onNotice(text){if(card.index>0) wall.host.alert(text)}
                    function onDiscovered(names){card.profiles=names; card.busy=false}
                    function onConnectionDone(){card.busy=false; setup.close()}
                }
                ColumnLayout {
                    anchors.fill:parent; anchors.margins:wall.clean ? 0:card.small ? 3:9;spacing:wall.clean ? 0:3
                    RowLayout {
                        visible:!wall.clean && !wall.singleFocus
                        spacing:card.small ? 1:4
                        Label {
                            Layout.fillWidth:true; elide:Text.ElideRight; font.bold:true
                            readonly property string channelName:card.registered || card.title
                            text:"C"+(card.index+1)+(card.active ? "  ● REC":"")+
                                 (card.width<220 || !channelName || channelName==="Canal "+(card.index+1) ? "" : "  ·  "+channelName)
                            textFormat:Text.PlainText
                            color:card.active ? wall.host.green : wall.host.ink
                        }
                        Btn {
                            id:toolButton
                            objectName:"openTools"+card.index
                            implicitWidth:card.small ? 30:40; implicitHeight:card.small ? 30:38
                            text:"Controles"; compact:true;selected:tools.opened
                            onClicked:tools.showAt(toolButton)
                        }
                        Btn {
                            visible:!card.small && card.width>=425
                            compact:true; text:card.active ? "Finalizar gravação":"Gravar";glyph:card.active ? "Parar":"Gravações"
                            enabled:card.active || (!card.streamInfo.busy && card.state.running && !!card.state.frames && !card.stalled)
                            danger:card.active;onClicked:wall.recordings.quick(card.index,false)
                        }
                        Btn { visible:!card.small && card.width>=490; text:"Ajustes"; compact:true; onClicked:card.index ? settings.open() : wall.primaryAnalysis.open() }
                        Btn { implicitWidth:card.small ? 30:40;implicitHeight:card.small ? 30:38;visible:!card.small;text:"Fonte"; glyph:"Menu"; compact:true; onClicked:{usb.model=card.channel.devices(); setup.open()} }
                        Btn {
                            visible:!card.small
                            text:card.ai ? "IA ligada" : "Ativar IA"; glyph:"IA"; selected:card.ai; compact:true
                            onClicked:card.toggleAI()
                        }
                        Btn { implicitWidth:card.small ? 30:40;implicitHeight:card.small ? 30:38;text:wall.solo<0 ? "Ampliar" : "Comparar"; compact:true; onClicked:wall.toggleSolo(card.index) }
                        Btn {text:"Tela cheia";compact:true;implicitWidth:card.small ? 30:40;implicitHeight:card.small ? 30:38;onClicked:wall.host.present(card.index)}
                    }
                    Rectangle {
                        Layout.fillHeight:true; Layout.fillWidth:true
                        color:wall.clean ? "black":wall.host.bg; radius:wall.clean ? 0:6
                        LiveView {
                            id:videoPane
                            objectName:"liveView"+card.index
                            anchors.fill:parent
                            host:wall.host;state:card.state;clean:wall.clean
                            showTools:!wall.clean || wall.presentationTools
                            ptzAvailable:card.canPan || card.canZoom
                            onPtzRequested:button=>tools.showAt(button,true)
                            onExpand:wall.advance(card.index)
                            readonly property string provider:card.index ? "image://cam"+(card.index+1)+"/" : "image://frames/"
                            sourcePath:!card.visible || !wall.visible || !card.state.frames ? "" : provider+
                                (view.currentIndex===1 && card.filtering ? "b" : "a")+
                                (card.previewSide>0 ? "/q"+card.previewSide+"/":"")+card.state.revision
                        }
                        Label {
                            visible:wall.clean && !card.state.frames && !card.state.running
                            anchors.centerIn:parent;color:"#bccad4";text:"C"+(card.index+1)+qsTr(" · Sem fonte")
                        }
                        Label {
                            visible:wall.clean && wall.isolated<0 && !!card.state.frames
                            anchors.left:parent.left;anchors.bottom:parent.bottom
                            padding:5;color:"white";background:Rectangle {color:"#99000000"}
                            text:"C"+(card.index+1)+(card.active ? "  ● REC":"")
                        }
                        Btn {
                            id:presentationButton
                            objectName:"mosaicPresentationTools"+card.index
                            anchors.top:parent.top;anchors.right:parent.right;anchors.margins:5
                            visible:wall.clean && wall.presentationTools && card.width>=80 && card.height>=52
                            text:"Controles"; compact:true; implicitWidth:32; implicitHeight:32
                            selected:tools.opened
                            onClicked:tools.showAt(presentationButton)
                        }
                        Btn { compact:card.small; visible:!wall.clean && !card.state.frames && !card.state.running; anchors.centerIn:parent; text:"Escolher fonte"; glyph:"Abrir vídeo"; onClicked:{usb.model=card.channel.devices(); setup.open()} }
                        BusyIndicator { anchors.centerIn:parent; running:card.state.running && !card.state.frames && !card.stalled }
                        Rectangle {
                            visible:card.stalled || (card.state.frames>0 && !card.state.running)
                            anchors.top:channelToolbar.visible ? channelToolbar.bottom:parent.top;anchors.left:parent.left;anchors.margins:5
                            color:card.stalled ? "#962b27" : "#253443"
                            width:notice.implicitWidth+16;height:24;radius:5
                            Label {id:notice;anchors.centerIn:parent;color:"white";font.pixelSize:12;text:card.stalled ? qsTr("Sem novos quadros"):qsTr("Último quadro")}
                        }
                        FullscreenViewBar {
                            id:channelToolbar
                            objectName:"mosaicFullscreenTools"+card.index
                            anchors.top:parent.top
                            anchors.left:parent.left
                            anchors.margins:14
                            visible:wall.clean && wall.presentationTools && (wall.isolated===card.index || wall.capacity===1)
                            host:wall.host
                            channelLabel:"C"+(card.index+1)
                            filters:wall.host.filterNames
                            effect:card.selectedFilter
                            processed:view.currentIndex===1 && card.filtering
                            filtering:card.filtering
                            onVariantRequested:view.currentIndex=processed ? 0:1
                            onEffectSelected:index=>card.applyFilter(index)
                        }
                    }
                    RowLayout {
                        visible:!wall.clean && !wall.singleFocus && (!card.small || card.height>=155)
                        Label {
                            Layout.fillWidth:true; elide:Text.ElideRight; color:wall.host.muted
                            text:card.small && card.state.running ? card.state.fps.toFixed(1)+" FPS" : wall.host.statusText(card.state.message)+(card.state.running ? "  ·  "+card.state.fps.toFixed(1)+" FPS" : "")+
                                (card.ai && card.result.id ? qsTr("  ·  IA ")+card.result.boxes.length+"  "+card.result.boxes.map(b=>qsTr(b.label)).join(", ") : "")
                        }
                        Choice { id:view;visible:!card.small; model:["Original","Processada"]; implicitWidth:128 }
                        Btn { visible:!card.small; text:"Parar"; glyph:"Fechar"; compact:true; enabled:card.state.running; onClicked:card.channel.stop() }
                    }
                }
                CameraTools {
                    id:tools;host:wall.host;tile:card;recorder:wall.recordings;gallery:wall.photoGallery
                    picture:videoPane;processed:view.currentIndex===1
                    visualFilters:card.filtering ? wall.host.filterNames:[]
                    visualFilter:card.selectedFilter
                    onVariantRequested:view.currentIndex=processed ? 0:1
                    onEffectSelected:index=>card.applyFilter(index)
                    onConfigureSource:card.openSource()
                    onConfigureAnalysis:card.index ? settings.open():wall.primaryAnalysis.open()
                }
                Analysis { id:settings; controller:card.channel; enabledAI:card.ai; onToggleAI:{card.ai=!card.ai;card.channel.enableAI(card.ai)}
                    host:wall.host; parent:Overlay.overlay }
                FileDialog {
                    id:file
                    nameFilters:[qsTr("Vídeos (*.avi *.mp4 *.mov *.mkv *.webm *.m4v)")]
                    onAccepted:{card.channel.file(selectedFile);setup.close()}
                }
                Dialog {
                    id:setup
                    parent:Overlay.overlay; anchors.centerIn:parent; modal:true
                    width:660; title:qsTr("Fonte  ·  C")+(card.index+1)
                    contentItem:ColumnLayout {
                        spacing:12
                        RowLayout {
                            TextField { id:aliasField; text:card.title; maximumLength:30; Layout.fillWidth:true; placeholderText:qsTr("Nome do canal") }
                            Btn { text:"Renomear"; glyph:"Revisar"; onClicked:{card.channel.renameChannel(aliasField.text);card.title=card.channel.aliasName()} }
                        }
                        ColumnLayout {
                            enabled:!card.state.running && !card.busy
                            RowLayout {
                                Choice { id:usb; translateOptions:false; Layout.fillWidth:true;Layout.minimumWidth:80;implicitWidth:120 }
                                Choice { id:size; model:wall.host.usbSizes; implicitWidth:211 }
                                Choice { id:rate; model:["FPS auto","10","15","25","30"]; implicitWidth:110 }
                                Btn {
                                    text:"USB"; glyph:"Monitor"; enabled:usb.currentIndex>=0
                                    onClicked:{card.channel.usbRate(Number(rate.currentText)||0); card.channel.camera(usb.currentIndex,size.currentIndex,usb.currentText);setup.close()}
                                }
                            }
                            RowLayout {
                                Btn { text:"Buscar ONVIF"; glyph:"Wi-Fi"; onClicked:{card.busy=true;card.channel.discover()} }
                                Choice { id:profiles; translateOptions:false; model:card.profiles; Layout.fillWidth:true;implicitWidth:210; displayText:card.busy ? qsTr("Buscando…") : count ? currentText : qsTr("Sem perfil") }
                                Btn { text:"Conectar"; glyph:"Link"; enabled:profiles.currentIndex>=0; onClicked:{card.busy=true;card.channel.connectProfile(profiles.currentIndex)} }
                            }
                            RowLayout {
                                TextField { id:url; placeholderText:qsTr("RTSP, HTTP ou HTTPS · IP privado sem credenciais"); Layout.fillWidth:true }
                                Btn { text:"Abrir URL"; glyph:"Link"; enabled:url.text.length>0; onClicked:{card.channel.stream(url.text);url.clear();setup.close()} }
                            }
                            Btn { text:"Abrir vídeo"; onClicked:file.open() }
                        }
                        RowLayout {
                            visible:card.index>0
                            Label { text:qsTr("Filtro visual") }
                            Choice { id:channelFilter; model:card.channel.filters(); Layout.fillWidth:true; currentIndex:card.localFilter; onActivated:card.applyFilter(currentIndex) }
                        }
                        Label { visible:card.index===0; text:qsTr("Ajuste o filtro visual do canal 1 no Monitor.") }
                        RowLayout {
                            Btn { text:"Parar fonte"; glyph:"Fechar"; enabled:card.state.running; onClicked:card.channel.stop() }
                            Item { Layout.fillWidth:true }
                            Btn { text:"Fechar"; onClicked:setup.close() }
                        }
                    }
                }
            }
        }
        RowLayout {
            anchors.bottom:parent.bottom;anchors.right:parent.right;anchors.margins:8
            visible:wall.clean && wall.isolated>=0
            Btn {
                text:wall.presentationTools ? "Ocultar controles":"Mostrar controles";glyph:"Controles";compact:true
                onClicked:wall.presentationTools=!wall.presentationTools
            }
            Btn {
                text:wall.pickedInPresentation ? "Voltar à grade  ·  Esc":"Sair da tela cheia  ·  Esc";glyph:"Fechar";compact:true
                onClicked:wall.host.leavePresentation()
            }
        }
    }
    RowLayout {
        Layout.fillWidth:true
        Layout.leftMargin:wall.clean ? 8:0
        Layout.rightMargin:wall.clean ? 8:0
        Layout.bottomMargin:wall.clean ? 5:0
        visible:wall.isolated<0
        Choice {
            visible:wall.clean && wall.isolated<0
            implicitWidth:174
            model:wall.layouts.map(layout=>layout.title)
            currentIndex:wall.arrangement
            Accessible.name:qsTr("Disposição das câmeras")
            onActivated:wall.arrangement=currentIndex
        }
        Btn {
            objectName:"mosaicActiveOnly"
            visible:wall.isolated<0
            text:"Somente canais ativos";glyph:"Olho";compact:wall.width<740
            selected:wall.activeOnly && !wall.stalledOnly;checkable:true;checked:selected
            onClicked:{wall.activeOnly=checked;wall.stalledOnly=false}
        }
        Btn {
            objectName:"mosaicStalledOnly"
            text:"Sem novos quadros";glyph:"Aviso";compact:wall.clean || wall.width<1000
            selected:wall.stalledOnly
            enabled:wall.stalledOnly || wall.stalledChannels.length>0
            Accessible.description:qsTr("Canais sem novos quadros: %1").arg(wall.stalledChannels.length)
            onClicked:wall.stalledOnly=!wall.stalledOnly
        }
        Label {
            visible:!!wall.currentGroup && !wall.clean
            Layout.maximumWidth:Math.max(110,wall.width*0.22)
            text:wall.currentGroup?.name || ""
            elide:Text.ElideRight;textFormat:Text.PlainText;color:wall.host.ink
        }
        Label {
            objectName:"mosaicHealthSummary"
            visible:!wall.clean
            Layout.fillWidth:true;Layout.minimumWidth:0;elide:Text.ElideRight;color:wall.host.ink
            text:qsTr("Vídeo %1 · Gravações %2 · Sem quadros %3")
                    .arg(wall.videoCount).arg(wall.recordingCount).arg(wall.stalledChannels.length)
            ToolTip.visible:summaryHover.hovered && truncated
            ToolTip.text:text
            HoverHandler {id:summaryHover}
        }
        Item {Layout.fillWidth:true;visible:wall.clean}
        Btn {
            objectName:"mosaicPreviousPage"
            visible:wall.isolated<0 && wall.pageCount>1
            text:"Página anterior";glyph:"Anterior";compact:true
            enabled:wall.pageIndex>0;onClicked:--wall.pageIndex
        }
        Label {
            visible:wall.isolated<0 && wall.pageCount>1
            text:qsTr("Página %1 de %2").arg(wall.pageIndex+1).arg(wall.pageCount)
            color:wall.host.ink
            Accessible.name:text
        }
        Btn {
            objectName:"mosaicNextPage"
            visible:wall.isolated<0 && wall.pageCount>1
            text:"Próxima página";glyph:"Próxima";compact:true
            enabled:wall.pageIndex+1<wall.pageCount;onClicked:++wall.pageIndex
        }
        Btn {
            objectName:"mosaicRotatePages"
            visible:wall.clean && (wall.rotatePages || (!wall.stalledOnly && wall.pageCount>1))
            text:wall.rotatePages ? "Desativar rotação automática":"Ativar rotação automática"
            glyph:wall.rotatePages ? "Pausar":"Atualizar"
            compact:true
            selected:wall.rotatePages
            Accessible.description:qsTr("Alterna as páginas a cada %1 segundos").arg(wall.rotationSeconds)
            onClicked:wall.rotatePages=!wall.rotatePages
        }
        Item {Layout.fillWidth:true;visible:wall.clean}
        Btn {
            objectName:"mosaicToggleTools"
            visible:wall.clean;compact:wall.width<930
            text:wall.presentationTools ? "Ocultar controles":"Mostrar controles";glyph:"Controles"
            onClicked:wall.presentationTools=!wall.presentationTools
        }
        Btn {
            visible:wall.clean;compact:wall.width<930
            text:wall.pickedInPresentation ? "Voltar à grade  ·  Esc":"Sair da tela cheia  ·  Esc";glyph:"Fechar"
            onClicked:wall.host.leavePresentation()
        }
    }
    Label {
        visible:!wall.clean
        Layout.fillWidth:true;elide:Text.ElideRight;color:wall.host.muted;font.pixelSize:12
        text:(wall.solo<0 ? qsTr("Duplo clique para ampliar   ·   Repita para tela cheia") : qsTr("Duplo clique para tela cheia"))+qsTr("   ·   Esc para voltar   ·   Roda para zoom   ·   Arraste para mover")
    }
}
