import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

ColumnLayout {
    id:bin
    required property var host
    property var entries:[]
    property var target:({})
    function reload(){ entries=studio.trash() }
    function act(permanent){
        if (!studio.changeTrash(target.key,permanent)) {
            host.alert(permanent ? "Falha ao excluir o item." : "Falha ao restaurar. Confira a pasta e se o nome já existe.","error")
            return
        }
        reload()
        host.refreshLists()
        host.alert(permanent ? "Item excluído definitivamente." : "Item restaurado.", "success")
    }
    spacing:12
    RowLayout {
        Label { text:qsTr("Lixeira"); color:host.ink; font.pixelSize:24; font.bold:true; Layout.fillWidth:true }
        AppButton {
            text:"Mover arquivo local"; theme:host; glyph:"Lixeira"
            enabled:!host.activeSource; onClicked:choose.open()
        }
    }
    Label {
        color:bin.host.warning; Layout.fillWidth:true; wrapMode:Text.Wrap
        padding:10; leftPadding:14
        background:Rectangle {color:bin.host.warningWash; radius:8}
        text:qsTr("A exclusão definitiva é irreversível.")+(bin.host.activeSource ? qsTr(" Pare a captura para mover arquivos locais.") : qsTr(" Restaure os itens que deseja manter."))
    }
    Batch { id:selection; pager:pager; kind:"trash"; onCompleted:{bin.reload();bin.host.refreshLists()} }
    ListView {
        id:list
        Layout.fillWidth:true
        Layout.fillHeight:true
        model:pager.items
        spacing:7; clip:true
        ScrollBar.vertical:ScrollBar {}
        delegate:Rectangle {
            required property var modelData
            width:list.width-10; height:82; radius:9
            readonly property bool marked:selection.has(modelData)
            color:marked ? bin.host.wash : bin.host.surface
            border.color:marked ? bin.host.green : bin.host.line
            RowLayout {
                anchors.fill:parent; anchors.margins:12
                SelectRow {batch:selection;entry:modelData}
                ColumnLayout {
                    Layout.fillWidth:true;Layout.minimumWidth:0
                    Label {
                        text:modelData.title; color:bin.host.ink; font.weight:Font.DemiBold
                        textFormat:Text.PlainText; elide:Text.ElideMiddle; Layout.fillWidth:true
                    }
                    Label {
                        text:({"photos":qsTr("Captura"),"file":qsTr("Arquivo"),"events":qsTr("Evento"),"samples":qsTr("Registro"),"sessions":qsTr("Sessão")})[modelData.kind]+"   ·   "+modelData.time
                        color:bin.host.muted;Layout.fillWidth:true;elide:Text.ElideRight
                    }
                }
                AppButton { theme:bin.host; text:"Restaurar"; Accessible.name:qsTr("Restaurar ")+modelData.title; onClicked:{bin.target=modelData; bin.act(false)} }
                AppButton {
                    theme:bin.host; text:"Excluir de vez"; compact:list.width<820; Accessible.name:qsTr("Excluir definitivamente ")+modelData.title; glyph:"Lixeira"; danger:true
                    onClicked:{bin.target=modelData; confirmDelete.open()}
                }
            }
        }
        EmptyState {visible:!list.count;theme:bin.host;glyph:"Lixeira";heading:qsTr("Lixeira vazia");hint:qsTr("Itens removidos aparecerão aqui para restauração ou exclusão definitiva.")}
    }
    Pager { id:pager; suffix:"Trash"; host:bin.host; view:list; records:bin.entries }
    FileDialog {
        id:choose
        title:qsTr("Escolher arquivo para mover à lixeira")
        nameFilters:[qsTr("Mídia ou relatório (*.png *.jpg *.jpeg *.bmp *.webp *.mp4 *.avi *.webm *.mkv *.mov *.m4v *.csv *.jsonl)")]
        onAccepted:move.open()
    }
    Dialog {
        id:move
        anchors.centerIn:parent
        modal:true; title:qsTr("Mover arquivo para a lixeira?")
        footer:DialogButtonBox {
            AppButton {theme:bin.host;text:"Cancelar";glyph:"Fechar";DialogButtonBox.buttonRole:DialogButtonBox.RejectRole}
            AppButton {theme:bin.host;text:"Mover para a lixeira";glyph:"Lixeira";DialogButtonBox.buttonRole:DialogButtonBox.AcceptRole}
        }
        contentItem:Label {
            text:choose.selectedFile.toString()
            textFormat:Text.PlainText
            elide:Text.ElideMiddle; color:host.ink
        }
        width:500
        onAccepted:{
            if (studio.trashFile(choose.selectedFile)) {bin.reload();bin.host.alert("Arquivo movido para a lixeira.","success")}
            else host.alert("Não foi possível mover o arquivo. Verifique disco, permissões e uso.","error")
        }
    }
    Dialog {
        id:confirmDelete
        anchors.centerIn:parent
        modal:true; title:qsTr("Excluir definitivamente?")
        width:490
        footer:DialogButtonBox {
            AppButton {theme:bin.host;text:"Cancelar";glyph:"Fechar";DialogButtonBox.buttonRole:DialogButtonBox.RejectRole}
            AppButton {theme:bin.host;text:"Excluir de vez";glyph:"Lixeira";danger:true;DialogButtonBox.buttonRole:DialogButtonBox.AcceptRole}
        }
        contentItem:Label {
            text: (bin.target.title || "")+"\n"+qsTr("Esta ação não pode ser desfeita.")
            textFormat:Text.PlainText
            wrapMode:Text.WrapAnywhere; color:bin.host.danger
        }
        onAccepted:bin.act(true)
    }
}