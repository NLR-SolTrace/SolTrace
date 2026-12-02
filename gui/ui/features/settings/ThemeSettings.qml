import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

import SolTrace

STScrollView {
    id: root

    Layout.fillWidth: true
    Layout.fillHeight: true
    contentWidth: availableWidth
    clip: true

    readonly property var tintOptions: [
        { label: qsTr("Default"), value: App.theme.glassTintDefault },
        { label: qsTr("Red"), value: App.theme.glassTintRed },
        { label: qsTr("Pink"), value: App.theme.glassTintPink },
        { label: qsTr("Purple"), value: App.theme.glassTintPurple },
        { label: qsTr("Indigo"), value: App.theme.glassTintIndigo },
        { label: qsTr("Blue"), value: App.theme.glassTintBlue },
        { label: qsTr("Cyan"), value: App.theme.glassTintCyan },
        { label: qsTr("Teal"), value: App.theme.glassTintTeal },
        { label: qsTr("Green"), value: App.theme.glassTintGreen },
        { label: qsTr("Lime"), value: App.theme.glassTintLime },
        { label: qsTr("Yellow"), value: App.theme.glassTintYellow },
        { label: qsTr("Amber"), value: App.theme.glassTintAmber },
        { label: qsTr("Orange"), value: App.theme.glassTintOrange },
        { label: qsTr("Brown"), value: App.theme.glassTintBrown },
        { label: qsTr("Grey"), value: App.theme.glassTintGrey },
    ]

    function reset() {
        App.theme.glassTint = App.theme.glassTintDefault
        App.theme.glassClarity = App.theme.glassClarityBalanced
        App.theme.fontSize = App.theme.fontSizeDefault
    }

    ColumnLayout {
        width: root.availableWidth
        spacing: 12

        Header {
            text: qsTr("Theme")
        }

        STPropertyPanel {
            Layout.fillWidth: true
            title: qsTr("Glass Tint")
            collapsed: false

            Flow {
                Layout.fillWidth: true
                Layout.columnSpan: 2
                spacing: 8

                Repeater {
                    model: root.tintOptions

                    Rectangle {
                        id: tintPill
                        required property var modelData

                        readonly property bool selected: App.theme.glassTint === modelData.value

                        width: tintRow.implicitWidth + 18
                        height: Math.max(30, tintRow.implicitHeight + 8)
                        radius: height / 2
                        color: selected ? Qt.alpha(Material.accentColor, 0.18)
                                        : App.theme.glassColorA(0.08)
                        border.width: selected ? 2 : 1
                        border.color: selected ? Material.accentColor
                                               : Material.dividerColor

                        RowLayout {
                            id: tintRow
                            anchors.centerIn: parent
                            spacing: 7

                            Rectangle {
                                Layout.preferredWidth: 14
                                Layout.preferredHeight: 14
                                radius: 7
                                color: App.theme.tintColor(tintPill.modelData.value)
                                border.color: Qt.alpha(App.theme.fontColor, 0.3)
                            }

                            Label {
                                text: tintPill.modelData.label
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            hoverEnabled: true
                            onClicked: App.theme.glassTint = tintPill.modelData.value
                        }
                    }
                }
            }
        }

        STPropertyPanel {
            Layout.fillWidth: true
            title: qsTr("Glass Translucency")
            collapsed: false

            STComboBar {
                Layout.fillWidth: true
                Layout.columnSpan: 2
                model: [qsTr("Clear"), qsTr("Balanced"), qsTr("Solid")]
                currentIndex: App.theme.glassClarity
                onCurrentIndexChanged: App.theme.glassClarity = currentIndex
            }
        }

        STPropertyPanel {
            Layout.fillWidth: true
            title: qsTr("Font Size")
            collapsed: false

            STComboBar {
                Layout.fillWidth: true
                Layout.columnSpan: 2
                model: [qsTr("Small"), qsTr("Default"), qsTr("Large")]
                currentIndex: App.theme.fontSize
                onCurrentIndexChanged: App.theme.fontSize = currentIndex
            }
        }

        Item { Layout.fillHeight: true }
    }
}
