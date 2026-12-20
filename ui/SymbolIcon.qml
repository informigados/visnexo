import QtQuick
import "Icons.js" as Icons

Image {
    id:icon
    required property string glyph
    required property color ink
    property int side:18
    readonly property string drawing:Icons.path(glyph)
    visible:drawing!==""
    width:side
    height:side
    sourceSize.width:side*2
    sourceSize.height:side*2
    smooth:true
    Accessible.ignored:true
    source:drawing==="" ? "" : "data:image/svg+xml,"+encodeURIComponent(
        "<svg xmlns='http://www.w3.org/2000/svg' width='24' height='24' viewBox='0 0 24 24'><path stroke='"+
        ink+"' fill='none' stroke-width='1.85' stroke-linecap='round' stroke-linejoin='round' d='"+drawing+"'/></svg>")
}