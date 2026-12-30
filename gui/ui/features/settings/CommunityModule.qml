import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

import SolTrace

STScrollView {
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true
    contentWidth: availableWidth

    function metadata(key, field) {
        const value = App.docs.get(key, field)
        return value.startsWith("Error:") ? "" : value
    }

    function member(key) {
        const docKey = "team." + key
        const website = metadata(docKey, "website")
        return {
            name: metadata(docKey, "name"),
            role: metadata(docKey, "role"),
            description: App.docs.get(docKey),
            website: website.length > 0 ? website : metadata(docKey, "url"),
            email: metadata(docKey, "email")
        }
    }

    function addMembers(model, keys) {
        for (let key of keys) model.append(member(key))
    }

    ColumnLayout {
        width: root.availableWidth
        spacing: 12

        Header {
            text: qsTr("Community")
        }

        Rectangle {
            id: banner
            Layout.fillWidth: true
            implicitHeight: bannerContent.implicitHeight + 24
            radius: 12
            clip: true
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "#1a3a8a" }
                GradientStop { position: 0.35; color: "#1e2a6e" }
                GradientStop { position: 0.7; color: "#2d1b69" }
                GradientStop { position: 1.0; color: "#3b0764" }
            }

            ColumnLayout {
                id: bannerContent
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("Join SolTrace Discussions ->")
                    color: "white"
                    font.bold: true
                    font.pointSize: App.theme.labelSize + 2

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        hoverEnabled: true
                        onClicked: Qt.openUrlExternally("https://github.com/NatLabRockies/SolTrace/discussions")
                        onContainsMouseChanged: parent.opacity = containsMouse ? 0.85 : 1.0
                    }
                }

                Flow {
                    id: bannerPills

                    Layout.preferredWidth: 0.5 * parent.width
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 6

                    Repeater {
                        model: [
                            { emoji: "\uf0a1", label: qsTr("Announcements"), slug: "announcements" },
                            { emoji: "\uf4ad", label: qsTr("General"), slug: "general" },
                            { emoji: "\uf0eb", label: qsTr("Ideas"), slug: "ideas" },
                            { emoji: "\uf059", label: "Q&A", slug: "q-a" },
                            { emoji: "\ue209", label: qsTr("Show and tell"), slug: "show-and-tell" }
                        ]

                        Rectangle {
                            id: linkPill
                            required property var modelData

                            radius: height / 2
                            color: pillMouse.containsMouse ? Qt.rgba(1, 1, 1, 0.2) : Qt.rgba(1, 1, 1, 0.1)
                            border.color: Qt.rgba(1, 1, 1, 0.25)

                            width: pillLayout.implicitWidth + 20
                            height: pillLayout.implicitHeight + 8

                            RowLayout {
                                id: pillLayout
                                anchors.centerIn: parent

                                Label {
                                    font.family: "Font Awesome 7 Free"
                                    text: modelData.emoji
                                    color: "white"
                                }

                                Label {
                                    text: modelData.label
                                    color: "white"
                                }
                            }

                            MouseArea {
                                id: pillMouse
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                hoverEnabled: true
                                onClicked: Qt.openUrlExternally(
                                    "https://github.com/NatLabRockies/SolTrace/discussions/categories/" + modelData.slug)
                            }
                        }
                    }
                }
            }
        }

        STPropertyPanel {
            Layout.fillWidth: true

            title: qsTr("Links")
            collapsed: false

            Flow {
                Layout.row: 0
                Layout.fillWidth: true

                STButton {
                    text: "SolTrace"
                    left_text_icon: "\uf08e"

                    onClicked: {
                        Qt.openUrlExternally("https://github.com/NatLabRockies/SolTrace")
                    }
                }

                STButton {
                    text: qsTr("SolTrace Issue Tracker")
                    left_text_icon: "\uf08e"

                    onClicked: {
                        Qt.openUrlExternally("https://github.com/NatLabRockies/SolTrace/issues")
                    }
                }
            }

            Flow {
                Layout.row: 1
                Layout.fillWidth: true

                STButton {
                    text: qsTr("SolTrace GUI")
                    left_text_icon: "\uf08e"

                    onClicked: {
                        Qt.openUrlExternally("https://github.com/nicholasbl/SolTrace")
                    }
                }

                STButton {
                    text: qsTr("SolTrace GUI Issue Tracker")
                    left_text_icon: "\uf08e"

                    onClicked: {
                        Qt.openUrlExternally("https://github.com/nicholasbl/SolTrace/issues")
                    }
                }
            }
        }

        TeamGallery {
            title: qsTr("Principal Investigator")
            Layout.fillWidth: true
            model: ListModel {
                Component.onCompleted: root.addMembers(this, ["w_hamilton"])
            }
        }

        TeamGallery {
            title: qsTr("Backend Team")
            Layout.fillWidth: true
            model: ListModel {
                Component.onCompleted: root.addMembers(this,
                    ["m_wagner", "t_brown", "j_maack", "l_fang", "n_edwards"])
            }
        }

        TeamGallery {
            title: qsTr("Frontend Team")
            Layout.fillWidth: true
            model: ListModel {
                Component.onCompleted: root.addMembers(this,
                    ["n_brunhart_lupo", "r_shantivong", "k_gruchalla"])
            }
        }

        Item { Layout.fillHeight: true }
    }
}
