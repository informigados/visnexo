import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id:timeline
    required property var host
    signal playSegment(url file,int frame)
    property var day:({state:"idle",from:0,to:1,segments:[]})
    property bool busy:false
    property bool pending:false
    readonly property var segments:day.segments || []
    readonly property real moment:timeCursor.value
    readonly property var displayLocale:Qt.locale(languages.code.replace("-","_"))
    title:qsTr("Linha do tempo")
    modal:true
    anchors.centerIn:parent
    width:Math.min(host.width-32,820)
    height:Math.min(host.height-32,560)
    background:Rectangle {radius:12;color:timeline.host.surface;border.color:timeline.host.line}

    function showChannel(index){
        camera.currentIndex=Math.max(0,index)
        dayField.text=Qt.formatDate(new Date(),"yyyy-MM-dd")
        refresh()
        open()
    }
    function refresh(){
        if(busy){pending=true;return}
        busy=true
        day={state:"loading"}
        studio.scanRecordingDay(dayField.text.trim(),camera.currentIndex+1)
    }
    function clockText(ms){
        return new Date(ms).toLocaleTimeString(displayLocale,"HH:mm:ss")
    }
    function covers(entry){
        return entry.start<=moment && moment<entry.end
    }
    Connections {
        target:studio
        function onRecordingDayListed(result){
            timeline.busy=false
            if(timeline.pending){
                timeline.pending=false
                timeline.refresh()
                return
            }
            timeline.day=result
            timeCursor.value=timeline.segments.length ?
                Math.max(result.from,timeline.segments[0].start) : result.from || 0
        }
    }

    contentItem:ColumnLayout {
        spacing:10
        RowLayout {
            Layout.fillWidth:true
            Choice {
                id:camera
                Layout.preferredWidth:100
                model:timeline.host.channelCodes
                Accessible.name:qsTr("Filtrar por canal")
                onActivated:timeline.refresh()
            }
            TextField {
                id:dayField
                objectName:"recordingTimelineDate"
                Layout.fillWidth:true
                placeholderText:qsTr("Data (AAAA-MM-DD)")
                Accessible.name:placeholderText
                maximumLength:10
                onAccepted:timeline.refresh()
            }
            AppButton {
                theme:timeline.host;text:"Atualizar";glyph:"Atualizar"
                compact:timeline.width<450
                onClicked:timeline.refresh()
            }
        }
        Label {
            Layout.fillWidth:true
            wrapMode:Text.Wrap
            color:timeline.host.muted
            text:qsTr("A linha do tempo mostra gravações finalizadas com horário de captura. Arquivos antigos continuam na lista de Gravações.")
        }
        RowLayout {
            Layout.fillWidth:true
            Label {text:qsTr("Horário selecionado");color:timeline.host.muted}
            Label {text:timeline.day.state==="ready" ? timeline.clockText(timeline.moment) : "";font.bold:true}
            Item {Layout.fillWidth:true}
        }
        Rectangle {
            id:coverage
            Layout.fillWidth:true;Layout.preferredHeight:16
            radius:3;color:timeline.host.hoverFill;border.color:timeline.host.line
            Canvas {
                anchors.fill:parent;anchors.margins:2
                readonly property var entries:timeline.segments
                readonly property color onlineColor:timeline.host.green
                readonly property color offlineColor:timeline.host.warning
                onEntriesChanged:requestPaint()
                onOnlineColorChanged:requestPaint()
                onOfflineColorChanged:requestPaint()
                onPaint:{
                    const context=getContext("2d")
                    context.clearRect(0,0,width,height)
                    const from=timeline.day.from
                    const duration=timeline.day.to-from
                    for(const entry of entries){
                        const x=(Math.max(entry.start,from)-from)*width/duration
                        const end=(Math.min(entry.end,timeline.day.to)-from)*width/duration
                        context.fillStyle=entry.online ? onlineColor : offlineColor
                        context.fillRect(x,0,Math.max(1,end-x),height)
                    }
                }
            }
            TapHandler {
                enabled:timeline.day.state==="ready"
                onTapped:(point)=>{timeCursor.value=timeCursor.from+
                    (point.position.x/coverage.width)*(timeCursor.to-timeCursor.from)}
            }
        }
        Slider {
            id:timeCursor
            objectName:"recordingTimelineCursor"
            Layout.fillWidth:true
            enabled:timeline.day.state==="ready"
            from:timeline.day.from || 0
            to:Math.max(from,(timeline.day.to || 1)-1)
            stepSize:1000
            Accessible.name:qsTr("Horário selecionado")
            Accessible.description:timeline.day.state==="ready" ? timeline.clockText(value) : ""
        }
        Label {
            Layout.fillWidth:true;wrapMode:Text.Wrap;color:timeline.host.muted
            text:{
                if(timeline.day.state==="invalid")return qsTr("Informe uma data válida (AAAA-MM-DD).")
                if(timeline.busy)return qsTr("Buscando gravações")
                if(timeline.day.state==="unavailable")return qsTr("Não foi possível consultar o índice de gravações.")
                if(timeline.day.limited)return qsTr("A lista mostra os primeiros 2.000 trechos deste canal no dia.")
                if(!timeline.segments.some(entry=>timeline.covers(entry))) return qsTr("Sem trecho indexado no horário selecionado.")
                return qsTr("Trechos disponíveis em verde e arquivos indisponíveis em âmbar.")
            }
        }
        ListView {
            Layout.fillWidth:true;Layout.fillHeight:true
            clip:true;spacing:4
            model:timeline.segments
            ScrollBar.vertical:ScrollBar {}
            delegate:ItemDelegate {
                id:row
                required property var modelData
                required property int index
                objectName:"recordingTimelineSegment"+index
                width:ListView.view.width-12
                enabled:modelData.online
                highlighted:timeline.covers(modelData)
                background:Rectangle {
                    radius:5
                    color:row.highlighted ? timeline.host.wash : row.hovered ? timeline.host.hoverFill : "transparent"
                    border.width:row.visualFocus ? 2 : 0
                    border.color:timeline.host.focusRing
                }
                contentItem:ColumnLayout {
                    Label {
                        Layout.fillWidth:true;elide:Text.ElideRight
                        text:timeline.clockText(Math.max(timeline.day.from,row.modelData.start))+" – "+
                             timeline.clockText(Math.min(timeline.day.to,row.modelData.end)-1)
                        color:row.enabled ? timeline.host.ink : timeline.host.warning
                        font.bold:row.highlighted
                    }
                    Label {
                        Layout.fillWidth:true;elide:Text.ElideMiddle;textFormat:Text.PlainText
                        text:row.enabled ? row.modelData.name : qsTr("Arquivo indisponível")
                        color:timeline.host.muted
                    }
                }
                onClicked:{
                    const elapsed=timeline.covers(modelData) ? timeline.moment-modelData.start : 0
                    const frame=Math.max(0,Math.min(modelData.frames-1,Math.floor(elapsed*modelData.fps/1000)))
                    timeline.close()
                    timeline.playSegment(modelData.url,frame)
                }
            }
        }
        AppButton {
            theme:timeline.host;text:"Fechar";glyph:"Fechar"
            Layout.alignment:Qt.AlignRight
            onClicked:timeline.close()
        }
    }
}
