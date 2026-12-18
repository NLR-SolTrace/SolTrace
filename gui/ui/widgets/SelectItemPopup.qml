import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

import SolTrace

STPopup {
    id: root

    property var source_model: null

    property bool allowNothing: false

    property string filterText

    property list<db_entity> exclude
    property var acceptEntity: null

    signal selectedEntity(db_entity item)
    signal selectedNothing()

    ColumnLayout {
        anchors.fill: parent

        spacing: 0

        STSearchField {
            id: search_field
            Layout.fillWidth: true

            Binding {
                target: root
                property: "filterText"
                value: search_field.text
            }
        }

        ListView {
            Layout.preferredHeight: 256
            Layout.fillWidth: true
            clip: true

            model: EntityListFilter {
                sourceModel: root.visible ? root.source_model : null
                name_filter: root.filterText
                excluded_entities: root.exclude
                accept_entity: root.acceptEntity
            }

            ScrollBar.vertical: STScrollBar { }

            delegate: STItemDelegate {
                id: delegate

                required property int index
                required property string name
                required property var entity

                text: name

                onClicked: {
                    selectedEntity(delegate.entity)
                    root.close()
                }
            }
        }

        STButton {
            id: do_nothing
            visible: root.allowNothing
            Layout.fillWidth: true

            text: qsTr("Unassign")

            onClicked: {
                root.selectedNothing()
                root.close()
            }
        }
    }
}
