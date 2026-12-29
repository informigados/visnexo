import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id:details
    required property var theme
    property var values:({})
    property var source:null
    parent:Overlay.overlay
    anchors.centerIn:parent
    modal:true
    width:Math.min(520,parent.width-30)
    height:Math.min(parent.height-32,rows.implicitHeight+110)
    title:qsTr("Identificação da fonte")
    function inspect(data){
        source=null
        values=data
        open()
    }
    function inspectLive(channel){
        source=channel
        values=source.cameraDetails()
        open()
    }
    function display(key){
        const value=values[key]
        const locale=Qt.locale(languages.code.replace("-","_"))
        if(key==="gateway")return qsTr("Gateway de vídeo")
        if(key==="connectionState")return theme.statusText(value)
        if(key==="firstFrameMs" || key==="lastFrameAgeMs")
            return qsTr("%1 s").arg((value/1000).toLocaleString(locale,"f",1))
        if(key==="bitrateKbps")return qsTr("%1 kb/s").arg(Number(value).toLocaleString(locale,"f",0))
        if(key==="receivedFps")return Number(value).toLocaleString(locale,"f",1)
        return String(value)
    }
    onClosed:source=null
    Timer {
        interval:1000
        repeat:true
        running:details.visible && !!details.source
        onTriggered:details.values=details.source.cameraDetails()
    }
    ScrollView {
        anchors.fill:parent
        contentWidth:availableWidth
        clip:true
        ColumnLayout {
            id:rows
            width:parent.width
            spacing:9
            Repeater {
                model:[
                    {key:"reportedName",label:qsTr("Nome informado")},
                    {key:"manufacturer",label:qsTr("Fabricante")},
                    {key:"model",label:qsTr("Modelo")},
                    {key:"firmware",label:qsTr("Firmware")},
                    {key:"hardware",label:qsTr("Identificação do hardware")},
                    {key:"serial",label:qsTr("Número de série")},
                    {key:"protocol",label:qsTr("Protocolo")},
                    {key:"address",label:qsTr("Endereço IP")},
                    {key:"port",label:qsTr("Porta")},
                    {key:"gateway",label:qsTr("Tipo de conexão")},
                    {key:"connectionState",label:qsTr("Estado da conexão")},
                    {key:"firstFrameMs",label:qsTr("Tempo até o primeiro quadro")},
                    {key:"lastFrameAgeMs",label:qsTr("Tempo desde o último quadro")},
                    {key:"reconnects",label:qsTr("Tentativas de reconexão")},
                    {key:"profile",label:qsTr("Perfil de vídeo")},
                    {key:"encoding",label:qsTr("Codec")},
                    {key:"profileSize",label:qsTr("Resolução anunciada")},
                    {key:"profileFps",label:qsTr("FPS anunciado")},
                    {key:"receivedSize",label:qsTr("Resolução recebida")},
                    {key:"receivedFps",label:qsTr("FPS recebido")},
                    {key:"bitrateKbps",label:qsTr("Taxa de transmissão")}
                ]
                RowLayout {
                    required property var modelData
                    visible:!!details.values[modelData.key] || details.values[modelData.key]===0
                    Layout.fillWidth:true
                    spacing:14
                    Label {
                        text:modelData.label
                        Layout.preferredWidth:Math.min(180,details.width*0.43)
                        wrapMode:Text.WordWrap
                        font.bold:true
                        color:details.theme.muted
                        textFormat:Text.PlainText
                    }
                    Label {
                        objectName:"cameraDetail_"+modelData.key
                        Layout.fillWidth:true
                        text:details.display(modelData.key)
                        color:details.theme.ink
                        wrapMode:Text.WrapAnywhere
                        textFormat:Text.PlainText
                    }
                }
            }
        }
    }
    footer:DialogButtonBox {
        AppButton {theme:details.theme; text:"Fechar";glyph:"Fechar";onClicked:details.close()}
    }
}
