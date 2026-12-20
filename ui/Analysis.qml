import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id:panel
    required property var controller
    required property var host
    anchors.centerIn:parent
    modal:true
    width:Math.min(740,host.width-48)
    title:qsTr("Configurações da câmera")
    padding:16
    background:Rectangle {radius:14;color:panel.host.surface;border.color:panel.host.line}
    header:Label {text:panel.title;leftPadding:16;topPadding:14;font.bold:true;font.pixelSize:20;color:panel.host.ink}
    component Section:RowLayout {
        required property string heading
        Layout.fillWidth:true
        spacing:12
        Label {text:parent.heading;color:panel.host.ink;font.bold:true;font.pixelSize:15}
        Rectangle {Layout.fillWidth:true;height:1;color:panel.host.line}
    }
    property bool enabledAI:false
    signal toggleAI()
    property alias filtering:filters.checked
    property alias masked:privacy.enabledZone
    component Field:SpinBox {
        from:0; to:100; editable:true
        implicitWidth:116;implicitHeight:36
        onValueModified:panel.apply()
    }
    component Zone:ColumnLayout {
        id:z
        function restore(a,active){
            toggle.checked=active
            leftBox.value=a[0];topBox.value=a[1];widthBox.value=a[2];heightBox.value=a[3]
        }
        required property string caption
        property alias enabledZone:toggle.checked
        readonly property var values:[leftBox.value,topBox.value,widthBox.value,heightBox.value]
        CheckField { id:toggle; text:z.caption; implicitHeight:33; onToggled:panel.apply() }
        RowLayout {
            enabled:toggle.checked
            Label { text:"X" }
            Field { id:leftBox;Accessible.name:z.caption+qsTr(" · Origem X"); to:99 }
            Label { text:"Y" }
            Field { id:topBox;Accessible.name:z.caption+qsTr(" · Origem Y"); to:99 }
            Label { text:qsTr("Largura") }
            Field { id:widthBox;Accessible.name:z.caption+qsTr(" · Largura"); from:1; to:100-leftBox.value; value:50 }
            Label { text:qsTr("Altura") }
            Field { id:heightBox;Accessible.name:z.caption+qsTr(" · Altura"); from:1; to:100-topBox.value; value:50 }
        }
    }
    function restore(v) {
        engineChoice.currentIndex=availableModels.indexOf(controller.selectedDetector())
        classes.currentIndex=Math.max(0,classes.find(v.label))
        turn.currentIndex=v.turn;mirror.checked=v.mirror;zoom.value=v.zoom
        filters.checked=v.filters;motion.checked=v.motion;score.value=v.confidence;hz.value=v.hz
        privacy.restore(v.mask,v.hide)
        roi.restore(v.roi,v.roi[2]!==100 || v.roi[3]!==100)
    }
    readonly property var availableModels:controller.availableDetectors()
    function apply() {
        controller.options({turn:turn.currentIndex,mirror:mirror.checked,zoom:zoom.value,
            filters:filters.checked,motion:motion.checked,confidence:score.value,hz:hz.value,
            label:classes.currentIndex>0 ? classes.currentText : "",hide:privacy.enabledZone,
            mask:privacy.values,roi:roi.enabledZone ? roi.values : [0,0,100,100]})
    }
    contentItem:ColumnLayout {
        spacing:6
        Section {heading:qsTr("Imagem e movimento")}
        RowLayout {
            CheckField { id:filters; text:qsTr("Filtros visuais"); checked:true; onToggled:panel.apply() }
            CheckField { id:motion; text:qsTr("Movimento"); checked:true; onToggled:panel.apply() }
            CheckField { id:mirror; text:qsTr("Espelhar"); onToggled:panel.apply() }
        }
        RowLayout {
            Label { text:qsTr("Rotação") }
            Choice { id:turn;Accessible.name:qsTr("Rotação"); model:["0°","90°","180°","270°"]; onActivated:panel.apply() }
            Label { text:qsTr("Zoom digital (%)") }
            Field { id:zoom;Accessible.name:qsTr("Zoom digital em porcentagem"); from:100; to:400; value:100; stepSize:25 }
        }
        Section {heading:qsTr("Inteligência artificial local")}
        RowLayout {
            CheckField {text:qsTr("Ativar IA");checked:panel.enabledAI;onToggled:panel.toggleAI()}
            Choice {
                id:engineChoice
                Accessible.name:qsTr("Modelo de detecção")
                model:panel.availableModels.map(i=>["YOLOv8s · Open Images","YOLO26s · Geral","YOLOX-S · Leve"][i])
                currentIndex:panel.availableModels.indexOf(panel.controller.selectedDetector())
                Layout.fillWidth:true
                onActivated:{classes.currentIndex=0;panel.controller.selectDetector(panel.availableModels[currentIndex])}
            }
        }
        RowLayout {
            Label { text:qsTr("Confiança (%)") }
            Field { id:score;Accessible.name:qsTr("Confiança mínima em porcentagem"); from:5; to:99; value:35 }
            Label { text:qsTr("Limite por s") }
            Field { id:hz;Accessible.name:qsTr("Máximo de análises por segundo"); from:1; to:30; value:5 }
            Choice { id:classes;Accessible.name:qsTr("Categorias da análise"); Layout.fillWidth:true; model:["Todas as classes"].concat(Array.from(panel.controller.modelLabels(panel.availableModels[engineChoice.currentIndex]!==0))); onActivated:panel.apply() }
        }
        Section {heading:qsTr("Áreas da imagem (%)")}
        Zone { id:privacy; caption:qsTr("Privacidade  ·  Ocultar antes da rotação e do zoom") }
        Zone { id:roi; caption:qsTr("Região de interesse  ·  Limitar IA e movimento à área final") }
        Rectangle { Layout.fillWidth:true;height:1;color:panel.host.line }
        RowLayout {
            Label { text:qsTr("Atenção  ·  Desligar os filtros encerra a gravação processada."); color:panel.host.warning; wrapMode:Text.WordWrap; Layout.fillWidth:true }
            AppButton { theme:panel.host; text:"Fechar"; onClicked:panel.close() }
        }
    }
}
