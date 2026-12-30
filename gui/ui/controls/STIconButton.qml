import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

import SolTrace

Rectangle {
    id: control

    signal clicked

    property alias icon: icon_label.text
    property string label: ""
    property real padding: 10
    property real iconSize: 16
    property real spacing: 6
    property string toolTip: ""
    readonly property alias containsMouse: action.hovered
    readonly property bool hasLabel: label.length > 0

    width: implicitWidth
    height: implicitHeight

    radius: height / 2

    color: {
        if (action.down) return Material.highlightedRippleColor
        if (action.hovered) return Material.rippleColor
        return "transparent"
    }

    border.color: action.visualFocus ? Material.accentColor : Material.dividerColor
    border.width: action.visualFocus ? 2 : action.down ? 1 : 0

    implicitHeight: Math.max(icon_label.implicitHeight,
                             text_label.implicitHeight) + padding
    implicitWidth: hasLabel ?
                       icon_label.implicitWidth + spacing
                       + text_label.implicitWidth + padding
                     : implicitHeight

    Row {
        anchors.centerIn: parent
        spacing: control.hasLabel ? control.spacing : 0

        Label {
            id: icon_label

            anchors.verticalCenter: parent.verticalCenter

            font.family: "Font Awesome 7 Free"
            font.pointSize: control.iconSize

            horizontalAlignment: Qt.AlignHCenter
            verticalAlignment: Qt.AlignVCenter
        }

        Label {
            id: text_label

            anchors.verticalCenter: parent.verticalCenter

            visible: control.hasLabel
            text: control.label
            font.pointSize: App.theme.labelSize
            verticalAlignment: Qt.AlignVCenter
        }
    }

    STActionTarget {
        id: action
        anchors.fill: control
        text: control.toolTip || control.label
        onClicked: control.clicked()
    }

    STToolTip {
        visible: control.containsMouse && control.toolTip.length > 0
        text: control.toolTip
    }
}
