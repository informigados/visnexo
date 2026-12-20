import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: editor
    required property var host
    signal saved()
    property var meta: ({})
    property var boxes: []
    property bool saving: false
    property int version: 0
    property int selected: -1
    property real zoom: 1
    modal: true
    anchors.centerIn: parent
    width: host.width-32
    height: host.height-32
    padding: 18
    closePolicy: Popup.NoAutoClose
    background: Rectangle { color:host.surface; border.color:host.line; radius:14 }
    function showRecord(info) {
        if (!info.utc) { host.alert("Imagem indisponível ou operação em andamento","warning"); return }
        meta=info
        boxes=info.boxes || []
        selected=-1
        zoom=1
        viewport.contentX=0
        viewport.contentY=0
        negative.checked=!!info.negative
        category.currentIndex=0
        site.text=info.site || ""
        notes.text=info.notes || ""
        split.currentIndex=info.split || 0
        error.text=""
        photo.source="image://frames/frozen/"+(++version)
        open()
    }
    function removeBox(index) {
        boxes=boxes.filter((_,i)=>i!==index)
        selected=-1
    }
    onClosed: { photo.source=""; studio.discard() }
    Connections {
        target: studio
        function onSampleSaved(ok,message) {
            if (!editor.saving) return
            editor.saving=false
            if (ok) { editor.close(); editor.saved() }
            else error.text=qsTr(message)
        }
    }
    component Caption: Label { color:host.muted; font.pixelSize:13; textFormat:Text.PlainText }
    contentItem: ColumnLayout {
        spacing:10
        enabled: !editor.saving
        RowLayout {
            Label {
                text: editor.meta.ai ? qsTr("Revisar sugestões da IA") : editor.meta.id ? qsTr("Editar registro") : qsTr("Marcar observação")
                color:host.ink; font.pixelSize:21; font.bold:true
                Layout.fillWidth:true
            }
            Caption { Layout.maximumWidth:editor.width*0.55;elide:Text.ElideMiddle;text:(editor.meta.source || "")+"   ·   "+(editor.meta.time || "")+qsTr("   ·   Quadro ")+(editor.meta.frame || 0) }
        }
        RowLayout {
            spacing:16
            ColumnLayout {
                Layout.fillWidth:true
                Layout.fillHeight:true
                RowLayout {
                    Caption {
                        text:negative.checked ? qsTr("Exemplo negativo") : qsTr("Arraste sobre cada objeto para marcar.")
                        elide:Text.ElideRight
                        Layout.fillWidth:true
                    }
                    AppButton { theme:editor.host;text:"Reduzir";compact:true;implicitHeight:34;implicitWidth:36; enabled:editor.zoom>1; onClicked:editor.zoom/=2 }
                    Label { text:editor.zoom+"×"; color:host.ink }
                    AppButton { theme:editor.host;text:"Aproximar";compact:true;implicitHeight:34;implicitWidth:36; enabled:editor.zoom<8; onClicked:editor.zoom*=2 }
                }
                Rectangle {
                    Layout.fillWidth:true
                    Layout.fillHeight:true
                    radius:8
                    color:host.bg
                    Flickable {
                        id:viewport
                        anchors.fill:parent
                        anchors.margins:6
                        clip:true
                        interactive:false
                        contentWidth:width*editor.zoom
                        contentHeight:height*editor.zoom
                        ScrollBar.horizontal:ScrollBar { policy:editor.zoom>1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }
                        ScrollBar.vertical:ScrollBar { policy:editor.zoom>1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }
                        Image {
                            id:photo
                            width:viewport.contentWidth
                            height:viewport.contentHeight
                            fillMode:Image.PreserveAspectFit
                            cache:false
                            Item {
                                id:plane
                                anchors.centerIn:parent
                                width:photo.paintedWidth
                                height:photo.paintedHeight
                                clip:true
                                Repeater {
                                    model:editor.boxes
                                    Rectangle {
                                        x:modelData.x*plane.width
                                        y:modelData.y*plane.height
                                        width:modelData.w*plane.width
                                        height:modelData.h*plane.height
                                        color:"#175ae3b6"
                                        border.color:index===editor.selected ? "#ffce63" : "#5ae3b6"
                                        border.width:index===editor.selected ? 3:2
                                        Rectangle {anchors.fill:parent;anchors.margins:-1;color:"transparent";border.color:"#10232c"}
                                        Rectangle {
                                            color:parent.border.color
                                            width:18; height:18
                                            Text { anchors.centerIn:parent; text:index+1; color:"#08251f"; font.bold:true }
                                        }
                                    }
                                }
                                MouseArea {
                                    id:draw
                                    objectName:"drawArea"
                                    anchors.fill:parent
                                    enabled:!negative.checked
                                    cursorShape:Qt.CrossCursor
                                    property real startX:0
                                    property real startY:0
                                    property real endX:0
                                    property real endY:0
                                    onPressed: function(mouse) {
                                        startX=endX=mouse.x
                                        startY=endY=mouse.y
                                    }
                                    onPositionChanged: function(mouse) {
                                        endX=Math.max(0,Math.min(width,mouse.x))
                                        endY=Math.max(0,Math.min(height,mouse.y))
                                    }
                                    onReleased: {
                                        if (outline.width<3 || outline.height<3 || editor.boxes.length>=100) return
                                        editor.boxes=editor.boxes.concat([{x:outline.x/width,y:outline.y/height,
                                            w:outline.width/width,h:outline.height/height,label:category.currentText}])
                                        editor.selected=editor.boxes.length-1
                                        list.positionViewAtEnd()
                                    }
                                    Rectangle {
                                        id:outline
                                        visible:draw.pressed
                                        x:Math.min(draw.startX,draw.endX); y:Math.min(draw.startY,draw.endY)
                                        width:Math.abs(draw.startX-draw.endX); height:Math.abs(draw.startY-draw.endY)
                                        color:"#205ae3b6"; border.color:"#5ae3b6"; border.width:2
                                    }
                                }
                            }
                        }
                    }
                }
                Caption {
                    text:editor.meta.event ? qsTr("Origem • miniatura do evento") :
                         editor.meta.position>=0 ? qsTr("Posição no vídeo • ")+(editor.meta.position/1000).toFixed(2)+" s" :
                         qsTr("Quadro congelado para revisão")
                }
            }
            ColumnLayout {
                Layout.preferredWidth:258
                Layout.maximumWidth:258
                spacing:6
                Caption { text:qsTr("Categoria da próxima marcação");font.bold:true;color:editor.host.ink }
                Choice { id:category; Accessible.name:qsTr("Categoria da próxima marcação");model:studio.classes(); Layout.fillWidth:true; enabled:!negative.checked }
                CheckField { id:negative; text:qsTr("Sem objetos (negativo)"); enabled:!editor.boxes.length }
                ListView {
                    id:list
                    Layout.fillWidth:true
                    Layout.fillHeight:true
                    clip:true
                    spacing:3
                    model:editor.boxes
                    Label {
                        anchors.centerIn:parent
                        visible:list.count===0
                        text:negative.checked ? qsTr("Exemplo negativo"):qsTr("Nenhuma marcação")
                        color:editor.host.muted
                    }
                    delegate:RowLayout {
                        width:list.width-10
                        AppButton {
                            theme:editor.host;glyph:""
                            Layout.fillWidth:true
                            text:(index+1)+"   "+qsTr(modelData.label)
                            selected:index===editor.selected
                            Accessible.name:qsTr("Marcação ")+(index+1)+", "+qsTr(modelData.label)+(selected ? qsTr(", selecionada"):"")
                            onClicked:editor.selected=index
                        }
                        AppButton { theme:editor.host;text:qsTr("Remover marcação ")+(index+1);compact:true;glyph:"Fechar";danger:true;implicitWidth:36; onClicked:editor.removeBox(index) }
                    }
                    ScrollBar.vertical:ScrollBar {}
                }
                Caption { text:qsTr("Detalhes do registro");font.bold:true;color:editor.host.ink }
                TextField { id:site;Accessible.name:qsTr("Local da observação"); placeholderText:qsTr("Local, ex. Jardim"); maximumLength:80; Layout.fillWidth:true }
                Choice { id:split; Accessible.name:qsTr("Conjunto de dados"); model:["Pendente","Treino","Validação","Teste"]; Layout.fillWidth:true }
                TextField { id:notes; Accessible.name:qsTr("Notas da observação"); placeholderText:qsTr("Notas da observação"); maximumLength:500; Layout.fillWidth:true }
            }
        }
        RowLayout {
            Caption {
                id:error
                Layout.fillWidth:true
                wrapMode:Text.WordWrap
                color:host.danger
                Accessible.name:text
                visible:text.length>0
            }
            Caption {
                visible:!error.text.length
                Layout.fillWidth:true;elide:Text.ElideRight
                text:negative.checked ? qsTr("Negativo, sem marcações") : editor.boxes.length===1 ? qsTr("1 marcação") : editor.boxes.length+qsTr(" marcações")
            }
            AppButton { theme:host; glyph:"Fechar"; text:"Cancelar"; onClicked:editor.close() }
            AppButton {
                theme:host
                primary:true
                id:commit
                objectName:"saveSample"
                enabled:negative.checked || editor.boxes.length>0
                glyph:"Salvar registro"
                text:editor.saving ? "Salvando…" : "Salvar registro"
                onClicked:{
                    editor.saving=true
                    studio.storeSample(editor.boxes,site.text,notes.text,split.currentIndex,negative.checked)
                }
            }
        }
    }
}