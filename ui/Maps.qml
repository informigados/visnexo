import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtCore

ColumnLayout {
    id:maps
    objectName:"floorMaps"
    required property var host
    required property var mosaic
    spacing:10
    property var plans:[]
    property var pins:[]
    property var areas:[]
    property string planId:""
    property int selectedChannel:-1
    property url pendingImage
    property string feedback:""
    property string selectedArea:""
    property string selectedSite:""
    property real zoom:1
    property bool editingAreas:false
    property bool drawing:false
    property string redrawId:""
    property rect draft:Qt.rect(0,0,0,0)
    readonly property int planIndex:plans.findIndex(plan=>plan.id===planId)
    readonly property bool hasPlan:planIndex>=0
    readonly property var plan:hasPlan ? plans[planIndex]:null
    readonly property bool metric:!!plan?.widthMeters && !!plan?.heightMeters
    readonly property var sites:plans.map(entry=>entry.site)
        .filter((site,i,items)=>!!site && items.indexOf(site)===i).sort()
    readonly property var visiblePlans:plans.filter(entry=>!selectedSite || entry.site===selectedSite)
        .sort((a,b)=>{
            const first=parseInt(a.level),second=parseInt(b.level)
            return Number.isFinite(first) && Number.isFinite(second) && first!==second ? first-second :
                   a.level.localeCompare(b.level) || a.name.localeCompare(b.name)
        })
    readonly property var elementKinds:[qsTr("Área"),qsTr("Parede"),qsTr("Porta"),qsTr("Portão")]
    readonly property var area:areas.find(entry=>entry.id===selectedArea) || null
    readonly property var availableChannels:host.channelCodes.map((code,i)=>i)
        .filter(i=>!pins.some(pin=>pin.channel===i))
    readonly property var states:[qsTr("Inativa"),qsTr("Ativa"),qsTr("Abrindo vídeo"),qsTr("Sem novos quadros"),
        qsTr("Erro na fonte"),qsTr("Erro na gravação"),qsTr("Reconectando")]
    readonly property var tones:[host.muted,host.success,host.info,host.warning,host.danger,host.danger,host.warning]
    readonly property var stateGlyphs:["Parar","Sucesso","Tempo","Aviso","Erro","Erro","Atualizar"]
    Settings {category:"Maps";property alias activePlanId:maps.planId}

    function reload(){
        plans=studio.floorPlans()
        if(selectedSite && !sites.includes(selectedSite))selectedSite=""
        if(!visiblePlans.some(entry=>entry.id===planId))planId=visiblePlans[0]?.id || ""
        reloadPins()
        reloadAreas()
    }
    function reloadPins(){
        pins=hasPlan ? studio.floorPlanPins(planId):[]
        if(!pins.some(pin=>pin.channel===selectedChannel))selectedChannel=-1
    }
    onVisibleChanged:if(visible)reload()
    Component.onCompleted:if(visible)reload()
    onPlanIdChanged:{selectedChannel=-1;selectedArea="";drawing=false;feedback="";setZoom(1);reloadPins();reloadAreas()}
    function selectSite(site){
        selectedSite=site
        if(!visiblePlans.some(entry=>entry.id===planId))planId=visiblePlans[0]?.id || ""
    }
    function setZoom(value){
        if(!viewport)return
        const next=Math.max(1,Math.min(8,value))
        const ratio=next/zoom
        const x=(viewport.contentX+viewport.width/2)*ratio-viewport.width/2
        const y=(viewport.contentY+viewport.height/2)*ratio-viewport.height/2
        zoom=next
        viewport.contentX=Math.max(0,Math.min(x,viewport.width*(next-1)))
        viewport.contentY=Math.max(0,Math.min(y,viewport.height*(next-1)))
    }
    function number(text){return Number(String(text).trim().replace(",","."))}
    function measure(text){
        if(!text.trim())return NaN
        try{return Number.fromLocaleString(Qt.locale(),text)}catch(error){return NaN}
    }
    function meters(value){return Number(value).toLocaleString(Qt.locale(),"f",2)}
    function coordinate(value){return Number(value).toLocaleString(Qt.locale(),"f",7)}
    function reloadAreas(){
        areas=hasPlan ? studio.floorPlanAreas(planId):[]
        if(!area)selectedArea=""
    }
    function saveArea(id,name,rect,kind){
        const saved=studio.saveFloorPlanArea(planId,id,name,rect.x,rect.y,rect.width,rect.height,kind)
        if(!saved)return false
        selectedArea=saved
        reloadAreas()
        return true
    }
    function movePin(channel,x,y){
        const ok=studio.placeFloorPlanPin(planId,channel,Math.max(0,Math.min(1,x)),Math.max(0,Math.min(1,y)))
        feedback=ok ? "":qsTr("Não foi possível salvar a posição.")
        if(ok)reloadPins()
    }
    function addPin(){
        const channel=availableChannels[addChannel.currentIndex]
        if(channel===undefined)return
        const offset=pins.length%9
        movePin(channel,0.5+(offset%3)*0.06,0.5+Math.floor(offset/3)*0.06)
        if(!feedback)selectedChannel=channel
    }
    function nudgePin(channel,x,y){
        selectedChannel=channel
        movePin(channel,x,y)
        Qt.callLater(function(){
            const marker=pinList.itemAt(pins.findIndex(pin=>pin.channel===channel))
            if(marker)marker.forceActiveFocus()
        })
    }
    component Btn:AppButton {theme:maps.host}
    component Txt:Label {color:maps.host.ink;textFormat:Text.PlainText}

    FileDialog {
        id:sourceImage
        title:qsTr("Escolher imagem da planta")
        nameFilters:[qsTr("Imagens (*.png *.jpg *.jpeg *.bmp)")]
        onAccepted:{
            maps.pendingImage=selectedFile
            nameField.text=""
            nameDialog.open()
        }
    }
    Dialog {
        id:nameDialog
        parent:Overlay.overlay;anchors.centerIn:parent;modal:true
        width:Math.min(460,parent.width-24)
        title:renaming ? qsTr("Renomear planta"):maps.pendingImage.toString() ? qsTr("Adicionar planta"):qsTr("Criar planta")
        property bool renaming:false
        property string error:""
        onOpened:{error="";nameField.forceActiveFocus();nameField.selectAll()}
        function save(){
            const importing=!!maps.pendingImage.toString()
            const id=renaming ? (studio.renameFloorPlan(maps.planId,nameField.text) ? maps.planId:"") :
                importing ? studio.importFloorPlan(maps.pendingImage,nameField.text) :
                            studio.createFloorPlan(nameField.text,planFormat.currentIndex)
            if(!id){
                error=importing ? qsTr("Confira a imagem e use um nome de planta que ainda não exista."):
                               qsTr("Use um nome de planta que ainda não exista.")
                return
            }
            maps.reload()
            if(!renaming)maps.selectedSite=""
            maps.planId=id
            if(!renaming && !importing)maps.editingAreas=true
            close()
        }
        contentItem:ColumnLayout {
            TextField {
                id:nameField
                maximumLength:64;Layout.fillWidth:true
                placeholderText:qsTr("Nome da planta");Accessible.name:placeholderText
                onAccepted:if(text.trim())nameDialog.save()
            }
            Choice {
                id:planFormat
                visible:!nameDialog.renaming && !maps.pendingImage.toString()
                Layout.fillWidth:true
                model:["Horizontal","Vertical","Panorâmica"]
                Accessible.name:qsTr("Formato da planta")
            }
            Txt {visible:!!nameDialog.error;text:nameDialog.error;Layout.fillWidth:true;wrapMode:Text.WordWrap;color:maps.host.danger}
        }
        footer:DialogButtonBox {
            Btn {text:"Cancelar";onClicked:nameDialog.close()}
            Btn {text:"Salvar";primary:true;enabled:!!nameField.text.trim();onClicked:nameDialog.save()}
        }
    }
    Dialog {
        id:scaleDialog
        parent:Overlay.overlay;anchors.centerIn:parent;modal:true;width:Math.min(460,parent.width-24)
        title:qsTr("Dimensões da planta")
        property string error:""
        onOpened:{
            scaleWidth.text=maps.metric ? String(maps.plan.widthMeters):""
            scaleHeight.text=maps.metric ? String(maps.plan.heightMeters):""
            error=""
            scaleWidth.forceActiveFocus()
        }
        contentItem:ColumnLayout {
            Txt {Layout.fillWidth:true;wrapMode:Text.WordWrap;text:qsTr("Informe a largura e a altura reais de toda a planta, em metros.")}
            GridLayout {
                columns:2;Layout.fillWidth:true
                Txt {text:qsTr("Largura (m)")}
                TextField {id:scaleWidth;objectName:"floorMapScaleWidth";Layout.fillWidth:true;inputMethodHints:Qt.ImhFormattedNumbersOnly;Accessible.name:qsTr("Largura (m)")}
                Txt {text:qsTr("Altura (m)")}
                TextField {id:scaleHeight;objectName:"floorMapScaleHeight";Layout.fillWidth:true;inputMethodHints:Qt.ImhFormattedNumbersOnly;Accessible.name:qsTr("Altura (m)")}
            }
            Txt {visible:!!scaleDialog.error;text:scaleDialog.error;color:maps.host.danger;Layout.fillWidth:true;wrapMode:Text.WordWrap}
        }
        footer:DialogButtonBox {
            Btn {text:"Limpar escala";visible:maps.metric;onClicked:{
                if(studio.setFloorPlanScale(maps.planId,0,0)){maps.reload();scaleDialog.close()}
                else scaleDialog.error=qsTr("Não foi possível limpar a escala.")
            }}
            Btn {text:"Cancelar";onClicked:scaleDialog.close()}
            Btn {objectName:"floorMapSaveScale";text:"Salvar";primary:true;enabled:!!scaleWidth.text.trim() && !!scaleHeight.text.trim();onClicked:{
                if(studio.setFloorPlanScale(maps.planId,maps.number(scaleWidth.text),maps.number(scaleHeight.text))){maps.reload();scaleDialog.close()}
                else scaleDialog.error=qsTr("Use medidas entre 0,1 e 100.000 m e proporção de até 20 para 1.")
            }}
        }
    }
    Dialog {
        id:locationDialog
        parent:Overlay.overlay;anchors.centerIn:parent;modal:true;width:Math.min(460,parent.width-24)
        title:qsTr("Local e andar")
        property bool failed:false
        onOpened:{siteName.text=maps.plan.site;levelName.text=maps.plan.level;failed=false;siteName.forceActiveFocus()}
        contentItem:ColumnLayout {
            Choice {
                id:existingSite;visible:maps.sites.length>0;Layout.fillWidth:true
                model:maps.sites;translateOptions:false;displayText:qsTr("Usar local existente")
                Accessible.name:displayText;onActivated:siteName.text=currentText
            }
            TextField {id:siteName;objectName:"floorMapSiteName";Layout.fillWidth:true;maximumLength:64;placeholderText:qsTr("Nome do local ou prédio");Accessible.name:placeholderText}
            TextField {id:levelName;objectName:"floorMapLevelName";Layout.fillWidth:true;maximumLength:48;placeholderText:qsTr("Andar ou setor");Accessible.name:placeholderText}
            Txt {visible:locationDialog.failed;text:qsTr("Não foi possível salvar o local.");color:maps.host.danger}
        }
        footer:DialogButtonBox {
            Btn {text:"Cancelar";onClicked:locationDialog.close()}
            Btn {objectName:"floorMapSaveLocation";text:"Salvar";primary:true;onClicked:{
                if(studio.setFloorPlanLocation(maps.planId,siteName.text,levelName.text)){
                    maps.selectedSite=""
                    maps.reload()
                    locationDialog.close()
                }else locationDialog.failed=true
            }}
        }
    }
    Dialog {
        id:areaDialog
        parent:Overlay.overlay;anchors.centerIn:parent;modal:true;width:Math.min(440,parent.width-24)
        title:areaId ? qsTr("Editar elemento"):qsTr("Novo elemento")
        property string areaId:""
        property rect bounds
        property string error:""
        function edit(id,name,rect,kind){
            areaId=id
            bounds=rect
            areaName.text=name
            areaKind.currentIndex=kind || 0
            if(maps.metric){
                areaX.text=maps.coordinate(rect.x*maps.plan.widthMeters)
                areaY.text=maps.coordinate(rect.y*maps.plan.heightMeters)
                areaWidth.text=maps.coordinate(rect.width*maps.plan.widthMeters)
                areaHeight.text=maps.coordinate(rect.height*maps.plan.heightMeters)
            }
            areaDialog.error=""
            open()
        }
        onOpened:areaName.forceActiveFocus()
        function save(){
            const rect=maps.metric ? Qt.rect(areaX.value/maps.plan.widthMeters,areaY.value/maps.plan.heightMeters,
                                             areaWidth.value/maps.plan.widthMeters,areaHeight.value/maps.plan.heightMeters):bounds
            if(maps.saveArea(areaId,areaName.text,rect,areaKind.currentIndex))close()
            else areaDialog.error=qsTr("Não foi possível salvar a área.")
        }
        contentItem:ColumnLayout {
            Choice {id:areaKind;model:maps.elementKinds;translateOptions:false;Layout.fillWidth:true;Accessible.name:qsTr("Tipo de elemento")}
            TextField {id:areaName;objectName:"floorMapAreaName";Layout.fillWidth:true;maximumLength:64;placeholderText:qsTr("Ex.: Frente, fundos ou galpão")
                Accessible.name:qsTr("Nome da área");onAccepted:if(text.trim())areaDialog.save()}
            GridLayout {
                columns:2;visible:maps.metric;Layout.fillWidth:true
                MeasureField {id:areaX;placeholderText:qsTr("Distância da esquerda (m)")}
                MeasureField {id:areaY;placeholderText:qsTr("Distância do topo (m)")}
                MeasureField {id:areaWidth;placeholderText:qsTr("Largura (m)")}
                MeasureField {id:areaHeight;placeholderText:qsTr("Altura (m)")}
            }
            Txt {visible:!!areaDialog.error;text:areaDialog.error;color:maps.host.danger;Layout.fillWidth:true;wrapMode:Text.WordWrap}
        }
        footer:DialogButtonBox {
            Btn {text:"Cancelar";onClicked:areaDialog.close()}
            Btn {objectName:"floorMapSaveArea";text:"Salvar";primary:true;enabled:!!areaName.text.trim();onClicked:areaDialog.save()}
        }
    }
    component MeasureField:TextField {
        Layout.fillWidth:true
        Accessible.name:placeholderText
        inputMethodHints:Qt.ImhFormattedNumbersOnly
        readonly property real value:maps.measure(text)
    }
    Dialog {
        id:pinDialog
        parent:Overlay.overlay;anchors.centerIn:parent;modal:true;width:Math.min(440,parent.width-24)
        title:qsTr("Posição da câmera")
        onOpened:{
            const pin=maps.pins.find(item=>item.channel===maps.selectedChannel)
            pinX.text=maps.coordinate(pin.x*maps.plan.widthMeters)
            pinY.text=maps.coordinate(pin.y*maps.plan.heightMeters)
            pinError.text=""
        }
        contentItem:ColumnLayout {
            MeasureField {id:pinX;placeholderText:qsTr("Distância da esquerda (m)")}
            MeasureField {id:pinY;placeholderText:qsTr("Distância do topo (m)")}
            Txt {id:pinError;visible:!!text;Layout.fillWidth:true;wrapMode:Text.WordWrap;color:maps.host.danger}
        }
        footer:DialogButtonBox {
            Btn {text:"Cancelar";onClicked:pinDialog.close()}
            Btn {text:"Salvar";primary:true;onClicked:{
                if(studio.placeFloorPlanPin(maps.planId,maps.selectedChannel,pinX.value/maps.plan.widthMeters,pinY.value/maps.plan.heightMeters)){
                    maps.reloadPins()
                    pinDialog.close()
                }else pinError.text=qsTr("Informe uma posição dentro dos limites da planta.")
            }}
        }
    }
    Dialog {
        id:removeDialog
        parent:Overlay.overlay;anchors.centerIn:parent;modal:true
        width:Math.min(460,parent.width-24)
        title:qsTr("Excluir esta planta?")
        contentItem:ColumnLayout {
            Txt {Layout.fillWidth:true;text:qsTr("A planta e seus marcadores serão excluídos. Os canais e as gravações serão mantidos.");wrapMode:Text.WordWrap}
        }
        footer:DialogButtonBox {
            Btn {text:"Cancelar";onClicked:removeDialog.close()}
            Btn {text:"Excluir";danger:true;onClicked:{
                const ok=studio.removeFloorPlan(maps.planId)
                if(ok)maps.reload()
                else maps.feedback=qsTr("Não foi possível excluir a planta.")
                removeDialog.close()
            }}
        }
    }
    RowLayout {
        Layout.fillWidth:true
        Txt {text:qsTr("Mapas");font.pixelSize:24;font.bold:true}
        Choice {
            id:planPicker
            visible:maps.hasPlan
            model:maps.visiblePlans.map(plan=>plan.level ? plan.level+" · "+plan.name:plan.name)
            translateOptions:false;Layout.fillWidth:true;Layout.minimumWidth:90
            currentIndex:maps.visiblePlans.findIndex(plan=>plan.id===maps.planId);Accessible.name:qsTr("Planta selecionada")
            onActivated:maps.planId=maps.visiblePlans[currentIndex].id
        }
        Item {Layout.fillWidth:true;visible:!maps.hasPlan}
        Btn {id:addPlan;text:"Adicionar planta";glyph:"Aproximar";primary:true;onClicked:addMenu.open()
            Menu {
                id:addMenu
                y:addPlan.height
                MenuItem {text:qsTr("Criar planta");onTriggered:{
                    nameDialog.renaming=false
                    maps.pendingImage=""
                    nameField.text=""
                    planFormat.currentIndex=0
                    nameDialog.open()
                }}
                MenuItem {text:qsTr("Importar imagem");onTriggered:{nameDialog.renaming=false;sourceImage.open()}}
            }
        }
        Btn {visible:maps.hasPlan;text:"Renomear planta";glyph:"Revisar";compact:maps.width<900;onClicked:{
            maps.pendingImage=""
            nameDialog.renaming=true
            nameField.text=maps.plans[maps.planIndex].name
            nameDialog.open()
        }}
        Btn {visible:maps.hasPlan;text:"Excluir planta";glyph:"Lixeira";compact:true;danger:true;onClicked:removeDialog.open()}
    }
    RowLayout {
        visible:maps.hasPlan
        Layout.fillWidth:true
        Choice {
            objectName:"floorMapSiteFilter"
            model:[qsTr("Todos os locais")].concat(maps.sites);translateOptions:false
            Layout.preferredWidth:155;Layout.minimumWidth:100
            currentIndex:maps.selectedSite ? maps.sites.indexOf(maps.selectedSite)+1:0
            Accessible.name:qsTr("Filtrar por local")
            onActivated:maps.selectSite(currentIndex ? maps.sites[currentIndex-1]:"")
        }
        Btn {objectName:"floorMapLocation";text:"Local e andar";glyph:"Pasta";compact:maps.width<870;onClicked:locationDialog.open()}
        Btn {objectName:"floorMapScale";text:"Dimensões da planta";glyph:"Ajustes";compact:maps.width<870;onClicked:scaleDialog.open()}
        Txt {
            text:maps.metric ? maps.meters(maps.plan.widthMeters)+" × "+maps.meters(maps.plan.heightMeters)+" m":qsTr("Sem escala métrica")
            Layout.fillWidth:true;Layout.minimumWidth:0;elide:Text.ElideRight
        }
        Btn {text:"Reduzir zoom";glyph:"Reduzir";compact:true;enabled:maps.zoom>1;onClicked:maps.setZoom(maps.zoom/1.4)}
        Btn {objectName:"floorMapZoomIn";text:"Ampliar mapa";glyph:"Aproximar";compact:true;enabled:maps.zoom<8;onClicked:maps.setZoom(maps.zoom*1.4)}
        Btn {text:"Ajustar à tela";glyph:"Preencher";compact:true;onClicked:maps.setZoom(1)}
        Txt {text:Math.round(maps.zoom*100)+"%";Accessible.name:qsTr("Zoom")+" "+text}
    }
    Item {
        visible:!maps.hasPlan
        Layout.fillHeight:true;Layout.fillWidth:true
        EmptyState {
            theme:maps.host;glyph:"Mapas"
            heading:qsTr("Nenhuma planta adicionada")
            hint:qsTr("Crie uma planta ou importe a imagem de um local para posicionar as câmeras.")
        }
    }
    RowLayout {
        visible:maps.hasPlan
        Layout.fillWidth:true;Layout.fillHeight:true
        spacing:10
        Rectangle {
            id:canvas
            objectName:"floorMapCanvas"
            Layout.fillWidth:true;Layout.fillHeight:true;Layout.minimumWidth:180
            color:maps.host.surface;border.color:maps.host.line;radius:10;clip:true
            Flickable {
                id:viewport
                anchors.fill:parent;clip:true
                contentWidth:width*maps.zoom;contentHeight:height*maps.zoom
                boundsBehavior:Flickable.StopAtBounds
                interactive:maps.zoom>1 && !maps.drawing
                ScrollBar.vertical:ScrollBar {}
                ScrollBar.horizontal:ScrollBar {}
                WheelHandler {
                    acceptedModifiers:Qt.ControlModifier
                    onWheel:event=>{if(event.angleDelta.y)maps.setZoom(maps.zoom*(event.angleDelta.y>0 ? 1.25:0.8))}
                }
                Item {
                    width:viewport.contentWidth;height:viewport.contentHeight
            Image {
                id:planImage
                objectName:"floorPlanImage"
                anchors.fill:parent;anchors.margins:25
                source:maps.visible && maps.plan?.imported ? "image://frames/floor-plan/"+maps.planId:""
                fillMode:Image.PreserveAspectFit
                cache:false
                asynchronous:true
            }
            EmptyState {
                visible:planImage.status===Image.Error
                theme:maps.host;glyph:"Aviso";heading:qsTr("Planta indisponível");hint:""
            }
            Item {
                id:paper
                objectName:"floorMapPaper"
                anchors.centerIn:planImage
                readonly property real aspect:maps.metric ? maps.plan.widthMeters/maps.plan.heightMeters:maps.plan?.aspect || 4/3
                readonly property real gridStep:{
                    if(!maps.metric)return 0
                    const target=Math.max(maps.plan.widthMeters,maps.plan.heightMeters)/12
                    const base=Math.pow(10,Math.floor(Math.log(target)/Math.LN10))
                    return base*(target/base<=1 ? 1:target/base<=2 ? 2:target/base<=5 ? 5:10)
                }
                width:maps.plan?.imported ? planImage.paintedWidth:Math.min(planImage.width,planImage.height*aspect)
                height:maps.plan?.imported ? planImage.paintedHeight:width/aspect
                visible:!!maps.plan && (!maps.plan?.imported || planImage.status===Image.Ready)
                Rectangle {
                    anchors.fill:parent;visible:!maps.plan?.imported
                    color:maps.host.bg;border.color:maps.host.line
                    Repeater {
                        model:maps.metric ? Math.max(0,Math.ceil(maps.plan.widthMeters/paper.gridStep)-1):19
                        Rectangle {required property int index
                            x:(index+1)*paper.width*(maps.metric ? paper.gridStep/maps.plan.widthMeters:1/20)
                            width:1;height:paper.height;color:maps.host.line;opacity:0.6}
                    }
                    Repeater {
                        model:maps.metric ? Math.max(0,Math.ceil(maps.plan.heightMeters/paper.gridStep)-1):14
                        Rectangle {required property int index
                            y:(index+1)*paper.height*(maps.metric ? paper.gridStep/maps.plan.heightMeters:1/15)
                            width:paper.width;height:1;color:maps.host.line;opacity:0.6}
                    }
                }
                Repeater {
                    model:maps.areas
                    Rectangle {
                        required property var modelData
                        readonly property color elementColor:[maps.host.info,maps.host.ink,maps.host.success,maps.host.warning][modelData.kind]
                        x:modelData.x*paper.width;y:modelData.y*paper.height
                        width:modelData.w*paper.width;height:modelData.h*paper.height
                        color:Qt.rgba(elementColor.r,elementColor.g,elementColor.b,modelData.kind===0 ? 0.13:0.43)
                        border.color:elementColor;border.width:maps.selectedArea===modelData.id ? 3:1
                        Txt {
                            anchors.top:parent.top;anchors.horizontalCenter:parent.horizontalCenter
                            width:Math.max(0,parent.width-8);visible:parent.height>=17
                            text:parent.modelData.name;elide:Text.ElideRight;horizontalAlignment:Text.AlignHCenter
                            color:maps.host.ink;font.bold:true
                            background:Rectangle {color:maps.host.surface;radius:3}
                        }
                        TapHandler {enabled:maps.editingAreas && !maps.drawing;onTapped:maps.selectedArea=parent.modelData.id}
                    }
                }
                Rectangle {
                    visible:drawMouse.pressed
                    z:4
                    x:maps.draft.x*paper.width;y:maps.draft.y*paper.height
                    width:maps.draft.width*paper.width;height:maps.draft.height*paper.height
                    color:maps.host.wash;border.color:maps.host.info;border.width:2
                }
                MouseArea {
                    id:drawMouse
                    anchors.fill:parent;z:5;enabled:maps.drawing
                    preventStealing:true
                    cursorShape:Qt.CrossCursor
                    property point start
                    function resizeTo(px,py){
                        const x=Math.max(0,Math.min(1,px/width))
                        const y=Math.max(0,Math.min(1,py/height))
                        maps.draft=Qt.rect(Math.min(x,start.x),Math.min(y,start.y),Math.abs(x-start.x),Math.abs(y-start.y))
                    }
                    onPressed:mouse=>{start=Qt.point(mouse.x/width,mouse.y/height);resizeTo(mouse.x,mouse.y)}
                    onPositionChanged:mouse=>{if(pressed)resizeTo(mouse.x,mouse.y)}
                    onReleased:mouse=>{
                        resizeTo(mouse.x,mouse.y)
                        if(maps.draft.width*width<3 || maps.draft.height*height<3)return
                        maps.drawing=false
                        if(maps.redrawId && maps.area){
                            if(!maps.saveArea(maps.redrawId,maps.area.name,maps.draft,maps.area.kind))
                                maps.feedback=qsTr("Não foi possível salvar a área.")
                        } else areaDialog.edit("","",maps.draft,0)
                    }
                }
                Repeater {
                    model:maps.pins
                    delegate:Rectangle {
                        id:pin
                        required property var modelData
                        objectName:"floorPin"+modelData.channel
                        readonly property int stateCode:maps.mosaic.channelHealth(modelData.channel)
                        property real offsetX:0
                        property real offsetY:0
                        property real grabX:0
                        property real grabY:0
                        readonly property bool selected:maps.selectedChannel===modelData.channel
                        width:42;height:32;radius:16
                        x:modelData.x*paper.width+offsetX-width/2
                        y:modelData.y*paper.height+offsetY-height/2
                        z:selected ? 2:1;color:maps.host.surface
                        border.width:activeFocus || selected ? 3:2
                        border.color:activeFocus ? maps.host.focusRing:maps.tones[stateCode]
                        activeFocusOnTab:true
                        Accessible.role:Accessible.Button
                        Accessible.name:maps.mosaic.channelLabel(modelData.channel)+" · "+maps.states[stateCode]
                        Accessible.onPressAction:maps.selectedChannel=modelData.channel
                        Keys.onLeftPressed:maps.nudgePin(modelData.channel,modelData.x-0.01,modelData.y)
                        Keys.onRightPressed:maps.nudgePin(modelData.channel,modelData.x+0.01,modelData.y)
                        Keys.onUpPressed:maps.nudgePin(modelData.channel,modelData.x,modelData.y-0.01)
                        Keys.onDownPressed:maps.nudgePin(modelData.channel,modelData.x,modelData.y+0.01)
                        Keys.onReturnPressed:maps.mosaic.showChannel(modelData.channel)
                        Txt {anchors.centerIn:parent;text:maps.host.channelCodes[pin.modelData.channel];font.bold:true}
                        SymbolIcon {
                            visible:pin.stateCode>=4
                            glyph:maps.stateGlyphs[pin.stateCode];ink:maps.tones[pin.stateCode];side:12
                            anchors.right:parent.right;anchors.bottom:parent.bottom
                        }
                        ToolTip.visible:pointer.containsMouse && !pointer.pressed
                        ToolTip.text:Accessible.name
                        ToolTip.delay:280
                        MouseArea {
                            id:pointer
                            anchors.fill:parent;hoverEnabled:true;enabled:!maps.drawing;preventStealing:true
                            cursorShape:pressed ? Qt.ClosedHandCursor:Qt.OpenHandCursor
                            onPressed:mouse=>{
                                maps.selectedChannel=pin.modelData.channel
                                pin.forceActiveFocus()
                                const point=pointer.mapToItem(paper,mouse.x,mouse.y)
                                pin.grabX=point.x
                                pin.grabY=point.y
                            }
                            onPositionChanged:mouse=>{
                                if(!pressed)return
                                const point=pointer.mapToItem(paper,mouse.x,mouse.y)
                                pin.offsetX=Math.max(0,Math.min(paper.width,pin.modelData.x*paper.width+point.x-pin.grabX))-pin.modelData.x*paper.width
                                pin.offsetY=Math.max(0,Math.min(paper.height,pin.modelData.y*paper.height+point.y-pin.grabY))-pin.modelData.y*paper.height
                            }
                            onReleased:{
                                const changed=Math.abs(pin.offsetX)+Math.abs(pin.offsetY)>=3
                                const x=pin.modelData.x+pin.offsetX/paper.width
                                const y=pin.modelData.y+pin.offsetY/paper.height
                                pin.offsetX=0
                                pin.offsetY=0
                                if(changed)maps.movePin(pin.modelData.channel,x,y)
                            }
                            onCanceled:{pin.offsetX=0;pin.offsetY=0}
                            onDoubleClicked:maps.mosaic.showChannel(pin.modelData.channel)
                        }
                    }
                    id:pinList
                }
            }
                }
            }
        }
        ColumnLayout {
            Layout.preferredWidth:Math.min(270,maps.width*0.37)
            Layout.maximumWidth:Math.min(270,maps.width*0.37)
            Layout.fillHeight:true
            RowLayout {
                Layout.fillWidth:true
                Btn {text:"Câmeras";glyph:"Monitor";selected:!maps.editingAreas;Layout.fillWidth:true
                    onClicked:{maps.editingAreas=false;maps.drawing=false}}
                Btn {text:"Áreas";glyph:"Mapas";selected:maps.editingAreas;Layout.fillWidth:true
                    onClicked:maps.editingAreas=true}
            }
            ColumnLayout {
                visible:maps.editingAreas;Layout.fillWidth:true;Layout.fillHeight:true
                Btn {objectName:"floorMapDrawArea";text:maps.drawing ? "Cancelar desenho":"Desenhar área";glyph:maps.drawing ? "Fechar":"Marcar"
                    Layout.fillWidth:true;enabled:paper.visible
                    onClicked:{maps.redrawId="";maps.drawing=!maps.drawing}}
                Btn {visible:maps.metric;text:"Inserir por medidas";glyph:"Aproximar";Layout.fillWidth:true
                    onClicked:{maps.drawing=false;areaDialog.edit("","",Qt.rect(0,0,0.2,0.2),0)}}
                ListView {
                    id:areaList
                    Layout.fillWidth:true;Layout.fillHeight:true;clip:true;spacing:3
                    model:maps.areas
                    ScrollBar.vertical:ScrollBar {}
                    Txt {anchors.centerIn:parent;text:qsTr("Nenhuma área desenhada");visible:!areaList.count;color:maps.host.muted}
                    delegate:Btn {
                        required property var modelData
                        width:areaList.width-10
                        text:maps.elementKinds[modelData.kind]+" · "+modelData.name
                        translateCaption:false;glyph:"Mapas"
                        ToolTip.visible:maps.metric && (hovered || visualFocus)
                        ToolTip.text:maps.metric ? maps.meters(modelData.w*maps.plan.widthMeters)+" × "+
                            maps.meters(modelData.h*maps.plan.heightMeters)+" m":""
                        selected:maps.selectedArea===modelData.id
                        onClicked:{maps.drawing=false;maps.selectedArea=modelData.id}
                    }
                }
                RowLayout {
                    Layout.fillWidth:true
                    Btn {text:"Editar elemento";glyph:"Revisar";compact:true;enabled:!!maps.area;onClicked:{
                        const a=maps.area
                        maps.drawing=false
                        areaDialog.edit(a.id,a.name,Qt.rect(a.x,a.y,a.w,a.h),a.kind)
                    }}
                    Btn {text:"Redesenhar área";glyph:"Marcar";compact:true;enabled:!!maps.area
                        onClicked:{maps.redrawId=maps.selectedArea;maps.drawing=true}}
                    Btn {text:"Remover área";glyph:"Lixeira";compact:true;enabled:!!maps.area;onClicked:{
                        maps.drawing=false
                        if(studio.removeFloorPlanArea(maps.planId,maps.selectedArea))maps.reloadAreas()
                        else maps.feedback=qsTr("Não foi possível remover a área.")
                    }}
                }
            }
            ColumnLayout {
                visible:!maps.editingAreas;Layout.fillWidth:true;Layout.fillHeight:true
                RowLayout {
                    Layout.fillWidth:true
                    Choice {id:addChannel;Layout.fillWidth:true;Layout.minimumWidth:80;translateOptions:false
                        model:maps.availableChannels.map(channel=>maps.mosaic.channelLabel(channel))
                        Accessible.name:qsTr("Canal para adicionar")}
                    Btn {text:"Adicionar câmera";glyph:"Aproximar";compact:true
                        enabled:maps.availableChannels.length>0 && paper.visible;onClicked:maps.addPin()}
                }
                ListView {
                    id:channelsOnMap
                    Layout.fillHeight:true;Layout.fillWidth:true
                    model:maps.pins;clip:true;spacing:3
                    ScrollBar.vertical:ScrollBar {}
                    Txt {anchors.centerIn:parent;text:qsTr("Nenhuma câmera posicionada");visible:!channelsOnMap.count;color:maps.host.muted}
                    delegate:Btn {
                        required property var modelData
                        readonly property int stateCode:maps.mosaic.channelHealth(modelData.channel)
                        width:channelsOnMap.width-10
                        text:maps.mosaic.channelLabel(modelData.channel)
                        translateCaption:false
                        glyph:maps.stateGlyphs[stateCode]
                        selected:maps.selectedChannel===modelData.channel
                        Accessible.description:maps.states[stateCode]
                        ToolTip.visible:hovered || visualFocus
                        ToolTip.text:text+" · "+maps.states[stateCode]
                        onClicked:maps.selectedChannel=modelData.channel
                    }
                }
                Txt {
                    visible:maps.selectedChannel>=0
                    text:maps.selectedChannel<0 ? "":maps.states[maps.mosaic.channelHealth(maps.selectedChannel)]
                    color:maps.selectedChannel<0 ? maps.host.muted:maps.tones[maps.mosaic.channelHealth(maps.selectedChannel)]
                    font.bold:true
                }
                RowLayout {
                    Layout.fillWidth:true
                    Btn {text:"Abrir canal";glyph:"Monitor";Layout.fillWidth:true;enabled:maps.selectedChannel>=0;onClicked:maps.mosaic.showChannel(maps.selectedChannel)}
                    Btn {visible:maps.metric;text:"Posição da câmera";glyph:"Ajustes";compact:true;enabled:maps.selectedChannel>=0;onClicked:pinDialog.open()}
                    Btn {text:"Remover marcador";glyph:"Lixeira";compact:true;enabled:maps.selectedChannel>=0;onClicked:{
                        if(studio.removeFloorPlanPin(maps.planId,maps.selectedChannel))maps.reloadPins()
                        else maps.feedback=qsTr("Não foi possível remover o marcador.")
                    }}
                }
            }
        }
    }
    Flow {
        visible:maps.hasPlan
        Layout.fillWidth:true
        spacing:14
        Repeater {
            model:maps.states
            Row {
                required property string modelData
                required property int index
                spacing:5
                Rectangle {anchors.verticalCenter:parent.verticalCenter;width:9;height:9;radius:5;color:maps.tones[index]}
                Txt {text:modelData;font.pixelSize:12}
            }
        }
    }
    Txt {
        visible:maps.hasPlan
        Layout.fillWidth:true;wrapMode:Text.WordWrap
        color:maps.feedback ? maps.host.danger:maps.host.muted
        text:maps.feedback || (maps.drawing ? qsTr("Arraste na planta para definir os limites da área.") :
              maps.editingAreas ? qsTr("Selecione uma área para renomear ou redesenhar.") :
              qsTr("Arraste para posicionar · Duplo clique para abrir o canal"))
    }
}
