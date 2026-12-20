import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id:bar
    required property var pager
    required property string kind
    readonly property var host:pager.host
    property var selected:({})
    property var targets:[]
    property bool permanent:false
    property int cursor:0
    property var failed:({})
    readonly property int count:Object.keys(selected).length
    readonly property bool narrow:width<720
    readonly property bool pageSelected:pager.items.length>0 && pager.items.every(r=>has(r))
    readonly property bool allSelected:count>0 && count===pager.records.length
    spacing:8
    signal completed()
    signal organize(var rows)
    Layout.fillWidth:true
    visible:pager.records.length>0
    function key(row){return String(kind==="samples" ? row.id : kind==="videos" ? row.url : row.key)}
    function has(row){return !!selected[key(row)]}
    function rows(){return pager.records.filter(r=>has(r))}
    function toggle(row){
        const next=Object.assign({},selected)
        if(has(row)) delete next[key(row)]
        else next[key(row)]=true
        selected=next
    }
    function choose(items){
        const next={}
        for(const r of items) next[key(r)]=true
        selected=next
    }
    function ask(remove){
        permanent=remove
        targets=rows()
        if(targets.length) confirm.open()
    }
    Connections {
        target:bar.pager
        function onRecordsChanged(){bar.selected={}}
    }
    AppButton {theme:bar.host; text:"Esta página"; selected:bar.pageSelected && !bar.allSelected; compact:bar.narrow; Accessible.name:qsTr("Selecionar todos os itens desta página"); glyph:"Registros"; objectName:"selectPage"+bar.kind; onClicked:bar.choose(bar.pager.items)}
    AppButton {theme:bar.host; text:qsTr("Todos (")+bar.pager.records.length+")"; glyph:"Todos";selected:bar.allSelected; Accessible.name:qsTr("Selecionar todos os ")+bar.pager.records.length+qsTr(" itens do filtro"); objectName:"selectAll"+bar.kind; onClicked:bar.choose(bar.pager.records)}
    Label {
        text:bar.count===0 ? qsTr("Sem seleção") : bar.count===1 ? qsTr("1 selecionado") : bar.count+qsTr(" selecionados")
        color:bar.count ? bar.host.green : bar.host.muted
        font.weight:bar.count ? Font.DemiBold : Font.Normal
        Layout.fillWidth:true; Layout.minimumWidth:0; elide:Text.ElideRight
    }
    AppButton {theme:bar.host; text:"Limpar seleção"; glyph:"Fechar"; compact:true; enabled:bar.count>0; onClicked:bar.selected={}}
    AppButton {
        theme:bar.host; visible:bar.kind==="photos"; text:"Mover"; glyph:"Abrir vídeo"; compact:bar.narrow
        enabled:bar.count>0; onClicked:bar.organize(bar.rows())
    }
    AppButton {
        theme:bar.host; text:bar.kind==="trash" ? "Restaurar" : "Lixeira"
        enabled:bar.count>0 && (bar.kind!=="videos" || !bar.host.activeSource)
        compact:bar.narrow
        objectName:"batchAction"+bar.kind
        onClicked:bar.ask(false)
    }
    AppButton {
        theme:bar.host; text:"Excluir de vez"; glyph:"Lixeira"; danger:true
        visible:bar.kind==="trash"; enabled:bar.count>0; objectName:bar.kind==="trash" ? "purgeSelected" : ""
        onClicked:bar.ask(true)
    }
    Dialog {
        id:confirm; objectName:"confirm"+bar.kind; parent:Overlay.overlay; anchors.centerIn:parent; modal:true; width:490
        title:bar.permanent ? qsTr("Excluir definitivamente?") : bar.kind==="trash" ? qsTr("Restaurar seleção?") : qsTr("Mover para a lixeira?")
        footer:DialogButtonBox {
            AppButton {theme:bar.host; text:"Cancelar"; glyph:"Fechar"; DialogButtonBox.buttonRole:DialogButtonBox.RejectRole}
            AppButton {
                theme:bar.host; danger:bar.permanent; primary:!bar.permanent
                text:bar.permanent ? "Excluir de vez" : bar.kind==="trash" ? "Restaurar" : "Mover para a lixeira"
                glyph:bar.kind==="trash" && !bar.permanent ? "Restaurar":"Lixeira"
                DialogButtonBox.buttonRole:DialogButtonBox.AcceptRole
            }
        }
        contentItem:Label {
            wrapMode:Text.Wrap
            color:bar.permanent ? bar.host.danger : bar.host.ink
            text:(bar.targets.length===1 ? qsTr("1 item selecionado. ") : bar.targets.length+qsTr(" itens selecionados. "))+(bar.permanent ? qsTr("Esta ação não pode ser desfeita.") :
                bar.kind==="trash" ? qsTr("Arquivos existentes serão preservados.") : qsTr("Você poderá restaurar os itens na lixeira."))
        }
        onAccepted:{bar.cursor=0;bar.failed={};progress.open();step.start()}
    }
    Popup {
        id:progress; parent:Overlay.overlay; anchors.centerIn:parent; modal:true; closePolicy:Popup.NoAutoClose
        width:300
        contentItem:ColumnLayout {
            Label { text:qsTr("Processando ")+bar.cursor+qsTr(" de ")+bar.targets.length; color:bar.host.ink }
            ProgressBar {Layout.fillWidth:true;to:Math.max(1,bar.targets.length);value:bar.cursor;Accessible.name:qsTr("Progresso da operação")}
        }
    }
    Timer {
        id:step; interval:1; repeat:true
        onTriggered:{
            const end=Math.min(bar.cursor+8,bar.targets.length)
            while(bar.cursor<end){
                const r=bar.targets[bar.cursor++]
                const ok=bar.kind==="trash" ? studio.changeTrash(r.key,bar.permanent) :
                    bar.kind==="videos" ? studio.trashFile(r.url) :
                    studio.moveToTrash(bar.kind,bar.kind==="samples" ? r.id : r.key)
                if(!ok) bar.failed[bar.key(r)]=true
            }
            if(bar.cursor===bar.targets.length){
                stop(); progress.close()
                const n=Object.keys(bar.failed).length
                bar.selected={}
                bar.completed()
                const verb=bar.permanent ? qsTr("Exclusão") : bar.kind==="trash" ? qsTr("Restauração") : qsTr("Movimentação")
                bar.host.alert(verb+qsTr(" concluída em ")+(bar.cursor-n)+qsTr(" de ")+bar.cursor+(bar.cursor===1 ? qsTr(" item.") : qsTr(" itens."))+
                    (n ? qsTr(" Confira permissões, disco e nomes.") : ""), n ? (n===bar.cursor ? "error":"warning") : "success")
                bar.targets=[]
            }
        }
    }
}