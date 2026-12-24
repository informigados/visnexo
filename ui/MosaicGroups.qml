import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id:groups
    required property var host
    required property var mosaic
    parent:Overlay.overlay
    anchors.centerIn:parent
    width:Math.min(680,host.width-32)
    modal:true
    background:Rectangle {radius:12;color:groups.host.surface;border.color:groups.host.line}
    title:editing ? (editingId ? qsTr("Editar conjunto"):qsTr("Novo conjunto")):qsTr("Conjuntos do mosaico")
    property bool editing:false
    property bool confirming:false
    property string selectedId:""
    property string editingId:""
    property var members:[]
    property string error:""
    readonly property int selectedIndex:mosaic.savedGroups.findIndex(group=>group.id===selectedId)
    readonly property var selectedGroup:selectedIndex>=0 ? mosaic.savedGroups[selectedIndex]:null
    readonly property var available:host.channelCodes.map((code,index)=>index).filter(index=>!members.includes(index))

    onAboutToShow:{
        selectedId=mosaic.currentGroup ? mosaic.currentGroup.id:""
        editing=false
        confirming=false
        error=""
    }

    function edit(group){
        editingId=group ? group.id:""
        nameField.text=group ? group.name:""
        members=group ? Array.from(group.members):[]
        error=""
        editing=true
        chosen.currentIndex=members.length ? 0:-1
        nameField.forceActiveFocus()
        nameField.selectAll()
    }
    function add(index){
        members=members.concat(index)
        chosen.currentIndex=members.length-1
        chosen.positionViewAtEnd()
    }
    function move(offset){
        const from=chosen.currentIndex
        const to=from+offset
        if(from<0 || to<0 || to>=members.length)return
        const reordered=members.slice()
        reordered.splice(to,0,reordered.splice(from,1)[0])
        members=reordered
        chosen.currentIndex=to
        chosen.positionViewAtIndex(to,ListView.Contain)
    }
    function removeChannel(){
        const index=chosen.currentIndex
        if(index<0)return
        members=members.filter((channel,row)=>row!==index)
        chosen.currentIndex=Math.min(index,members.length-1)
    }
    function save(){
        const id=studio.saveMosaicGroup(editingId,nameField.text,members)
        if(!id){error=qsTr("Não foi possível salvar. Confira o nome e os canais do conjunto.");return}
        mosaic.reloadGroups()
        mosaic.activateGroup(id)
        close()
    }

    component Btn:AppButton {theme:groups.host}
    component ChannelRow:ItemDelegate {
        id:row
        property bool addAction:false
        background:Rectangle {
            radius:5
            color:row.highlighted ? groups.host.wash:row.hovered ? groups.host.hoverFill:"transparent"
            border.width:row.visualFocus ? 2:0
            border.color:groups.host.focusRing
        }
        contentItem:RowLayout {
            Label {Layout.fillWidth:true;text:row.text;textFormat:Text.PlainText;elide:Text.ElideRight;color:groups.host.ink}
            SymbolIcon {
                visible:row.addAction;glyph:"Aproximar";side:15;ink:groups.host.action
                Layout.preferredWidth:side;Layout.preferredHeight:side
            }
        }
    }
    contentItem:ColumnLayout {
        spacing:10
        Choice {
            id:picker
            objectName:"mosaicGroupPicker"
            visible:!groups.editing && !groups.confirming
            Layout.fillWidth:true
            translateOptions:false
            model:[qsTr("Todos os canais")].concat(groups.mosaic.savedGroups.map(group=>group.name))
            currentIndex:groups.selectedIndex+1
            Accessible.name:qsTr("Conjuntos do mosaico")
            onActivated:{groups.error="";groups.selectedId=currentIndex>0 ? groups.mosaic.savedGroups[currentIndex-1].id:""}
        }
        Label {
            visible:groups.confirming
            Layout.fillWidth:true
            text:qsTr("Excluir o conjunto “%1”? As câmeras e as gravações serão mantidas.").arg(groups.selectedGroup?.name || "")
            textFormat:Text.PlainText
            wrapMode:Text.Wrap
        }
        TextField {
            id:nameField
            objectName:"mosaicGroupName"
            visible:groups.editing
            Layout.fillWidth:true
            placeholderText:qsTr("Nome do conjunto")
            Accessible.name:placeholderText
            maximumLength:48
            selectByMouse:true
            onTextEdited:groups.error=""
        }
        RowLayout {
            visible:groups.editing
            spacing:18
            ColumnLayout {
                Layout.fillWidth:true
                Layout.preferredWidth:1
                Label {text:qsTr("Adicionar canais");font.bold:true}
                ListView {
                    Layout.fillWidth:true;Layout.preferredHeight:220;clip:true
                    model:groups.available
                    ScrollBar.vertical:ScrollBar {}
                    delegate:ChannelRow {
                        required property int modelData
                        objectName:"mosaicGroupAdd"+modelData
                        width:ListView.view.width-10
                        addAction:true
                        text:groups.mosaic.channelLabel(modelData)
                        Accessible.description:qsTr("Adicionar ao conjunto")
                        onClicked:groups.add(modelData)
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth:true
                Layout.preferredWidth:1
                Label {text:qsTr("Ordem no conjunto");font.bold:true}
                ListView {
                    id:chosen
                    Layout.fillWidth:true;Layout.preferredHeight:220;clip:true
                    model:groups.members
                    ScrollBar.vertical:ScrollBar {}
                    delegate:ChannelRow {
                        required property int index
                        required property int modelData
                        width:ListView.view.width-10
                        text:groups.mosaic.channelLabel(modelData)
                        highlighted:ListView.isCurrentItem
                        onClicked:chosen.currentIndex=index
                    }
                }
            }
        }
        RowLayout {
            visible:groups.editing
            Item {Layout.fillWidth:true}
            Btn {objectName:"mosaicGroupMoveUp";text:"Mover para cima";glyph:"Subir";compact:true;enabled:chosen.currentIndex>0;onClicked:groups.move(-1)}
            Btn {text:"Mover para baixo";glyph:"Descer";compact:true;enabled:chosen.currentIndex>=0 && chosen.currentIndex+1<groups.members.length;onClicked:groups.move(1)}
            Btn {text:"Retirar canal";glyph:"Reduzir";compact:true;enabled:chosen.currentIndex>=0;onClicked:groups.removeChannel()}
        }
        Label {
            visible:!!groups.error
            Layout.fillWidth:true
            color:groups.host.danger
            text:groups.error
            wrapMode:Text.Wrap
        }
        RowLayout {
            visible:!groups.editing && !groups.confirming
            Btn {objectName:"mosaicGroupNew";text:"Novo conjunto";glyph:"Aproximar";onClicked:groups.edit(null)}
            Btn {objectName:"mosaicGroupEdit";text:"Editar";glyph:"Revisar";enabled:!!groups.selectedGroup;onClicked:groups.edit(groups.selectedGroup)}
            Btn {text:"Excluir";compact:true;danger:true;enabled:!!groups.selectedGroup;onClicked:{groups.error="";groups.confirming=true}}
            Item {Layout.fillWidth:true}
            Btn {text:"Fechar";onClicked:groups.close()}
            Btn {objectName:"mosaicGroupOpen";text:"Abrir";primary:true;onClicked:{groups.mosaic.activateGroup(groups.selectedId);groups.close()}}
        }
        RowLayout {
            visible:groups.editing || groups.confirming
            Item {Layout.fillWidth:true}
            Btn {text:"Cancelar";onClicked:{groups.editing=false;groups.confirming=false;groups.error=""}}
            Btn {
                objectName:"mosaicGroupSave"
                visible:groups.editing; text:"Salvar";primary:true
                enabled:!!nameField.text.trim() && groups.members.length>0
                onClicked:groups.save()
            }
            Btn {
                visible:groups.confirming;text:"Excluir";danger:true
                onClicked:{
                    if(!studio.removeMosaicGroup(groups.selectedId)){
                        groups.error=qsTr("Não foi possível excluir o conjunto.")
                        return
                    }
                    groups.mosaic.reloadGroups()
                    groups.selectedId=""
                    groups.confirming=false
                }
            }
        }
    }
}
