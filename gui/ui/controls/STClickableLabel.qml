import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

import SolTrace

Label {
    id: control

    text: ""
    
    signal clicked

    property alias containsMouse: action.hovered
    property string accessibleName: text

    property int borderWidth: 0

    Rectangle {
        id: hover_rect
        anchors.fill: parent
        radius: width / 2

        anchors.margins: -5

        color: action.down ? Material.highlightedRippleColor
                           : action.hovered ? Material.rippleColor : "transparent"

        border.color: action.visualFocus ? Material.accentColor : Material.dividerColor
        border.width: action.visualFocus ? 2 : control.borderWidth

        Behavior on color {
            ColorAnimation {
                duration: 100
            }
        }
    }

    STActionTarget {
        id: action
        anchors.fill: parent
        text: control.accessibleName
        onClicked: control.clicked()
    }
}
