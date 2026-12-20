import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id:frame
    required property var host
    required property var state
    required property string sourcePath
    signal expand()
    property bool clean:false
    property real zoom:1
    property bool crop:false
    property real panX:0
    property real panY:0
    readonly property int frameW:state.width || 1
    readonly property int frameH:state.height || 1
    readonly property real ratio:crop ? Math.max(width/frameW,height/frameH) : Math.min(width/frameW,height/frameH)
    readonly property real limitX:Math.max(0,(picture.width-width)/2)
    readonly property real limitY:Math.max(0,(picture.height-height)/2)
    readonly property string session:state.meta && state.meta.session || ""
    onSessionChanged:reset()
    clip:true
    function reset(){zoom=1;panX=0;panY=0;crop=false}
    function clamp(value,limit){return Math.max(-limit,Math.min(limit,value))}
    function magnify(factor,x,y){
        const next=Math.max(1,Math.min(8,zoom*factor))
        const scale=next/zoom
        const dx=clamp(panX,limitX)*scale+(x-width/2)*(1-scale)
        const dy=clamp(panY,limitY)*scale+(y-height/2)*(1-scale)
        zoom=next
        panX=clamp(dx,limitX)
        panY=clamp(dy,limitY)
    }
    Image {
        id:picture
        width:frame.frameW*frame.ratio*frame.zoom
        height:frame.frameH*frame.ratio*frame.zoom
        x:(frame.width-width)/2+frame.clamp(frame.panX,frame.limitX)
        y:(frame.height-height)/2+frame.clamp(frame.panY,frame.limitY)
        fillMode:Image.PreserveAspectFit
        source:frame.sourcePath
        cache:false
    }
    MouseArea {
        id:touch
        anchors.fill:parent
        enabled:!!frame.state.frames
        hoverEnabled:true
        cursorShape:pressed ? Qt.ClosedHandCursor : frame.limitX>0 || frame.limitY>0 ? Qt.OpenHandCursor : Qt.ArrowCursor
        property point origin
        onPressed:mouse=>origin=Qt.point(mouse.x-frame.clamp(frame.panX,frame.limitX),mouse.y-frame.clamp(frame.panY,frame.limitY))
        onPositionChanged:mouse=>{
            if(pressed){
                frame.panX=frame.clamp(mouse.x-origin.x,frame.limitX)
                frame.panY=frame.clamp(mouse.y-origin.y,frame.limitY)
            }
        }
        onDoubleClicked:frame.expand()
        onWheel:wheel=>{
            if(wheel.angleDelta.y) frame.magnify(Math.pow(1.25,wheel.angleDelta.y/120),wheel.x,wheel.y)
        }
    }
    HoverHandler {id:hover}
    Rectangle {
        anchors.horizontalCenter:parent.horizontalCenter
        anchors.bottom:parent.bottom;anchors.bottomMargin:5
        width:buttons.implicitWidth+8;height:38;radius:8
        color:frame.host.surface
        visible:!frame.clean && !!frame.state.frames && frame.width>=width && frame.height>=72 &&
                (hover.hovered || buttons.activeFocus || frame.zoom>1 || frame.crop)
        RowLayout {
            id:buttons
            anchors.centerIn:parent;spacing:2
            component Tool:AppButton {theme:frame.host;compact:true;implicitWidth:34;implicitHeight:32}
            Tool {text:"Reduzir";enabled:frame.zoom>1;onClicked:frame.magnify(0.8,frame.width/2,frame.height/2)}
            Tool {text:"Aproximar";enabled:frame.zoom<8;onClicked:frame.magnify(1.25,frame.width/2,frame.height/2)}
            AppButton {
                theme:frame.host;implicitHeight:32
                text:Math.round(frame.zoom*100)+"%";glyph:"Restaurar"
                Accessible.name:qsTr("Restaurar enquadramento")
                onClicked:frame.reset()
            }
            Tool {text:"Preencher";selected:frame.crop;onClicked:{frame.crop=!frame.crop;frame.panX=0;frame.panY=0}}
        }
    }
}