import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

Dialog {
    id:clipEditor
    required property var host
    property url file
    property int frames:0
    property real fps:1
    property int revision:0
    property bool failed:false
    property int current:0
    title:qsTr("Selecionar trecho  ·  AVI sem áudio")
    padding:16
    background:Rectangle {radius:14;color:clipEditor.host.surface;border.color:clipEditor.host.line}
    header:Label {text:clipEditor.title;leftPadding:16;topPadding:14;font.bold:true;font.pixelSize:19;color:clipEditor.host.ink}
    anchors.centerIn:parent
    modal:true
    width:Math.min(host.width-60,780)
    height:Math.min(host.height-60,570)
    function showFile(url){
        showAt(url,0)
    }
    function showAt(url,index){
        file=url;frames=0;failed=false;current=0;fps=1;range.setValues(0,0)
        open();studio.seekRecording(file,index)
    }
    function stamp(index){
        const ms=Math.round(1000*index/fps)
        return Math.floor(ms/60000)+" min "+((ms%60000)/1000).toFixed(2)+" s"
    }
    Connections {
        target:studio
        function onPreviewReady(url,index,count,rate){
            if(!clipEditor.visible || url.toString()!==clipEditor.file.toString())return
            if(!count){clipEditor.failed=true;return}
            if(!clipEditor.frames){
                clipEditor.frames=count;clipEditor.fps=rate>0 ? rate:1
                range.setValues(0,count)
            }
            clipEditor.current=index
            clipEditor.revision++
        }
    }
    FolderDialog {
        id:targetFolder
        onAccepted:{studio.trimRecording(clipEditor.file,selectedFolder,range.first.value,range.second.value);clipEditor.close()}
    }
    contentItem:ColumnLayout {
        AppButton {
            theme:clipEditor.host; text:"Reproduzir a partir daqui";glyph:"Iniciar"
            enabled:clipEditor.frames>0 && !clipEditor.failed && !clipEditor.host.activeSource
            onClicked:{studio.fileAt(clipEditor.file,clipEditor.current);clipEditor.close();clipEditor.host.page=0}
        }
        Label { visible:clipEditor.failed; Layout.fillWidth:true; padding:10; text:qsTr("Não foi possível ler o vídeo. Confira se o arquivo está disponível."); color:clipEditor.host.danger;background:Rectangle{radius:6;color:clipEditor.host.dangerWash} }
        BusyIndicator { running:!clipEditor.failed && !clipEditor.frames; visible:running; Layout.alignment:Qt.AlignHCenter }
        Image {
            Layout.fillWidth:true; Layout.fillHeight:true
            Layout.minimumHeight:0; Layout.preferredHeight:1; Layout.minimumWidth:0;Layout.preferredWidth:1
            fillMode:Image.PreserveAspectFit; cache:false
            source:clipEditor.frames && clipEditor.visible ? "image://frames/preview/"+clipEditor.revision : ""
        }
        RowLayout {
            visible:clipEditor.frames>0 && !clipEditor.failed
            Label {Layout.fillWidth:true; text:qsTr("Prévia  ·  ")+clipEditor.stamp(clipEditor.current)+"   /   "+clipEditor.stamp(clipEditor.frames);color:clipEditor.host.muted}
            Label {text:qsTr("Duração do trecho  ·  ")+clipEditor.stamp(range.second.value-range.first.value);color:clipEditor.host.info;font.bold:true}
        }
        RangeSlider {
            id:range
            enabled:clipEditor.frames>0 && !clipEditor.failed
            Accessible.name:qsTr("Início e fim do trecho")
            background:Rectangle {
                x:range.leftPadding
                y:range.topPadding+range.availableHeight/2-height/2
                width:range.availableWidth;height:6;radius:3
                color:clipEditor.host.line
                Rectangle {
                    x:range.first.visualPosition*parent.width
                    width:Math.max(0,(range.second.visualPosition-range.first.visualPosition)*parent.width)
                    height:parent.height;radius:3;color:clipEditor.host.green
                }
            }
            Layout.fillWidth:true; from:0; to:Math.max(1,clipEditor.frames); stepSize:1; snapMode:RangeSlider.SnapAlways
            first.onMoved:studio.seekRecording(clipEditor.file,Math.min(first.value,clipEditor.frames-1))
            second.onMoved:studio.seekRecording(clipEditor.file,Math.max(0,second.value-1))
        }
        RowLayout {
            Label { Layout.fillWidth:true; color:clipEditor.host.ink;elide:Text.ElideRight;text:!range.enabled ? "" : range.first.value===range.second.value ? qsTr("Amplie o intervalo para exportar.") : clipEditor.stamp(range.first.value)+"   →   "+clipEditor.stamp(range.second.value) }
            AppButton { theme:clipEditor.host; text:"Fechar"; onClicked:clipEditor.close() }
            AppButton { theme:clipEditor.host; text:"Exportar trecho"; glyph:"Exportar"; primary:true; enabled:clipEditor.frames>0 && !clipEditor.failed && range.first.value<range.second.value; onClicked:targetFolder.open() }
        }
    }
}
