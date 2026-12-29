import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

ApplicationWindow {
    id: root
    visible: true
    width: 1160
    height: 760
    minimumWidth: 800
    minimumHeight: 600
    title: "Visnexo · INformigados"
    property bool dark: studio.dark()
    readonly property var initialEventOptions:studio.eventOptions()
    property int sense:initialEventOptions.sensitivity
    property bool keepPhotos:initialEventOptions.preview
    property bool eventControlsReady:false
    Component.onCompleted:eventControlsReady=true
    onSenseChanged:if(eventControlsReady)studio.observe(sense,keepPhotos)
    onKeepPhotosChanged:if(eventControlsReady)studio.observe(sense,keepPhotos)
    property int focusPane:0
    readonly property bool expanded:focusPane>0
    readonly property var usbSizes:["Automática","SD · 640 × 480","HD · 1280 × 720","Full HD · 1920 × 1080","UHD · 3840 × 2160"]
    readonly property var channelCodes:Array.from({length:channels.length},(_,i)=>"C"+(i+1))
    readonly property var channelNames:Array.from({length:channels.length},(_,i)=>"Canal "+(i+1))
    property bool presenting:false
    property int previousPage:0
    property int previousVisibility:Window.Windowed
    property int projectedPane:0
    property bool aiProcessed:false
    function present(index){openPresentation(index,0)}
    function openPresentation(index,monitorPane){
        if(presenting)return
        toast.clear()
        previousPage=page
        previousVisibility=visibility
        projectedPane=monitorPane
        wall.displayIndex=index
        if(!monitorPane)page=5
        presenting=true
        showFullScreen()
    }
    function leavePresentation(){
        if(!presenting)return
        if(wall.pickedInPresentation){
            wall.pickedInPresentation=false
            wall.displayIndex=-1
            return
        }
        presenting=false
        projectedPane=0
        wall.displayIndex=-1
        page=previousPage
        if(previousVisibility===Window.Maximized)showMaximized()
        else if(previousVisibility!==Window.FullScreen)showNormal()
    }
    Shortcut {
        sequence:"F11"
        autoRepeat:false
        onActivated:{
            if(root.presenting)root.leavePresentation()
            else if(root.visibility===Window.FullScreen)root.showNormal()
            else if(root.page===5)root.present(-1)
            else if(root.page===0 && root.expanded)root.openPresentation(0,root.focusPane)
            else root.showFullScreen()
        }
    }
    Shortcut {
        sequence:"Escape"
        autoRepeat:false
        enabled:root.presenting || root.visibility===Window.FullScreen ||
                (root.page===5 && wall.solo>=0) || (root.page===0 && root.expanded)
        onActivated:{
            if(root.presenting)root.leavePresentation()
            else if(root.visibility===Window.FullScreen)root.showNormal()
            else if(root.page===5)wall.solo=-1
            else root.focusPane=0
        }
    }
    property int page: 0
    readonly property bool helping:page===9
    readonly property var navigationSections:[
        {title:"Monitoramento", glyph:"Monitor", tabs:[{page:0,title:"Monitor"},{page:5,title:"Mosaico"},{page:10,title:"Mapas"}]},
        {title:"Mídias", glyph:"Pasta", tabs:[{page:6,title:"Gravações"},{page:8,title:"Capturas"},{page:4,title:"Lixeira"}]},
        {title:"Atividades", glyph:"Eventos", tabs:[{page:1,title:"Eventos"},{page:3,title:"Histórico"},{page:2,title:"Registros"}]},
        {title:"Mais", glyph:"Mais", tabs:[{page:7,title:"Sobre"},{page:9,title:"Ajuda"}]}
    ]
    property var rememberedTabs:({})
    readonly property int currentSection:sectionForPage(page)
    function sectionForPage(destination){
        return navigationSections.findIndex(section=>section.tabs.some(tab=>tab.page===destination))
    }
    function selectSection(section){
        const entry=navigationSections[section]
        selectTab(rememberedTabs[entry.title] ?? entry.tabs[0].page)
    }
    function selectTab(tab){
        page=tab
    }
    function openHelp(topic){
        if(helping)return
        page=9
        guide.showTopic(topic)
    }
    Shortcut {
        sequence:"F1"
        autoRepeat:false
        enabled:!root.presenting
        onActivated:root.openHelp(root.page)
    }
    property var dataState: ({ running:false, frames:0, message:"Aguardando fonte" })
    readonly property bool activeSource: dataState.running
    readonly property bool hasFrame: dataState.frames > 0
    readonly property color bg:dark ? "#0b121b":"#f2f5f8"
    readonly property color surface:dark ? "#141f2c":"#ffffff"
    readonly property color line:dark ? "#354556":"#cbd6df"
    readonly property color edge:dark ? "#71879c":"#718296"
    readonly property color ink:dark ? "#f1f5fa":"#122338"
    readonly property color muted:dark ? "#b0c0d2":"#4c6176"
    readonly property color green:dark ? "#63e6c2":"#00634f"
    readonly property color wash:dark ? "#153d38":"#dcf5eb"
    readonly property color action:dark ? "#60e3bb":"#00735b"
    readonly property color actionHover:dark ? "#88f1d0":"#005e4a"
    readonly property color actionInk:dark ? "#062921":"#ffffff"
    readonly property color hoverFill:dark ? "#243647":"#e7eef5"
    readonly property color disabledFill:dark ? "#1c2835":"#edf1f5"
    readonly property color focusRing:dark ? "#86cbff":"#145cb4"
    readonly property color danger:dark ? "#ffaba6":"#a62230"
    readonly property color warning:dark ? "#ffd183":"#814900"
    readonly property color info:dark ? "#9ed1ff":"#125394"
    readonly property color success:dark ? "#79e6b2":"#096541"
    readonly property color dangerWash:dark ? "#442329":"#ffedf0"
    readonly property color warningWash:dark ? "#3e3017":"#fff3d9"
    readonly property color infoWash:dark ? "#172f4a":"#e7f2ff"
    readonly property color successWash:dark ? "#153c31":"#ddf7eb"
    function tone(kind){return kind==="error" ? danger:kind==="warning" ? warning:kind==="success" ? success:info}
    function toneFill(kind){return kind==="error" ? dangerWash:kind==="warning" ? warningWash:kind==="success" ? successWash:infoWash}
    color: bg
    readonly property string interfaceFont:Qt.platform.os==="windows" ? "Segoe UI":Qt.application.font.family
    font.family:interfaceFont
    readonly property real uiScale:presenting ? 1 : Math.min(1.65,Math.max(1,Math.min(width/1600,height/960)))
    readonly property real availableWidth:width/uiScale
    font.pixelSize: 14
    palette.window: surface
    palette.windowText: ink
    palette.text: ink
    palette.button: surface
    palette.buttonText: ink
    palette.base: bg
    palette.highlight: action
    palette.highlightedText: actionInk
    palette.mid: edge
    palette.link: focusRing
    palette.placeholderText: muted
    palette.toolTipBase: ink
    palette.toolTipText: surface
    palette.disabled.text: muted
    palette.disabled.buttonText: muted
    palette.disabled.windowText: muted

    function statusText(message){
        if(!message)return ""
        const dropped=/^(.+) · ([0-9]+) descartes$/.exec(message)
        if(dropped)return qsTr(dropped[1])+" · "+dropped[2]+qsTr(" descartes")
        const retry=/^Reconectando · ([0-9]+)\/3$/.exec(message)
        if(retry)return qsTr("Reconectando · %1/3").arg(retry[1])
        return qsTr(message)
    }
    function severity(message){
        if(/falha|erro |não foi possível|inválid|não confirmou|indisponível|insuficiente|negado/i.test(message))return "error"
        if(/sobrecarga|descarte|reconectando|confira|selecione|aguarde|escolha|atualize|use um/i.test(message))return "warning"
        if(/salv[ao]|exportad|verificad|aplicado|restaurad|removid|concluíd|excluíd/i.test(message))return "success"
        return "info"
    }
    function alert(message,kind){
        const level=kind || severity(message)
        if(!presenting || level==="error")toast.notify(message,level)
    }
    function markFrame() { editor.showRecord(studio.freeze(0)) }
    Connections {
        target:studio
        function onProfileLoaded(v){
            root.aiOn=false
            root.sense=v.level
            motionProfile.currentIndex=v.mode
            filterBox.currentIndex=v.filter
            bright.value=v.brightness;contrast.value=v.contrast;threshold.value=v.threshold
            analysis.restore(v)
        }
    }
    Analysis { id:analysis; enabledAI:root.aiOn; onToggleAI:root.aiOn=!root.aiOn; host:root; controller:studio; objectName:"analysis"; onFilteringChanged:root.focusPane=0 }
    Annotation {
        id:editor
        objectName:"annotation"
        host:root
        onSaved:{
            journal.reload()
            root.alert("Observação salva em Registros","success")
        }
    }
    component Txt: Text {
        color: root.ink
        font.family:root.interfaceFont
        font.pixelSize: 14
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    component ActionButton: AppButton { theme:root }
    property bool aiOn:false
    property var result:({})
    property var eventRows:[]
    property var sessionRows:[]
    function refreshLists(){
        reloadEvents()
        sessionRows=studio.history()
        journal.reload()
    }
    onAiOnChanged:{
        focusPane=0
        studio.enableAI(aiOn)
    }
    component Panel: Rectangle {
        color: root.surface
        border.color: root.line
        radius: 12
    }
    component LanguagePicker: Choice {
        property bool compact:false
        Accessible.name:qsTr("Idioma")
        model:languages.names
        translateOptions:false
        currentIndex:languages.index
        displayText:compact ? languages.code.toUpperCase():currentText
        implicitWidth:compact ? 88:224
        popupWidth:224
        onActivated:languages.select(currentIndex)
    }
    component Pick: Choice { implicitHeight:40;font.pixelSize:14 }
    function applyProfile() {
        studio.configure(filterBox.currentIndex, bright.value, contrast.value, threshold.value)
    }
    FileDialog {
        id: profileDialog
        defaultSuffix: "json"
        nameFilters: [qsTr("Perfis (*.json)")]
        onAccepted: {
            if (fileMode===FileDialog.SaveFile) studio.exportProfile(selectedFile)
            else {
                const values = studio.importProfile(selectedFile)
                if (!values.length) return
                filterBox.currentIndex=values[0]
                bright.value=values[1]
                contrast.value=values[2]
                threshold.value=values[3]
                root.applyProfile()
            }
        }
    }
    component Step: Rectangle {
        required property SpinBox field
        required property bool increase
        readonly property bool available:field.enabled && (increase ? field.value<field.to:field.value>field.from)
        x:increase ? field.width-width-2:2
        y:2;width:32;height:field.height-4;radius:5
        color:!available ? "transparent":(increase ? field.up.pressed:field.down.pressed) ? root.wash:
              (increase ? field.up.hovered:field.down.hovered) ? root.hoverFill:"transparent"
        Text {
            anchors.centerIn:parent;text:parent.increase ? "+":"−"
            font.pixelSize:20;color:parent.available ? root.ink:root.muted
        }
    }
    component Parameter: SpinBox {
        id:numberField
        background:Rectangle {
            radius:7;color:numberField.enabled ? root.surface:root.disabledFill
            border.color:numberField.activeFocus ? root.focusRing:numberField.enabled ? root.edge:root.line
            border.width:numberField.activeFocus ? 2:1
        }
        hoverEnabled:true
        up.indicator:Step {field:numberField;increase:true}
        down.indicator:Step {field:numberField;increase:false}
        implicitWidth:root.availableWidth<990 ? 112:124
        implicitHeight: 36
        editable: true
        leftPadding: 34
        rightPadding: 34
        onValueModified: root.applyProfile()
    }
    component Viewport: Panel {
        id: pane
        readonly property int number:original ? 1 : ai ? 3 : 2
        readonly property bool projected:root.projectedPane===number
        readonly property int headerMargin:width<330 ? 10:18
        property bool original
        property bool ai:false
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.fillHeight: true
        RowLayout {
            height: 48
            anchors {
                left:parent.left
                right:parent.right
                leftMargin:pane.headerMargin
                rightMargin:pane.headerMargin
            }
            Txt {
                objectName:pane.number===2 ? "processedTitle":""
                text: pane.original ? qsTr("Original") : !pane.ai ? qsTr("Processada") : !root.result.id ?
                      qsTr("IA local") : qsTr("IA  ·  ")+root.result.boxes.length+"  ·  "+root.result.ms+" ms"
                font.weight: Font.DemiBold
                font.pixelSize: pane.width<330 ? 14:16
                Layout.fillWidth: true
            }
            Pick {
                id: localFilter
                Accessible.name:qsTr("Filtro visual da imagem processada")
                visible: !pane.original && !pane.ai
                Layout.preferredWidth: pane.width<330 ? 96:Math.min(184,pane.width-146)
                popupWidth:Math.max(width,184)
                implicitHeight: 34
                model: root.filterNames
                currentIndex: filterBox.currentIndex
                onActivated: { filterBox.currentIndex=currentIndex; root.applyProfile() }
            }
            Txt {
                visible:pane.original && monitorCamera.active
                text:"● REC"
                color:root.danger
                font.bold:true
            }
            ActionButton {
                id:monitorToolsButton
                objectName:"openMonitorCameraTools"
                visible:pane.original
                text:"Controles"
                compact:true
                implicitHeight:32
                selected:monitorTools.opened
                onClicked:monitorTools.showAt(monitorToolsButton)
            }
            ActionButton {
                visible:pane.ai && analysis.filtering
                compact:true
                selected:root.aiProcessed
                text:"Processada"; glyph:"Comparar"
                Accessible.name:qsTr("Alternar o fundo da vista de IA")
                implicitHeight:32
                onClicked:root.aiProcessed=!root.aiProcessed
            }
            ActionButton {
                visible:pane.ai
                compact:pane.width<370
                enabled:!!root.result.id && !journal.exporting
                implicitHeight:32
                text:"Revisar"
                onClicked:editor.showRecord(studio.freeze(-1))
            }
            ActionButton {
                compact:pane.width<430
                text:root.expanded ? "Comparar" : "Ampliar"
                implicitHeight:32
                flatStyle:true
                onClicked:root.focusPane=root.expanded ? 0 : pane.original ? 1 : pane.ai ? 3 : 2
            }
        }
        Rectangle {
            parent:pane.projected ? projection : pane
            objectName:"monitorImage"+pane.number
            anchors { fill: parent; topMargin:pane.projected ? 0:48; margins:pane.projected ? 0:7 }
            radius:pane.projected ? 0:8
            color:pane.projected ? "black" : root.dark ? "#0e161f" : "#f4f7f9"
            Canvas {
                id: grid
                anchors.fill: parent
                visible: !root.hasFrame
                property color dots: root.line
                onDotsChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.clearRect(0,0,width,height)
                    ctx.fillStyle = dots
                    for(let x=12;x<width;x+=22)
                        for(let y=12;y<height;y+=22) ctx.fillRect(x,y,1.4,1.4)
                }
            }
            Column {
                id:emptyPreview
                visible: !root.hasFrame
                anchors.centerIn: parent
                width:Math.max(0,parent.width-16)
                spacing:parent.height<144 ? 6:14
                Rectangle {
                    visible:emptyPreview.parent.height>=105
                    width:emptyPreview.parent.height<144 ? 42:60
                    height:width
                    radius:width*0.3
                    anchors.horizontalCenter: parent.horizontalCenter
                    color: root.wash
                    Canvas {
                        anchors.centerIn: parent
                        width: 32; height: 32
                        property color stroke: root.green
                        onStrokeChanged: requestPaint()
                        onPaint: {
                            let c = getContext("2d")
                            c.clearRect(0,0,32,32)
                            c.strokeStyle=stroke
                            c.lineWidth=1.8
                            c.lineJoin="round"
                            c.beginPath()
                            if(pane.original) {
                                c.roundedRect(2,8,19,16,3,3)
                                c.moveTo(21,13); c.lineTo(29,9); c.lineTo(29,23); c.lineTo(21,19)
                            } else {
                                c.arc(16,16,12,0,2*Math.PI)
                                c.moveTo(16,4); c.lineTo(16,28)
                                for(let y=9;y<25;y+=4){c.moveTo(16,y);c.lineTo(24,y)}
                            }
                            c.stroke()
                        }
                    }
                }
                Txt {
                    width:parent.width
                    horizontalAlignment:Text.AlignHCenter
                    text: pane.original ? qsTr("Sem vídeo") : qsTr("Aguardando imagem")
                    font.pixelSize: emptyPreview.parent.width<245 ? 15:17
                    font.weight: Font.DemiBold
                }
                Txt {
                    visible:emptyPreview.parent.height>=75
                    width:parent.width
                    horizontalAlignment:Text.AlignHCenter
                    wrapMode:Text.WordWrap
                    color: root.muted
                    text: pane.original ? qsTr("Inicie a câmera ou abra um arquivo.") : qsTr("O resultado aparecerá aqui.")
                }
            }
            Txt {
                visible:pane.ai && root.hasFrame && !root.result.id
                anchors.centerIn:parent
                color:root.muted
                text:qsTr("Analisando imagem…")
            }
            LiveView {
                id:viewportView
                objectName:pane.original ? "monitorOriginalLiveView" : pane.ai ? "monitorAiLiveView":"monitorProcessedLiveView"
                anchors.fill:parent
                host:root
                state:pane.ai ? ({
                    frames:root.result.id ? root.result.frame || 1:0,
                    width:root.result.width || root.dataState.width,
                    height:root.result.height || root.dataState.height,
                    meta:{session:root.result.session || ""}
                }):root.dataState
                clean:pane.projected
                ptzAvailable:monitorCamera.canPan || monitorCamera.canZoom
                onPtzRequested:button=>monitorTools.showAt(button,true)
                onExpand:{
                    if(pane.projected)root.leavePresentation()
                    else if(root.focusPane===pane.number)root.openPresentation(0,pane.number)
                    else root.focusPane=pane.number
                }
                sourcePath:{
                    if((!pane.visible && !pane.projected) || !root.hasFrame)return ""
                    if(pane.ai){
                        if(!root.result.id)return ""
                        return "image://frames/"+(root.aiProcessed && analysis.filtering && root.result.processed ?
                            "result-processed/":"result/")+root.result.id
                    }
                    return "image://frames/"+(pane.original ? "a":"b")+
                           (pane.original && monitorCamera.previewSide>0 ? "/q"+monitorCamera.previewSide+"/":"")+root.dataState.revision
                }
                annotations: [
                    Item {
                        anchors.fill:parent
                        Repeater {
                            model:pane.ai ? root.result.boxes || [] :
                                pane.original && highlight.checked && root.hasFrame ? root.dataState.regions:[]
                            Rectangle {
                                id:annotation
                                required property int index
                                required property var modelData
                                x:modelData.x*parent.width
                                y:modelData.y*parent.height
                                width:modelData.w*parent.width
                                height:modelData.h*parent.height
                                color:"transparent"
                                border.width:2
                                border.color:pane.ai ? "#50f3ce":"#ffd264"
                                Rectangle {
                                    visible:pane.ai
                                    color:"#092821"
                                    height:20
                                    width:caption.implicitWidth+10
                                    y:annotation.y>=20 ? -20:0
                                    x:Math.min(0,annotation.parent.width-annotation.x-width)
                                    Text {
                                        id:caption
                                        anchors.centerIn:parent
                                        font.pixelSize:12
                                        font.bold:true
                                        color:"#88ffdc"
                                        text:pane.ai && annotation.modelData.label ?
                                             (annotation.width<105 ? String(annotation.index+1) :
                                                qsTr(annotation.modelData.label)+" "+Math.round(annotation.modelData.score*100)+"%"):""
                                    }
                                }
                            }
                        }
                    }
                ]
            }
            CameraTools {
                id:monitorTools
                objectName:pane.original ? "monitorCameraTools":pane.ai ? "monitorAiCameraTools":"monitorProcessedCameraTools"
                controlKey:"Monitor"+pane.number
                host:root
                tile:monitorCamera
                recorder:library
                gallery:root.photoGallery
                picture:viewportView
                processed:!pane.original && !pane.ai
                onConfigureSource:wall.openSource(0)
                onConfigureAnalysis:analysis.open()
            }
        }
    }
    Item {
        id:monitorCamera
        readonly property int index:0
        readonly property var channel:studio
        readonly property var state:root.dataState
        readonly property bool masked:analysis.masked
        readonly property bool filtering:analysis.filtering
        readonly property bool ai:root.aiOn
        property string title:studio.channelName()
        property var streamInfo:studio.streamOptions()
        property bool canPan:false
        property bool canZoom:false
        property bool motorBusy:false
        property bool active:false
        property bool stalled:false
        property int quality:0
        readonly property int previewSide:[0,640,1280,1920,3840][quality]
        property string recordStatus:""
        function toggleAI(){root.aiOn=!root.aiOn}
        Timer {
            interval:1000
            repeat:true
            running:root.page===0 && monitorCamera.state.running
            onRunningChanged:if(!running)monitorCamera.stalled=false
            onTriggered:monitorCamera.stalled=studio.health().stalled
        }
        Connections {
            target:studio
            function onPtzChanged(pan,zoom,busy){
                monitorCamera.canPan=pan
                monitorCamera.canZoom=zoom
                monitorCamera.motorBusy=busy
            }
            function onQualityChanged(){monitorCamera.streamInfo=studio.streamOptions()}
            function onChannelNameChanged(){monitorCamera.title=studio.channelName()}
            function onRecording(text,active){monitorCamera.recordStatus=text;monitorCamera.active=active}
        }
    }
    readonly property var filterNames: studio.filters()
    readonly property int selectedFilter:filterBox.currentIndex
    function selectFilter(index){
        filterBox.currentIndex=index
        root.applyProfile()
    }
    readonly property var photoGallery:gallery
    QtObject { id:filterBox; property int currentIndex:0 }
    Popup {
        id: enlarged
        modal:true
        anchors.centerIn:parent
        width: Math.min(650,root.width-100)
        height: Math.min(490,root.height-80)
        background:Panel {}
        onClosed: largeImage.source=""
        contentItem:Image {
            id:largeImage
            fillMode:Image.PreserveAspectFit
            cache:false
            MouseArea { anchors.fill:parent; onClicked:enlarged.close() }
        }
    }
    function reloadEvents() { eventRows=studio.events() }
    function scheduleEventRefresh(){
        if(!eventRefresh.running)eventRefresh.start()
    }
    function scheduleSessionRefresh(){
        if(!sessionRefresh.running)sessionRefresh.start()
    }
    Timer {id:eventRefresh;interval:250;onTriggered:if(root.page===1)root.reloadEvents()}
    Timer {id:sessionRefresh;interval:250;onTriggered:if(root.page===3)root.sessionRows=studio.history()}
    Connections {
        target:languages
        function onChanged(){if(root.page===3)root.sessionRows=studio.history()}
    }
    onPageChanged: {
        const section=sectionForPage(page)
        if(section>=0)rememberedTabs[navigationSections[section].title]=page
        if(page===1) reloadEvents()
        if(page===2) journal.reload()
        if(page===3) sessionRows=studio.history()
        if(page===4) bin.reload()
        if(page===6) library.reload()
        if(page===8) gallery.reload()
    }
    Connections {
        target: studio
        function onAiResult(data) {
            root.result=data
            if(data.error) {
                root.aiOn=false
                root.alert("IA indisponível. Confira o modelo e o ONNX Runtime.")
            }
        }
        function onUpdateView(state) {
            if (state.eventCount!==root.dataState.eventCount && root.page===1)root.scheduleEventRefresh()
            root.dataState = state
            if (!state.running) root.sessionRows = studio.history()
        }
        function onNotice(message) { root.alert(message) }
    }
    FileDialog {
        id: video
        title: qsTr("Abrir vídeo local")
        nameFilters: [qsTr("Vídeos (*.avi *.mp4 *.mov *.mkv *.webm *.m4v)")]
        onAccepted: studio.file(selectedFile)
    }
    FolderDialog {
        id: saveFolder
        title: qsTr("Salvar original e processada em PNG")
        onAccepted: studio.save(selectedFolder)
    }
    MessageBar {id:toast;host:root;objectName:"noticeBar"}
    ColumnLayout {
        id:workspace
        objectName:"workspace"
        transformOrigin:Item.TopLeft
        scale:root.uiScale
        width:root.width/scale
        height:root.height/scale
        spacing: 0
        Rectangle {
            Layout.fillWidth: true
            visible:!root.presenting
            implicitHeight:56
            color:root.surface
            Rectangle {anchors.bottom:parent.bottom;width:parent.width;height:1;color:root.line}
            RowLayout {
                anchors.fill:parent
                anchors.leftMargin:root.availableWidth<1030 ? 12:22
                anchors.rightMargin:anchors.leftMargin
                spacing:root.availableWidth<1030 ? 8:16
                Image {
                    source:root.availableWidth<1090 ? "qrc:/images/app/app.png":root.dark ? "qrc:/images/app/visnexo-dark.svg":"qrc:/images/app/visnexo-light.svg"
                    sourceSize.width:480
                    Layout.preferredWidth:root.availableWidth<1090 ? 40:root.availableWidth<1120 ? 124:150
                    Layout.preferredHeight:44
                    fillMode:Image.PreserveAspectFit
                    Accessible.name:"Visnexo"; Accessible.role:Accessible.Graphic
                }
                Rectangle {Layout.preferredHeight:28;implicitWidth:1;color:root.line}
                RowLayout {
                    Layout.fillWidth:true
                    Layout.maximumWidth:820
                    Layout.alignment:Qt.AlignHCenter
                    spacing:root.availableWidth<1030 ? 1:4
                    Repeater {
                        model:root.navigationSections
                        NavItem {
                            required property int index
                            required property var modelData
                            objectName:"section"+index
                            theme:root
                            text:modelData.title
                            glyph:modelData.glyph
                            Layout.fillWidth:true
                            Layout.preferredWidth:1
                            horizontal:true
                            selected:root.currentSection===index
                            onClicked:root.selectSection(index)
                        }
                    }
                }
                Rectangle {Layout.preferredHeight:28;implicitWidth:1;color:root.line}
                LanguagePicker {
                    objectName:"menuLanguage"
                    compact:true
                }
                ActionButton {
                    objectName:"themeToggle"
                    compact:root.availableWidth<1220 || (root.availableWidth>=1510 && root.availableWidth<1580)
                    text:root.dark ? "Claro":"Escuro"
                    Accessible.name:root.dark ? qsTr("Usar tema claro"):qsTr("Usar tema escuro")
                    onClicked:root.dark=!root.dark
                }
            }
        }
        Rectangle {
            objectName:"sectionTabs"
            Layout.fillWidth:true
            visible:!root.presenting
            implicitHeight:46
            color:root.surface
            Rectangle {anchors.bottom:parent.bottom;width:parent.width;height:1;color:root.line}
            RowLayout {
                anchors.left:parent.left
                anchors.leftMargin:root.availableWidth<1050 ? 14:24
                anchors.verticalCenter:parent.verticalCenter
                spacing:6
                Repeater {
                    model:root.currentSection>=0 ? root.navigationSections[root.currentSection].tabs:[]
                    ActionButton {
                        required property var modelData
                        objectName:"navigation"+modelData.page
                        text:modelData.title
                        flatStyle:!selected
                        selected:root.page===modelData.page
                        implicitHeight:34
                        Accessible.role:Accessible.PageTab
                        Accessible.selected:selected
                        onClicked:root.selectTab(modelData.page)
                    }
                }
            }
        }
        StackLayout {
            currentIndex: root.helping ? 7:root.page===10 ? 9:root.page
            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.margins: root.presenting ? 0:root.availableWidth<1050 ? 14:24
            ColumnLayout {
                spacing: root.height<700 ? 6 : 12
                RowLayout {
                    Txt { text:root.width<950 ? "C1" : "Monitor · C1"; font.pixelSize:root.width<950 ? 18 : 24; font.bold:true; Layout.fillWidth:true }
                    Txt {
                        color:root.muted
                        visible:root.hasFrame && root.availableWidth>1420
                        text:root.hasFrame ? Qt.formatDateTime(new Date(root.dataState.meta.utc),"dd/MM/yyyy  HH:mm:ss") : ""
                    }
                    ActionButton {
                        text:"Tela cheia";compact:true;enabled:root.hasFrame;onClicked:root.openPresentation(0,root.focusPane || 1)
                    }
                    ActionButton {
                        text:"Capturar agora"; glyph:"Capturas"; compact:true; enabled:root.hasFrame && !gallery.saving; onClicked:gallery.capture(0,false)
                    }
                    ActionButton {
                        text:"Configurações"; glyph:"Ajustes"; compact:root.availableWidth<1180; selected:analysis.masked
                        onClicked:analysis.open()
                    }
                    ActionButton {
                        text:root.aiOn ? "IA ligada" : "Ativar IA"
                        glyph:"IA"
                        selected:root.aiOn
                        onClicked:root.aiOn=!root.aiOn
                    }
                    ActionButton {
                        text:"Marcar"
                        primary:root.hasFrame
                        enabled:root.hasFrame && !journal.exporting
                        onClicked:root.markFrame()
                    }
                    ActionButton {
                        glyph:eventPolicy.enabled ? "Eventos":"Pausar"; compact:root.availableWidth<920
                        text: !eventPolicy.enabled ? "Eventos pausados" : root.dataState.storageError ? "Falha ao registrar" :
                              (root.dataState.activity ? qsTr("● Movimento") : qsTr("Eventos")) + "  ·  " + (root.dataState.eventCount || 0)
                        danger:eventPolicy.enabled && !!root.dataState.storageError;selected: eventPolicy.enabled && !!root.dataState.activity
                        onClicked:root.page=1
                    }
                    BusyIndicator { running: root.activeSource && !root.hasFrame; implicitWidth:24; implicitHeight:24 }
                    Rectangle {
                        readonly property string level:root.severity(root.dataState.message)
                        readonly property color tint:level==="error" ? root.danger : level==="warning" ? root.warning : root.activeSource && root.hasFrame ? root.success : root.muted
                        implicitHeight:32
                        implicitWidth:Math.min(root.availableWidth<1120 ? 164:220,statusText.implicitWidth+36)
                        color:level==="error" || level==="warning" ? root.toneFill(level) : root.activeSource && root.hasFrame ? root.successWash : root.hoverFill
                        radius:7
                        SymbolIcon {anchors.left:parent.left;anchors.leftMargin:8;anchors.verticalCenter:parent.verticalCenter;side:16
                            glyph:parent.level==="error" ? "Erro":parent.level==="warning" ? "Aviso" : root.activeSource ? "Eventos":"Monitor";ink:parent.tint}
                        Txt {id:statusText; anchors.left:parent.left;anchors.leftMargin:29;anchors.right:parent.right;anchors.rightMargin:6
                            anchors.verticalCenter:parent.verticalCenter;font.pixelSize:13;color:parent.tint;text:root.statusText(root.dataState.message)
                            ToolTip.visible:truncated && statusHover.hovered;ToolTip.text:text;HoverHandler{id:statusHover}}
                    }
                }
                Panel {
                    implicitHeight: 68
                    Layout.fillWidth: true
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 13
                        spacing: 9
                        Pick {
                            id: inputs
                            Accessible.name:qsTr("Câmera USB")
                            Layout.fillWidth: true
                            Layout.minimumWidth: 80
                            translateOptions:false
                            model: studio.devices()
                            displayText: root.activeSource && root.dataState.meta?.source?.startsWith("C1 · Rede") ? monitorCamera.title :
                                         root.activeSource && root.dataState.meta?.source?.startsWith("C1 · Arquivo") ? qsTr("Arquivo local") :
                                         count ? currentText : qsTr("Sem câmera")
                            enabled: !root.activeSource
                        }
                        ActionButton {
                            text:"Atualizar";compact:true
                            implicitWidth:40
                            Accessible.name:qsTr("Atualizar câmeras")
                            enabled: !root.activeSource
                            onClicked: inputs.model=studio.devices()
                        }
                        Pick {
                            id: mode
                            Accessible.name:qsTr("Resolução USB solicitada")
                            model:root.usbSizes
                            enabled: !root.activeSource
                            implicitWidth:root.availableWidth<960 ? 174:207
                        }
                        ActionButton {
                            primary:!root.activeSource;danger:root.activeSource
                            enabled: root.activeSource || inputs.count>0
                            text:root.activeSource ? "Parar" : "Iniciar"
                            onClicked: root.activeSource ? studio.stop() : studio.camera(inputs.currentIndex, mode.currentIndex, inputs.currentText)
                        }
                        ActionButton {
                            text:"Rede local"; glyph:"Wi-Fi"; compact:root.availableWidth<1020
                            enabled: !root.activeSource
                            onClicked:wall.searchNetwork()
                        }
                        ActionButton { text:"Abrir vídeo"; compact:root.availableWidth<950; enabled:!root.activeSource; onClicked:video.open() }
                        ActionButton { text:"Salvar par"; compact:root.availableWidth<950; enabled:root.hasFrame && analysis.filtering; onClicked:saveFolder.open() }
                    }
                }
                RowLayout {
                    spacing:8
                    visible:!root.expanded
                    Txt { text:qsTr("Movimento"); color:root.muted }
                    Pick {
                        id:motionProfile
                        Accessible.name:qsTr("Perfil de movimento")
                        model:["Geral","Voo rápido","Movimento lento"]
                        implicitWidth:159
                        onActivated:studio.setMotionMode(currentIndex)
                    }
                    Txt { text:qsTr("Sensibilidade"); color:root.muted }
                    Pick {
                        id:monitorLevel
                        Accessible.name:qsTr("Sensibilidade ao movimento")
                        model:sensitivity.model
                        currentIndex:root.sense
                        implicitWidth:103
                        onActivated:root.sense=currentIndex
                    }
                    Item { Layout.fillWidth:true }
                    CheckField { id:highlight; checked:true; text:qsTr("Destacar áreas") }
                    CheckField {
                        id:monitorPhotos
                        enabled:eventPolicy.enabled
                        checked:root.keepPhotos
                        text:qsTr("Miniaturas")
                        onToggled:root.keepPhotos=checked
                    }
                }
                RowLayout {
                    spacing: 16
                    Viewport { original:true; visible:!root.expanded || root.focusPane===1 }
                    Viewport { visible:analysis.filtering && (!root.expanded || root.focusPane===2) }
                    Viewport { ai:true; visible:root.aiOn && (!root.expanded || root.focusPane===3) }
                }
                RowLayout {
                    spacing: 8
                    visible:analysis.filtering && (!root.expanded || root.focusPane===2)
                    Txt { text:qsTr("Brilho"); color:root.muted }
                    Parameter { id:bright;Accessible.name:qsTr("Brilho"); from:-100; to:100; value:0 }
                    Txt { text:qsTr("Contraste %"); color:root.muted }
                    Parameter { id:contrast;Accessible.name:qsTr("Contraste em porcentagem"); from:10; to:300; value:100 }
                    Txt { text:qsTr("Limiar"); color:root.muted }
                    Parameter { id:threshold;Accessible.name:qsTr("Limiar"); from:0; to:255; value:128; enabled:[6,7,11,12].includes(filterBox.currentIndex) }
                    Item { Layout.fillWidth:true }
                    ActionButton {
                        text:"Importar"; compact:root.availableWidth<940
                        onClicked:{ profileDialog.fileMode=FileDialog.OpenFile; profileDialog.open() }
                    }
                    ActionButton {
                        text:"Exportar"; compact:root.availableWidth<940
                        onClicked:{ profileDialog.fileMode=FileDialog.SaveFile; profileDialog.open() }
                    }
                }
                Txt {
                    visible:root.aiOn && !root.expanded
                    Layout.fillWidth:true
                    color:root.muted
                    text:root.result.id ? root.result.detector+" · "+root.result.backend+qsTr("   ·   Quadro ")+root.result.frame+"   ·   "+
                         (root.result.boxes.length ? root.result.boxes.map((b,i)=>(i+1)+". "+qsTr(b.label)+" "+Math.round(b.score*100)+"%").join("   ·   ") : qsTr("Sem sugestões acima do limiar")) :
                         qsTr("Inferência local   ·   As sugestões precisam de revisão")
                }
                Panel {
                    Layout.fillWidth: true
                    implicitHeight: root.height<700 ? 60 : 78
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 12
                        Repeater {
                            model:[
                                {title:qsTr("Resolução"),icon:"Tela cheia",hint:qsTr("Largura × altura em pixels recebidos da fonte.")},
                                {title:qsTr("FPS medido"),icon:"Fluxo",hint:qsTr("Média de quadros recebidos por segundo desde o início do fluxo atual.")},
                                {title:qsTr("Quadros lidos"),icon:"Quadros",hint:qsTr("Total de quadros decodificados nesta sessão, incluindo os que não chegaram à prévia.")},
                                {title:qsTr("Prévia pulada"),icon:"Pular",hint:qsTr("Quadros substituídos na tela porque outro mais recente chegou. A gravação tem contadores próprios.")},
                                {title:qsTr("Processamento"),icon:"Tempo",hint:qsTr("Tempo para aplicar os filtros e preparar as imagens do último quadro, em milissegundos.")},
                                {title:qsTr("Taxa do fluxo"),icon:"Fluxo",hint:qsTr("Taxa em kb/s informada pelo leitor de vídeo, quando disponível. Não mede o tráfego instantâneo da rede.")}
                            ]
                            Column {
                                id:metric
                                Layout.fillWidth:true
                                Layout.preferredWidth:1
                                Layout.minimumWidth:0
                                spacing: 4
                                Row {
                                    spacing:6
                                    SymbolIcon { glyph:modelData.icon;side:16;ink:index===3 && root.dataState.skipped>0 ? root.warning:root.muted }
                                    Txt {width:Math.max(0,metric.width-22);elide:Text.ElideRight;text:modelData.title;color:root.muted;font.pixelSize:13}
                                }
                                Txt {
                                    width:metric.width;elide:Text.ElideRight
                                    font.pixelSize:root.availableWidth<1000 ? 16:19
                                    color:index===3 && root.dataState.skipped>0 ? root.warning:root.ink
                                    font.weight:Font.DemiBold
                                    text: !root.hasFrame ? "—" : [root.dataState.inputResolution,
                                        root.dataState.fps.toFixed(2),root.dataState.frames,
                                        root.dataState.skipped,root.dataState.ms.toFixed(2)+" ms",
                                        root.dataState.bitrateKbps>0 ? Math.round(root.dataState.bitrateKbps)+" kb/s":"—"][index]
                                }
                                HoverHandler {id:metricHover}
                                ToolTip.visible:metricHover.hovered
                                ToolTip.delay:350
                                ToolTip.text:modelData.hint
                            }
                        }
                        ActionButton {text:"Ajuda";compact:true;onClicked:root.openHelp(0)}
                    }
                }
            }
            ColumnLayout {
                id:eventsPage
                spacing:12
                property int configChannel:0
                property var options:studio.eventOptions()
                property string filterDevice:""
                property string since:""
                property string until:""
                property int filterLabel:-1
                readonly property var labels:["Pendente","Ave","Inseto","Outro movimento","Falso alarme","Inconclusivo","Inseto voador","Inseto rastejante"]
                readonly property bool filtered:!!filterDevice || !!since || !!until || filterLabel>=0
                readonly property var filteredRows:root.eventRows.filter(row=>
                    (eventFilter.eventsViewChannel===0 || String(row.source).startsWith("C"+eventFilter.eventsViewChannel+" · ")) &&
                    (!filterDevice || row.deviceId===filterDevice) && (!since || row.day>=since) &&
                    (!until || row.day<=until) && (filterLabel<0 || row.label===filterLabel))
                function validDay(value){
                    if(!value)return true
                    if(!/^\d{4}-\d{2}-\d{2}$/.test(value))return false
                    const day=new Date(value+"T00:00:00Z")
                    return !isNaN(day.getTime()) && day.toISOString().slice(0,10)===value
                }
                function selectChannel(index){configChannel=index;options=channels[index].eventOptions()}
                function updateOptions(level,preview){
                    if(configChannel===0){root.sense=level;root.keepPhotos=preview}
                    else channels[configChannel].observe(level,preview)
                    options=channels[configChannel].eventOptions()
                }
                onVisibleChanged:if(visible)selectChannel(configChannel)
                Dialog {
                    id:eventFilters
                    parent:Overlay.overlay;anchors.centerIn:parent;modal:true;width:Math.min(475,parent.width-24)
                    title:qsTr("Filtros de eventos")
                    property var cameras:[]
                    property string error:""
                    onOpened:{
                        const known=studio.savedDevices().filter(entry=>entry.valid)
                        for(const row of root.eventRows)
                            if(row.deviceId && !known.some(entry=>entry.id===row.deviceId))
                                known.push({id:row.deviceId,name:row.source})
                        cameras=known
                        cameraFilter.currentIndex=Math.max(0,cameras.findIndex(entry=>entry.id===eventsPage.filterDevice)+1)
                        tagFilter.currentIndex=eventsPage.filterLabel+1
                        dateFrom.text=eventsPage.since
                        dateTo.text=eventsPage.until
                        error=""
                    }
                    contentItem:ColumnLayout {
                        Pick {id:cameraFilter;Layout.fillWidth:true;translateOptions:false;Accessible.name:qsTr("Câmera cadastrada")
                            model:[qsTr("Qualquer câmera")].concat(eventFilters.cameras.map(entry=>entry.name))}
                        Pick {id:tagFilter;Layout.fillWidth:true;model:["Todas as classificações"].concat(eventsPage.labels)
                            Accessible.name:qsTr("Classificar evento")}
                        RowLayout {
                            TextField {id:dateFrom;Layout.fillWidth:true;maximumLength:10;placeholderText:qsTr("De (AAAA-MM-DD)");Accessible.name:placeholderText}
                            TextField {id:dateTo;Layout.fillWidth:true;maximumLength:10;placeholderText:qsTr("Até (AAAA-MM-DD)");Accessible.name:placeholderText}
                        }
                        Txt {visible:!!eventFilters.error;Layout.fillWidth:true;wrapMode:Text.WordWrap;color:root.danger;text:eventFilters.error}
                    }
                    footer:DialogButtonBox {
                        ActionButton {text:"Limpar";onClicked:{
                            eventsPage.filterDevice="";eventsPage.since="";eventsPage.until="";eventsPage.filterLabel=-1
                            eventPager.page=0;eventFilters.close()
                        }}
                        ActionButton {text:"Aplicar";primary:true;onClicked:{
                            const from=dateFrom.text.trim(),to=dateTo.text.trim()
                            if(!eventsPage.validDay(from) || !eventsPage.validDay(to) || (from && to && from>to)){
                                eventFilters.error=qsTr("Confira o período no formato AAAA-MM-DD.")
                                return
                            }
                            eventsPage.since=from;eventsPage.until=to
                            eventsPage.filterDevice=eventFilters.cameras[cameraFilter.currentIndex-1]?.id || ""
                            eventsPage.filterLabel=tagFilter.currentIndex-1
                            eventPager.page=0;eventFilters.close()
                        }}
                    }
                }
                RowLayout {
                    Txt { text:qsTr("Eventos de movimento"); font.pixelSize:23; font.bold:true; Layout.fillWidth:true }
                    CheckField {
                        objectName:"logEvents"
                        text:qsTr("Registrar eventos em todos os canais")
                        checked:eventPolicy.enabled
                        onToggled:eventPolicy.enabled=checked
                    }
                    ActionButton {text:"Ajuda";compact:true;onClicked:root.openHelp(1)}
                }
                Txt {
                    Layout.fillWidth:true; wrapMode:Text.WordWrap
                    text:!eventPolicy.enabled ? qsTr("Eventos pausados. A análise e as gravações continuam. Os eventos anteriores ficam disponíveis.") :
                         qsTr("Um evento marca o início de um movimento detectado na imagem. Luz, chuva e sombras também podem gerar eventos. Aumente o intervalo para reduzir a quantidade de registros.")
                    color:eventPolicy.enabled ? root.info:root.warning
                }
                RowLayout {
                    Txt { text:qsTr("Intervalo por canal"); color:root.muted }
                    Pick {
                        objectName:"eventInterval"
                        readonly property var durations:[0,10,30,60,300]
                        model:["Sem limite","10 s","30 s","1 min","5 min"]
                        currentIndex:durations.indexOf(eventPolicy.interval)
                        enabled:eventPolicy.enabled
                        implicitWidth:141
                        Accessible.name:qsTr("Intervalo por canal")
                        onActivated:eventPolicy.interval=durations[currentIndex]
                    }
                    Item {Layout.fillWidth:true}
                    Pick {
                        model:[qsTr("Todos os canais")].concat(root.channelCodes);translateOptions:false
                        implicitWidth:172;Accessible.name:qsTr("Filtrar por canal")
                        onActivated:{eventPager.page=0;eventsViewChannel=currentIndex}
                        property int eventsViewChannel:0
                        id:eventFilter
                    }
                    ActionButton {text:"Filtros";glyph:"Filtro";selected:eventsPage.filtered;onClicked:eventFilters.open()}
                }
                RowLayout {
                    Txt {text:qsTr("Ajustar canal")}
                    Pick {
                        model:root.channelCodes.map((_,index)=>wall.channelLabel(index));translateOptions:false
                        implicitWidth:Math.min(176,root.availableWidth*0.23);Accessible.name:qsTr("Ajustar canal")
                        onActivated:eventsPage.selectChannel(currentIndex)
                    }
                    Item {Layout.fillWidth:true}
                    Txt { text:qsTr("Sensibilidade") }
                    Pick {
                        id: sensitivity
                        model:["Baixa","Média","Alta"]
                        currentIndex:eventsPage.options.sensitivity
                        implicitWidth:110
                        onActivated:eventsPage.updateOptions(currentIndex,eventsPage.options.preview)
                    }
                    CheckField {
                        id:snapshots
                        enabled:eventPolicy.enabled
                        text:qsTr("Salvar miniaturas")
                        checked:eventsPage.options.preview
                        onToggled:eventsPage.updateOptions(eventsPage.options.sensitivity,checked)
                    }
                }
                Txt {text:qsTr("Miniaturas são opcionais e valem para novos eventos do canal escolhido.");color:root.muted;Layout.fillWidth:true;wrapMode:Text.WordWrap}
                Batch {id:eventSelection;pager:eventPager;kind:"events";onCompleted:root.reloadEvents()}
                ListView {
                    id:activity
                    model:eventPager.items
                    Layout.fillWidth:true
                    Layout.fillHeight:true
                    clip:true
                    spacing:8
                    delegate:Panel {
                        id:eventCard
                        property var activityRow: modelData
                        color:eventSelection.has(activityRow) ? root.wash:root.surface
                        border.color:eventSelection.has(activityRow) ? root.green:root.line
                        width:activity.width-12
                        height:Math.max(122,Math.max(eventInfo.implicitHeight,eventControls.implicitHeight)+24)
                        RowLayout {
                            anchors.fill:parent
                            anchors.margins:12
                            spacing:12
                            SelectRow {batch:eventSelection;entry:activityRow}
                            Rectangle {
                                Layout.preferredWidth:eventCard.width<900 ? 108:145
                                Layout.fillHeight:true
                                color:root.bg
                                radius:6
                                Image {
                                    anchors.fill:parent
                                    fillMode:Image.PreserveAspectFit
                                    source:modelData.picture ? "image://frames/event/"+modelData.key : ""
                                    cache:false
                                }
                                MouseArea {
                                    anchors.fill:parent
                                    enabled:modelData.picture
                                    cursorShape:Qt.PointingHandCursor
                                    activeFocusOnTab:enabled
                                    Accessible.role:Accessible.Button
                                    Accessible.name:qsTr("Ampliar miniatura do evento ")+activityRow.key
                                    Accessible.onPressAction:showEvent()
                                    Keys.onReturnPressed:showEvent()
                                    Keys.onSpacePressed:showEvent()
                                    Rectangle {anchors.fill:parent;visible:parent.activeFocus;color:"transparent";border.width:2;border.color:root.focusRing}
                                    onClicked:showEvent()
                                    function showEvent(){
                                        largeImage.source="image://frames/event/"+modelData.key
                                        enlarged.open()
                                    }
                                }
                                Txt { anchors.centerIn:parent; text:qsTr("Sem miniatura"); color:root.muted; visible:!modelData.picture }
                            }
                            ColumnLayout {
                                id:eventInfo
                                Layout.minimumWidth:0;Layout.fillWidth:true
                                Txt { Layout.fillWidth:true; text:activityRow.source; textFormat:Text.PlainText; font.pixelSize:16; font.bold:true }
                                Txt { Layout.fillWidth:true; text:activityRow.time; color:root.muted }
                                Txt { Layout.fillWidth:true; wrapMode:Text.WordWrap
                                    text:qsTr("Quadro %1 · %2% da área analisada mudou").arg(activityRow.frame)
                                        .arg(Number(activityRow.percent).toLocaleString(Qt.locale(languages.code.replace("-","_")),"f",2))
                                    color:root.muted }
                            }
                            ColumnLayout {
                                id:eventControls
                                Layout.maximumWidth:188
                                ActionButton {
                                    text:"Abrir gravação";glyph:"Gravações";Layout.fillWidth:true
                                    onClicked:library.openEvent(activityRow.key)
                                }
                                ActionButton {
                                    text:"Anotar imagem";glyph:"Marcar"
                                    enabled:activityRow.picture && !journal.exporting
                                    Layout.fillWidth:true
                                    onClicked: editor.showRecord(studio.freeze(activityRow.key))
                                }
                                Txt {text:qsTr("Classificar evento");color:root.muted;font.pixelSize:12}
                                Pick {
                                    Layout.fillWidth:true
                                    implicitWidth:178
                                    model:eventsPage.labels
                                    Accessible.name:qsTr("Classificar evento")
                                    property var row: activityRow
                                    currentIndex:row.label
                                    onActivated:{
                                        if(!studio.review(row.key,currentIndex))root.alert("Falha ao salvar revisão","error")
                                        root.reloadEvents()
                                    }
                                }
                            }
                            ActionButton {
                                objectName:"eventTrash"+activityRow.key
                                text:"Lixeira";compact:true
                                Accessible.name:qsTr("Mover evento para a lixeira")
                                onClicked:{
                                    if(studio.moveToTrash("events",activityRow.key))root.reloadEvents()
                                    else root.alert("Não foi possível mover o evento para a lixeira.")
                                }
                            }
                        }
                    }
                    EmptyState { theme:root;visible:!activity.count;glyph:eventPolicy.enabled ? "Eventos":"Pausar"
                        heading:eventsPage.filtered || eventFilter.eventsViewChannel ? qsTr("Nenhum resultado") : eventPolicy.enabled ? qsTr("Nenhum evento registrado"):qsTr("Eventos pausados")
                        hint:eventsPage.filtered || eventFilter.eventsViewChannel ? qsTr("Altere os filtros ou limpe a pesquisa.") :
                             eventPolicy.enabled ? qsTr("Inicie uma fonte com a detecção de movimento ligada. Os episódios aparecerão aqui."):qsTr("Ative o registro acima para salvar novos episódios de movimento.") }
                    ScrollBar.vertical: ScrollBar {}
                }
                Pager { id:eventPager; host:root; view:activity;records:eventsPage.filteredRows }
            }
            Journal {
                id:journal
                host:root
                onEditRecord:function(key){editor.showRecord(studio.loadSample(key))}
            }
            ColumnLayout {
                spacing:16
                RowLayout {
                    Txt { text:qsTr("Histórico de sessões"); font.pixelSize:24; font.bold:true; Layout.fillWidth:true }
                }
                Batch {id:historySelection;pager:sessionPager;kind:"sessions";onCompleted:root.sessionRows=studio.history()}
                ListView {
                    id:sessions
                    Layout.fillHeight:true
                    Layout.fillWidth:true
                    clip:true
                    spacing:6
                    model:sessionPager.items
                    delegate:Panel {
                        width:sessions.width-12
                        color:historySelection.has(modelData) ? root.wash:root.surface
                        border.color:historySelection.has(modelData) ? root.green:root.line
                        height:Math.max(64,sessionDescription.implicitHeight+22)
                        RowLayout {
                            anchors.fill:parent; anchors.margins:10
                            SelectRow {batch:historySelection;entry:modelData}
                            Txt {id:sessionDescription;Layout.fillWidth:true; text:modelData.text;textFormat:Text.PlainText;wrapMode:Text.Wrap }
                            ActionButton {
                                text:"Lixeira"; compact:true; enabled:!root.activeSource
                                onClicked:if(studio.moveToTrash("sessions",modelData.key)) root.sessionRows=studio.history()
                            }
                        }
                    }
                    EmptyState { theme:root;visible:!sessions.count;glyph:"Histórico";heading:qsTr("Nenhuma sessão concluída");hint:qsTr("Ao encerrar uma fonte, você poderá consultar aqui o desempenho da sessão.") }
                    ScrollBar.vertical: ScrollBar {}
                }
                Pager { id:sessionPager; host:root; view:sessions; records:root.sessionRows }
            }
            Trash { id:bin; host:root }
            Mosaic { id:wall; host:root; recordings:library; photoGallery:gallery; primaryAnalysis:analysis }
            Recordings { id:library; host:root; objectName:"library" }
            ColumnLayout {
                spacing:12
                RowLayout {
                    Image {source:"qrc:/images/app/app.png";Layout.preferredHeight:56;Layout.preferredWidth:56;fillMode:Image.PreserveAspectFit}
                    ColumnLayout {
                        spacing:1
                        Txt { text:"Visnexo";font.pixelSize:26;font.bold:true }
                        Txt { text:Qt.application.version;color:root.muted }
                    }
                    Item {Layout.fillWidth:true}
                    Txt {text:qsTr("Idioma");color:root.muted}
                    LanguagePicker {objectName:"aboutLanguage"}
                }
                Rectangle {Layout.fillWidth:true;height:1;color:root.line}
                Help {id:guide;host:root;visible:root.helping;Layout.fillWidth:true;Layout.fillHeight:true}
                ScrollView {
                    id:aboutScroll
                    visible:!root.helping
                    Layout.fillWidth:true
                    Layout.fillHeight:true
                    contentWidth:availableWidth
                    clip:true
                    ScrollBar.vertical.policy: ScrollBar.AsNeeded
                    ColumnLayout {
                    width:aboutScroll.availableWidth
                    spacing:10
                    Txt {text:qsTr("Autores");font.pixelSize:18;font.bold:true}
                    RowLayout {
                        Layout.fillWidth:true
                        spacing:12
                        Repeater {
                            model:[
                                {name:"INformigados",account:"informigados",photo:"informigados"},
                                {name:"Alex Brito",account:"alexbritodev",photo:"alex-brito-dev"}
                            ]
                            Panel {
                                id:authorCard
                                required property var modelData
                                Layout.fillWidth:true
                                Layout.preferredWidth:1
                                implicitHeight:104
                                Item {
                                    anchors.fill:parent
                                    anchors.margins:12
                                    Image {
                                        id:authorPhoto
                                        objectName:"authorPhoto"+authorCard.modelData.account
                                        source:"qrc:/images/authors/"+authorCard.modelData.photo+".png"
                                        width:76
                                        height:76
                                        anchors.verticalCenter:parent.verticalCenter
                                        fillMode:Image.PreserveAspectCrop
                                        Accessible.ignored:true
                                    }
                                    Column {
                                        anchors.left:authorPhoto.right
                                        anchors.leftMargin:12
                                        anchors.right:parent.right
                                        anchors.verticalCenter:parent.verticalCenter
                                        spacing:0
                                        Txt {
                                            objectName:"authorName"+authorCard.modelData.account
                                            text:authorCard.modelData.name
                                            font.pixelSize:17
                                            font.bold:true
                                        }
                                        ActionButton {
                                            text:"github.com/"+authorCard.modelData.account
                                            glyph:"Link"
                                            flatStyle:true
                                            implicitHeight:34
                                            width:Math.min(parent.width,implicitWidth)
                                            Accessible.name:text
                                            onClicked:Qt.openUrlExternally("https://"+text)
                                        }
                                    }
                                }
                            }
                        }
                    }
                    Txt { text:qsTr("Atalhos de visualização");font.pixelSize:18;font.bold:true }
                    Repeater {
                        model:[[qsTr("Duplo clique"),qsTr("Amplia a câmera. Repita para ocupar a tela inteira.")],
                               ["Esc",qsTr("Volta uma etapa sem interromper as fontes.")],
                               ["F11",qsTr("Alterna a tela cheia. No Mosaico, projeta a grade atual.")],
                               [qsTr("Roda e arraste"),qsTr("Ajusta o zoom e a posição da imagem no Mosaico.")]]
                        RowLayout {
                            required property var modelData
                            spacing:18
                            Label {
                                text:parent.modelData[0];Layout.preferredWidth:144;padding:6;horizontalAlignment:Text.AlignHCenter
                                color:root.green;font.weight:Font.DemiBold;background:Rectangle {radius:6;color:root.wash}
                            }
                            Txt {text:parent.modelData[1];Layout.fillWidth:true;wrapMode:Text.WordWrap}
                        }
                    }
                    Txt {text:qsTr("Análise local");font.pixelSize:18;font.bold:true}
                    Txt {Layout.fillWidth:true;wrapMode:Text.WordWrap;color:root.muted;text:qsTr("As áreas amarelas indicam movimento. Revise as sugestões da IA. A pontuação de uma sugestão não mede a precisão no seu ambiente. Falso colorido não mede temperatura.")}
                    Txt {text:qsTr("Tecnologias e referências");font.pixelSize:18;font.bold:true}
                    Flow {
                        Layout.fillWidth:true
                        spacing:6
                        Repeater {
                            model:[
                                {name:"Qt",url:"https://www.qt.io/"},
                                {name:"OpenCV",url:"https://opencv.org/"},
                                {name:"SQLite",url:"https://www.sqlite.org/"},
                                {name:"ONNX Runtime",url:"https://onnxruntime.ai/"},
                                {name:"DirectML",url:"https://github.com/microsoft/DirectML"},
                                {name:"YOLOX",url:"https://github.com/Megvii-BaseDetection/YOLOX"}
                            ]
                            ActionButton {
                                required property var modelData
                                text:modelData.name
                                glyph:"Link"
                                onClicked:Qt.openUrlExternally(modelData.url)
                            }
                        }
                    }
                    }
                }
            }
            Photos { id:gallery; host:root; objectName:"gallery" }
            Maps {host:root;mosaic:wall}
        }
    }
    Item {
        id:projection
        anchors.fill:parent
        visible:root.projectedPane!==0
        z:10
        HoverHandler {enabled:projection.visible;onPointChanged:if(projection.visible)exitDelay.restart()}
        onVisibleChanged:if(visible)exitDelay.restart()
        Timer {id:exitDelay;interval:2200}
        FullscreenViewBar {
            id:projectionFilters
            objectName:"monitorFullscreenTools"
            z:2
            anchors.top:parent.top
            anchors.left:parent.left
            anchors.margins:14
            visible:root.projectedPane>0
            host:root
            filters:root.filterNames
            effect:root.selectedFilter
            processed:root.projectedPane===2 || (root.projectedPane===3 && root.aiProcessed && analysis.filtering)
            filtering:analysis.filtering
            aiAvailable:root.aiOn || root.projectedPane===3
            aiSelected:root.projectedPane===3
            onVariantRequested:{
                if(aiSelected)root.aiProcessed=!root.aiProcessed
                else root.projectedPane=processed ? 1:2
            }
            onAiRequested:root.projectedPane=aiSelected ? (analysis.filtering ? 2:1):3
            onEffectSelected:index=>root.selectFilter(index)
        }
        ActionButton {
            z:2; anchors.top:parent.top;anchors.right:parent.right;anchors.margins:14
            text:qsTr("Sair da tela cheia  ·  Esc");glyph:"Fechar"
            visible:exitDelay.running || hovered
            onClicked:root.leavePresentation()
        }
        Label {
            z:2;anchors.left:parent.left;anchors.top:projectionFilters.visible ? projectionFilters.bottom:parent.top;anchors.margins:14
            visible:!root.activeSource; text:qsTr("Último quadro");color:"white";padding:6
            background:Rectangle{radius:5;color:"#253443"}
        }
    }
}
