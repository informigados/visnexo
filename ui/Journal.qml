import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "." as Visnexo

ColumnLayout {
    id:journal
    required property var host
    signal editRecord(int key)
    property var records:[]
    property bool exporting:false
    property bool images:false
    property int deletion:0
    readonly property var partitions:["Pendente","Treino","Validação","Teste"]
    readonly property var visibleRows:records.filter(function(row){
        const query=search.text.trim().toLowerCase()
        if (partition.currentIndex>0 && partition.currentIndex!==row.split+1) return false
        if (category.currentIndex===1 && !row.negative) return false
        if (category.currentIndex>1 && !row.boxes.some(b=>b.label===category.currentText)) return false
        return [row.time,row.site,row.notes,row.source,row.boxes.map(b=>b.label+" "+qsTr(b.label)).join(" ")].join(" ").toLowerCase().includes(query)
    })
    onVisibleRowsChanged: if (pager) pager.page=0
    function reload(){ records=studio.samples() }
    function exportFile(includeImages){
        images=includeImages
        target.selectedFile=""
        target.open()
    }
    Connections {
        target:studio
        function onExported(ok) {
            journal.exporting=false
            host.alert(ok ? "Exportação concluída" : "Falha ao exportar. Confira o formato e o destino.",ok ? "success":"error")
        }
    }
    FileDialog {
        id:target
        title:journal.images ? qsTr("Exportar registros com imagens e marcações") : qsTr("Salvar relatório sem imagens")
        fileMode:FileDialog.SaveFile
        nameFilters:journal.images ? [qsTr("Dataset com imagens (*.jsonl)")] : [qsTr("Relatório (*.csv)")]
        defaultSuffix:journal.images ? "jsonl" : "csv"
        onAccepted:{
            journal.exporting=true
            studio.exportSamples(selectedFile,journal.visibleRows.map(r=>r.id),journal.images)
        }
    }
    Dialog {
        id:removeDialog
        anchors.centerIn:parent
        modal:true
        title:qsTr("Mover registro e imagem para a lixeira?")
        footer:DialogButtonBox {
            AppButton {theme:journal.host;text:"Cancelar";glyph:"Fechar";DialogButtonBox.buttonRole:DialogButtonBox.RejectRole}
            AppButton {theme:journal.host;text:"Mover para a lixeira";glyph:"Lixeira";danger:true;DialogButtonBox.buttonRole:DialogButtonBox.AcceptRole}
        }
        onAccepted:{
            if (studio.deleteSample(journal.deletion)) {journal.reload();host.alert("Registro movido para a lixeira.","success")}
            else host.alert("Não foi possível mover o registro para a lixeira.","error")
        }
    }
    spacing:12
    RowLayout {
        Label { text:qsTr("Registros"); font.pixelSize:24; font.bold:true; color:host.ink; Layout.fillWidth:true }
        BusyIndicator { running:journal.exporting; implicitWidth:30; implicitHeight:30 }
        AppButton { theme:host; glyph:"Exportar"; text:"Relatório CSV"; enabled:rows.count>0 && !journal.exporting; onClicked:journal.exportFile(false) }
        AppButton { theme:host; glyph:"Exportar"; text:"Exportar com imagens"; enabled:rows.count>0 && !journal.exporting; onClicked:journal.exportFile(true) }
    }
    RowLayout {
        Visnexo.SearchField {
            id:search
            Accessible.name:qsTr("Buscar registros")
            Layout.minimumWidth:120
            Layout.fillWidth:true
            placeholderText:qsTr("Data, hora, local, categoria ou nota")
            selectByMouse:true
        }
        Choice { id:category; Accessible.name:qsTr("Filtrar por categoria");model:["Todas as categorias","Negativo"].concat(Array.from(studio.classes())); implicitWidth:198 }
        Choice { id:partition;Accessible.name:qsTr("Filtrar por conjunto");model:["Todos os conjuntos"].concat(Array.from(journal.partitions)); implicitWidth:185 }
        AppButton { theme:host; glyph:"Fechar"; text:"Limpar";compact:journal.width<880; onClicked:{search.clear(); category.currentIndex=0; partition.currentIndex=0} }
    }
    Label {
        Layout.fillWidth:true;wrapMode:Text.WordWrap
        color:host.muted
        text:{
            const n=journal.visibleRows.length
            const b=journal.visibleRows.reduce((total,row)=>total+row.boxes.length,0)
            const z=journal.visibleRows.filter(row=>row.negative).length
            return n+(n===1 ? qsTr(" registro") : qsTr(" registros"))+"   ·   "+b+(b===1 ? qsTr(" marcação") : qsTr(" marcações"))+
                   "   ·   "+z+(z===1 ? qsTr(" negativo") : qsTr(" negativos"))+qsTr("   ·   Exportação segue os filtros")
        }
    }
    Batch { id:selection; pager:pager; kind:"samples"; enabled:!journal.exporting; onCompleted:journal.reload() }
    ListView {
        id:rows
        Layout.fillHeight:true
        Layout.fillWidth:true
        clip:true
        spacing:9
        model:pager.items
        ScrollBar.vertical:ScrollBar {}
        delegate:Rectangle {
            id:card
            required property var modelData
            readonly property var row:modelData
            height:journal.width<960 ? 130:144
            width:rows.width-10
            radius:10
            color:host.surface
            border.color:host.line
            RowLayout {
                anchors.fill:parent
                anchors.margins:12
                spacing:journal.width<960 ? 9:14
                SelectRow {batch:selection;entry:card.row}
                Image {
                    id:photo
                    Layout.preferredWidth:journal.width<960 ? 124:158
                    Layout.minimumWidth:0;Layout.minimumHeight:0
                    Layout.fillHeight:true
                    fillMode:Image.PreserveAspectFit
                    source:"image://frames/sample/"+card.row.id
                    cache:false
                    Item {
                        anchors.centerIn:parent
                        width:photo.paintedWidth
                        height:photo.paintedHeight
                        Repeater {
                            model:card.row.boxes
                            Rectangle {
                                x:modelData.x*parent.width
                                y:modelData.y*parent.height
                                width:modelData.w*parent.width
                                height:modelData.h*parent.height
                                color:"transparent"
                                border.color:"#5ae3b6"
                                border.width:1.5
                                Rectangle {anchors.fill:parent;anchors.margins:-1;color:"transparent";border.color:"#10232c"}
                            }
                        }
                    }
                }
                ColumnLayout {
                    Layout.fillWidth:true
                    Label {
                        Layout.fillWidth:true; textFormat:Text.PlainText;elide:Text.ElideRight
                        text:card.row.negative ? qsTr("Negativo") : card.row.boxes.map(b=>qsTr(b.label)).join("  ·  ")
                        font.bold:true; font.pixelSize:17; color:host.ink
                    }
                    Label {
                        Layout.fillWidth:true; textFormat:Text.PlainText;elide:Text.ElideRight; color:host.muted
                        text:card.row.time+"   ·   "+card.row.source+qsTr("   ·   Quadro ")+card.row.frame
                    }
                    Label {
                        Layout.fillWidth:true; textFormat:Text.PlainText;elide:Text.ElideRight; color:card.row.split===0 ? host.warning:host.info
                        text:(card.row.site || qsTr("Sem local"))+"   ·   "+qsTr(journal.partitions[card.row.split])
                    }
                    Label {
                        Layout.fillWidth:true; textFormat:Text.PlainText;elide:Text.ElideRight; color:host.muted
                        text:card.row.notes; visible:text.length>0
                    }
                }
                AppButton { theme:host; text:"Revisar"; enabled:!journal.exporting; onClicked:journal.editRecord(card.row.id) }
                AppButton { theme:host; text:"Lixeira";compact:true;enabled:!journal.exporting;Accessible.name:qsTr("Mover registro ")+card.row.id+qsTr(" para a lixeira"); onClicked:{journal.deletion=card.row.id; removeDialog.open()} }
            }
        }
        EmptyState {
            visible:!rows.count;theme:journal.host;glyph:"Registros"
            heading:journal.records.length ? qsTr("Nenhum resultado"):qsTr("Nenhum registro")
            hint:journal.records.length ? qsTr("Altere os filtros ou limpe a pesquisa."):qsTr("Use Marcar no Monitor ou em um evento com miniatura para registrar uma observação.")
        }
    }
    Pager { id:pager; host:journal.host; records:journal.visibleRows; view:rows }
}
