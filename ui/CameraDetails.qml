import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id:details
    required property var theme
    property var values:({})
    parent:Overlay.overlay
    anchors.centerIn:parent
    modal:true
    width:Math.min(520,parent.width-30)
    height:Math.min(parent.height-32,rows.implicitHeight+110)
    title:qsTr("Identificação da fonte")
    function inspect(data){
        values=data
        open()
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
                    {key:"profile",label:qsTr("Perfil de vídeo")},
                    {key:"encoding",label:qsTr("Codec")},
                    {key:"profileSize",label:qsTr("Resolução anunciada")},
                    {key:"profileFps",label:qsTr("FPS anunciado")},
                    {key:"receivedSize",label:qsTr("Resolução recebida")},
                    {key:"receivedFps",label:qsTr("FPS recebido")}
                ].filter(field=>details.values[field.key])
                RowLayout {
                    required property var modelData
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
                        text:modelData.key==="receivedFps" ? Number(details.values[modelData.key]).toFixed(1):String(details.values[modelData.key])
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
