import QtQuick

Rectangle {
    id: root

    required property var projectedAxes

    implicitWidth: 76
    implicitHeight: 76
    radius: width / 2
    color: "#A6212934"
    border.color: "#10FFFFFF"

    Rectangle {
        anchors.centerIn: parent
        width: 5
        height: width
        radius: width / 2
        color: "#D2D9E2"
    }

    Repeater {
        model: [
            { label: "X", color: "#e74c3c" },
            { label: "Y", color: "#3498db" },
            { label: "Z", color: "#2ecc71" }
        ]

        delegate: Item {
            id: axis

            required property int index
            required property var modelData

            readonly property vector3d direction: root.projectedAxes[index]
                                                   ?? Qt.vector3d(0, 0, 0)
            readonly property real axisLength: 23
            readonly property real dx: direction.x * axisLength
            readonly property real dy: direction.y * axisLength

            anchors.centerIn: parent
            z: 2 + direction.z

            Rectangle {
                y: -height / 2
                width: Math.hypot(axis.dx, axis.dy)
                height: 2
                radius: height / 2
                color: axis.modelData.color
                transformOrigin: Item.Left
                rotation: Math.atan2(axis.dy, axis.dx) * 180 / Math.PI
            }

            Rectangle {
                x: axis.dx - width / 2
                y: axis.dy - height / 2
                width: 16
                height: width
                radius: width / 2
                color: axis.modelData.color

                Text {
                    anchors.centerIn: parent
                    text: axis.modelData.label
                    color: "#101820"
                    font.pixelSize: 11
                    font.bold: true
                }
            }
        }
    }
}
