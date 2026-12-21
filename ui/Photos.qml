import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "." as Visnexo
import QtQuick.Dialogs

ColumnLayout {
    id:gallery
    required property var host
    property var records:[]
    property var editing:[]
    property int focusKey:0
    property bool saving:false
    property var pendingChannels:[]
    property int requested:0
    property int savedCount:0
    function captureGroup(indices){
        if(saving)return
        requested=indices.length
        savedCount=0
        let started=[]
        for(const i of indices){
            if(channels[i].snapshot("","Mosaico",false)) started.push(i)
        }
        pendingChannels=started
        saving=started.length>0
        if(!saving)host.alert(requested ? "Nenhuma captura foi iniciada." : "Nenhum canal visível com vídeo ativo e atualizado.","warning")
    }
    readonly property var defaults:["Geral","Pessoas","Veículos","Animais","Insetos","Mosaico"]
    function localTime(row){return row.utc.toLocaleString(Qt.locale(languages.code.replace("-","_")),"dddd, dd/MM/yyyy HH:mm:ss.zzz")}
    function albumName(name){return defaults.includes(name) ? qsTr(name):name}
    readonly property var albums:{
        const folders=defaults.slice(0,5)
        for(const r of records) if(!folders.includes(r.album)) folders.push(r.album)
        return folders
    }
    function reload(){records=studio.photos()}
    function capture(index,processed){
        if(saving)return
        saving=channels[index].snapshot("",album.currentIndex>0 ? album.currentText : "Geral",processed)
        if(!saving)host.alert("Confira se há imagem no canal e se os filtros estão ativos.","warning")
    }
    function edit(items){
        editing=items
        titleField.text=items[0].title
        destination.currentIndex=albums.indexOf(items[0].album)
        destination.editText=items[0].album
        editor.open()
    }
    Repeater {
        model:channels.length
        Item {
            required property int index
            visible:false
            Connections {
                target:channels[index]
                function onPhotoSaved(ok){
                    if(gallery.pendingChannels.length){
                        if(!gallery.pendingChannels.includes(index)) return
                        if(ok)gallery.savedCount++
                        gallery.pendingChannels=gallery.pendingChannels.filter(i=>i!==index)
                        if(!gallery.pendingChannels.length){
                            gallery.saving=false
                            if(gallery.savedCount)gallery.reload()
                            gallery.host.alert(qsTr("Álbum Mosaico  ·  ")+gallery.savedCount+qsTr(" de ")+gallery.requested+qsTr(" capturas salvas"),gallery.savedCount===gallery.requested ? "success" : gallery.savedCount ? "warning":"error")
                        }
                        return
                    }
                    gallery.saving=false
                    if(ok)gallery.reload()
                    gallery.host.alert(ok ? "Imagem salva em Capturas" : "Falha ao salvar a captura",ok ? "success":"error")
                }
            }
        }
    }
    component Btn:AppButton {theme:gallery.host}
    RowLayout {
        Label {text:qsTr("Capturas");font.pixelSize:24;font.bold:true;Layout.fillWidth:true}
        Choice {id:camera;Accessible.name:qsTr("Canal da captura");model:gallery.host.channelNames;implicitWidth:123}
        Choice {id:variant;Accessible.name:qsTr("Tipo de imagem");model:["Original","Processada"];implicitWidth:135}
        Btn {text:gallery.saving ? "Salvando…" : "Capturar";glyph:"Capturas";primary:true;enabled:!gallery.saving;onClicked:gallery.capture(camera.currentIndex,variant.currentIndex===1)}
    }
    RowLayout {
        Choice {id:album; translateOptions:false; displayText:currentIndex===0 ? qsTr("Todos os álbuns"):gallery.albumName(currentText); optionLabel:(name,i)=>i===0 ? qsTr("Todos os álbuns"):gallery.albumName(name);objectName:"albumFilter";Accessible.name:qsTr("Filtrar por álbum");model:["Todos os álbuns"].concat(gallery.albums);implicitWidth:220;onActivated:pager.page=0}
        Visnexo.SearchField {id:search;Accessible.name:qsTr("Pesquisar capturas");Layout.fillWidth:true;Layout.minimumWidth:0;placeholderText:qsTr("Buscar nome, dia, data, horário ou canal");onTextChanged:pager.page=0}
        Btn {text:"Limpar";glyph:"Fechar";enabled:search.text.length>0 || album.currentIndex>0;onClicked:{search.clear();album.currentIndex=0}}
    }
    Batch {id:photoSelection;kind:"photos";pager:pager;onCompleted:gallery.reload();onOrganize:items=>gallery.edit(items)}
    ListView {
        id:list;Layout.fillWidth:true;Layout.fillHeight:true;clip:true;spacing:7
        model:pager.items
        ScrollBar.vertical:ScrollBar {}
        EmptyState {
            visible:!list.count;theme:gallery.host;glyph:"Capturas"
            heading:gallery.records.length ? qsTr("Nenhum resultado"):qsTr("Nenhuma captura")
            hint:gallery.records.length ? qsTr("Experimente outro álbum ou limpe a busca."):qsTr("Abra uma câmera no Mosaico e clique em Capturar para guardar uma imagem.")
        }
        delegate:Rectangle {
            required property var modelData
            readonly property bool marked:photoSelection.has(modelData)
            width:list.width-12;height:list.width<900 ? 98 : 110;radius:10
            color:marked ? gallery.host.wash:gallery.host.surface
            border.color:marked ? gallery.host.green:gallery.host.line
            RowLayout {
                anchors.fill:parent;anchors.margins:10;spacing:12
                SelectRow {objectName:"photoCheck"+modelData.key;batch:photoSelection;entry:modelData}
                Image {
                    id:thumbnail
                    activeFocusOnTab:true
                    Accessible.role:Accessible.Button
                    Accessible.name:qsTr("Ampliar captura ")+modelData.title
                    Accessible.onPressAction:showPreview()
                    function showPreview(){gallery.focusKey=modelData.key;preview.open()}
                    Keys.onReturnPressed:showPreview()
                    Keys.onSpacePressed:showPreview()
                    Rectangle {anchors.fill:parent;visible:thumbnail.activeFocus;color:"transparent";border.color:gallery.host.info;border.width:2;radius:6}
                    Layout.preferredWidth:list.width<900 ? 106:132;Layout.fillHeight:true;fillMode:Image.PreserveAspectFit
                    source:"image://frames/thumb/"+modelData.key
                    MouseArea {anchors.fill:parent;cursorShape:Qt.PointingHandCursor;onClicked:thumbnail.showPreview()}
                }
                ColumnLayout {
                    Layout.fillWidth:true;Layout.minimumWidth:0
                    Label {text:modelData.title;font.bold:true;font.pixelSize:16;textFormat:Text.PlainText;Layout.fillWidth:true;elide:Text.ElideMiddle}
                    Label {text:gallery.localTime(modelData);color:gallery.host.muted;Layout.fillWidth:true;elide:Text.ElideRight}
                    Label {text:gallery.albumName(modelData.album)+"   ·   "+modelData.source+"   ·   "+qsTr(modelData.variant)+"   ·   #"+modelData.frame;textFormat:Text.PlainText;color:gallery.host.info;Layout.fillWidth:true;elide:Text.ElideRight}
                }
                Btn {text:"Renomear ou mover";glyph:"Revisar";compact:true;onClicked:gallery.edit([modelData])}
                Btn {text:"Exportar";compact:true;onClicked:{gallery.focusKey=modelData.key;folder.open()}}
                Btn {text:"Lixeira";compact:true;onClicked:{if(studio.moveToTrash("photos",modelData.key)){gallery.reload();gallery.host.alert("Captura movida para a lixeira.","success")}else gallery.host.alert(qsTr("Falha ao mover a captura."),"error")}}
            }
        }
    }
    Pager {
        id:pager;host:gallery.host;view:list;suffix:"Photos"
        records:gallery.records.filter(r=>(album.currentIndex<=0 || album.currentText===r.album) &&
            [r.title,r.album,gallery.albumName(r.album),r.time,gallery.localTime(r),r.source,r.variant,qsTr(r.variant)].join(" ").toLowerCase().includes(search.text.trim().toLowerCase()))
    }
    FolderDialog {
        id:folder
        onAccepted:{
            const ok=studio.exportPhoto(gallery.focusKey,selectedFolder)
            gallery.host.alert(ok ? "PNG salvo" : "Confira se o arquivo já existe ou se a pasta permite escrita.",ok ? "success":"error")
        }
    }
    Popup {
        id:preview;focus:true;parent:Overlay.overlay;anchors.centerIn:parent;modal:true
        width:gallery.host.width-80;height:gallery.host.height-80
        contentItem:Image {source:preview.visible ? "image://frames/photo/"+gallery.focusKey : "";cache:false;fillMode:Image.PreserveAspectFit;MouseArea {anchors.fill:parent;onClicked:preview.close()}}
    }
    Dialog {
        id:editor;parent:Overlay.overlay;anchors.centerIn:parent;modal:true;width:440
        title:gallery.editing.length===1 ? qsTr("Editar captura") : qsTr("Mover ")+gallery.editing.length+qsTr(" capturas")
        contentItem:ColumnLayout {
            Label {text:qsTr("Nome");visible:titleField.visible}
            TextField {id:titleField;Accessible.name:qsTr("Nome da captura");maximumLength:80;Layout.fillWidth:true;visible:gallery.editing.length===1}
            Label {text:qsTr("Álbum · escolha ou digite um novo nome")}
            Choice {id:destination;translateOptions:false;Accessible.name:qsTr("Álbum de destino");editable:true;model:gallery.albums;Layout.fillWidth:true}
            RowLayout {
                Btn {text:"Fechar";onClicked:editor.close()}
                Item {Layout.fillWidth:true}
                Btn {
                    text:"Salvar";glyph:"Salvar registro";primary:true
                    onClicked:{
                        const name=destination.editText.trim()
                        if(!studio.editPhotos(gallery.editing.map(r=>r.key),titleField.text,name)){
                            gallery.host.alert("Verifique os nomes e evite caracteres especiais.","warning");return
                        }
                        editor.close();gallery.reload();search.clear();album.currentIndex=gallery.albums.indexOf(name)+1
                        gallery.host.alert("Alterações salvas.","success")
                    }
                }
            }
        }
    }
}
