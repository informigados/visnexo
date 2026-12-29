import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Dialogs

Dialog {
    id:hub
    objectName:"central"
    required property var host
    parent:Overlay.overlay
    anchors.centerIn:parent
    modal:true
    width:Math.min(960,host.width-30)
    height:Math.min(630,host.height-28)
    title:qsTr("Central de câmeras")
    property var rows:[]
    property var devices:[]
    property var stats:({})
    property int slot:0
    property int group:0
    readonly property int groups:Math.ceil(channels.length/4)
    property var current:rows[slot] || ({})
    property string status:""
    property string removing:""
    function refresh(){
        let next=[]
        for(let c of channels) next.push(c.health())
        rows=next
        stats=studio.resources()
    }
    function reload(){devices=studio.savedDevices();refresh()}
    function select(i){slot=i;nameEdit.text=channels[i].registeredName();status=""}
    onOpened:{select(slot);reload()}
    CameraDetails {id:identity;theme:hub.host}
    Timer { interval:1000; repeat:true; running:hub.visible; onTriggered:hub.refresh() }
    component Btn:AppButton {theme:hub.host}
    component Txt:Label {color:hub.host.ink; elide:Text.ElideRight; textFormat:Text.PlainText}
    FileDialog {
        id:output
        fileMode:FileDialog.SaveFile
        nameFilters:[qsTr("Diagnóstico (*.json)")]
        defaultSuffix:"json"
        onAccepted:hub.status=studio.report(selectedFile,channels) ? qsTr("Diagnóstico salvo sem nomes ou endereços.") : qsTr("Falha ao salvar diagnóstico.")
    }
    Dialog {
        id:confirm
        implicitWidth:420
        anchors.centerIn:parent
        modal:true
        title:qsTr("Remover somente o cadastro?")
        footer:DialogButtonBox {
            Btn {text:"Cancelar";glyph:"Fechar";DialogButtonBox.buttonRole:DialogButtonBox.RejectRole}
            Btn {text:"Remover";glyph:"Lixeira";danger:true;DialogButtonBox.buttonRole:DialogButtonBox.AcceptRole}
        }
        Label {text:qsTr("As gravações e capturas serão mantidas.")}
        onAccepted:{
            hub.status=studio.forgetDevice(hub.removing) ? qsTr("Cadastro removido.") : qsTr("Falha ao remover.")
            nameEdit.text=channels[hub.slot].registeredName()
            hub.reload()
        }
    }
    contentItem:ColumnLayout {
        spacing:8
        RowLayout {
            Txt { Layout.fillWidth:true; font.bold:true
                text:"CPU  "+(hub.stats.cpu>=0 ? hub.stats.cpu.toFixed(1)+"%" : "—")+"     RAM  "+
                     (hub.stats.memoryMiB>=0 ? Math.round(hub.stats.memoryMiB)+" MiB":"—")+qsTr("     Pico  ")+
                     (hub.stats.peakMiB>=0 ? Math.round(hub.stats.peakMiB)+" MiB":"—") }
            Choice {
                objectName:"channelGroup"
                Accessible.name:qsTr("Grupo de canais")
                implicitWidth:148
                model:Array.from({length:hub.groups},(_,i)=>"C"+(4*i+1)+" – C"+Math.min(channels.length,4*i+4))
                currentIndex:hub.group
                onActivated:{hub.group=currentIndex;hub.select(4*hub.group)}
            }
            Btn {compact:hub.width<850; text:"Diagnóstico";glyph:"Exportar";onClicked:output.open()}
            Btn {text:"Fechar";compact:hub.width<850;onClicked:hub.close()}
        }
        GridLayout {
            Layout.fillWidth:true
            columns:7
            columnSpacing:12
            rowSpacing:4
            Repeater {
                model:[qsTr("Destino"),qsTr("Estado"),qsTr("FPS entrada / tela"),"P95",qsTr("IA • quadros"),qsTr("Gravados"),qsTr("Perdas tela / vídeo")]
                Txt {required property string modelData; text:modelData;color:hub.host.muted;font.pixelSize:12;Layout.fillWidth:true}
            }
            Repeater {
                model:7*Math.min(4,channels.length-4*hub.group)
                Loader {
                    required property int index
                    property int idx:hub.group*4+Math.floor(index/7)
                    property var row:hub.rows[idx] || ({})
                    property int col:index%7
                    Layout.fillWidth:true
                    sourceComponent:col===0 ? buttonCell : valueCell
                    Component {
                        id:buttonCell
                        Btn {text:"C"+(idx+1);glyph:"Monitor";selected:hub.slot===idx;onClicked:hub.select(idx)}
                    }
                    Component {
                        id:valueCell
                        Txt {
                            color:row.stalled || row.storageError || (col===6 && row.dropped) ? hub.host.danger :
                                row.running ? hub.host.success : hub.host.muted
                            text:!row.channel ? "" : ["",row.storageError ? qsTr("Falha ao registrar") : row.stalled ? qsTr("Sem quadros") : row.running ? (row.ready ? qsTr("Ativo"):qsTr("Abrindo")) : qsTr("Parado"),
                                (row.captureFps||0).toFixed(1)+" / "+(row.deliveryFps||0).toFixed(1),
                                row.delivered ? row.p95Ms+" ms":"—",row.analyses,row.written,row.skipped+" / "+row.dropped][col]
                        }
                    }
                }
            }
        }
        Txt {
            Layout.fillWidth:true; color:hub.host.muted
            text:"C"+(hub.slot+1)+"    "+(hub.current.masked ? qsTr("Máscara ativa"):qsTr("Sem máscara"))+"    •    "+(hub.current.retries||0)+qsTr(" reconexões    •    Fila de gravação ")+(hub.current.queued||0)+qsTr("    •    Última IA ")+(hub.current.inferenceMs||0).toFixed(1)+" ms"
        }
        Txt {
            Layout.fillWidth:true
            color:hub.current.eventFailed>0 ? hub.host.danger : hub.host.muted
            text:qsTr("Eventos · %1 salvos · %2 na fila · %3 falhas")
                .arg(hub.current.eventSaved||0).arg(hub.current.eventPending||0).arg(hub.current.eventFailed||0)
        }
        Rectangle {Layout.fillWidth:true;height:1;color:hub.host.line}
        RowLayout {
            Txt {text:qsTr("Fonte de C")+(hub.slot+1);font.bold:true}
            Btn {text:"Identificação da fonte";glyph:"Sobre";compact:true;enabled:!!hub.current.ready
                onClicked:identity.inspectLive(channels[hub.slot])}
            TextField {id:nameEdit;Layout.fillWidth:true; maximumLength:48;placeholderText:hub.current.ready ? qsTr("Nome para salvar a fonte e seus ajustes"):qsTr("Abra uma fonte no mosaico e aguarde a imagem");enabled:!!hub.current.ready}
            Btn {
                text:hub.current.registered ? "Atualizar cadastro":"Cadastrar"
                glyph:"Salvar registro";primary:true
                enabled:!!hub.current.ready && nameEdit.text.trim().length>0
                onClicked:{
                    let ok=channels[hub.slot].saveDevice(nameEdit.text)
                    hub.status=ok ? qsTr("Fonte e perfil salvos.") : qsTr("Falha ao salvar. Verifique a identificação da fonte e o armazenamento.")
                    if(ok) nameEdit.text=channels[hub.slot].registeredName()
                    hub.reload()
                }
            }
        }
        Txt {text:qsTr("Fontes salvas (")+hub.devices.length+qsTr(")   ·   Para abrir, escolha um canal parado. IA e gravação começam desligadas.");color:hub.host.info;Layout.fillWidth:true;wrapMode:Text.WordWrap}
        ListView {
            id:list
            Layout.fillWidth:true;Layout.fillHeight:true
            clip:true;model:hub.devices;spacing:4
            ScrollBar.vertical:ScrollBar {}
            Txt {anchors.centerIn:parent;visible:!list.count;text:qsTr("Nenhuma fonte cadastrada");color:hub.host.muted}
            delegate:Rectangle {
                id:entry
                required property var modelData
                width:list.width-14;height:42;radius:6;color:hub.host.surface
                RowLayout {
                    anchors.fill:parent;anchors.margins:5
                    Txt {text:entry.modelData.name;Layout.fillWidth:true;font.bold:true}
                    Txt {text:entry.modelData.kind+(entry.modelData.masked ? qsTr("  ·  Máscara"):"");color:hub.host.muted}
                    Btn {text:qsTr("Abrir em C")+(hub.slot+1);glyph:"Monitor";enabled:entry.modelData.valid && !hub.current.running && !hub.current.recording
                        onClicked:{
                            if(channels[hub.slot].openDevice(entry.modelData.id)) hub.close()
                            else hub.status=qsTr("Não foi possível abrir o cadastro neste canal.")
                        }}
                    Btn {text:"Remover";glyph:"Lixeira";danger:true;onClicked:{hub.removing=entry.modelData.id;confirm.open()}}
                }
            }
        }
        RowLayout {
            Layout.fillWidth:true
            readonly property string kind:hub.status ? hub.host.severity(hub.status):"info"
            SymbolIcon {glyph:parent.kind==="error" ? "Erro":parent.kind==="success" ? "Sucesso":"Sobre";ink:hub.host.tone(parent.kind)}
            Txt {text:hub.status || qsTr("P95 mede o tempo da entrada até a interface. Os dados de gravação são do último ciclo.");color:hub.host.tone(parent.kind);Layout.fillWidth:true;wrapMode:Text.WordWrap}
        }
    }
}
