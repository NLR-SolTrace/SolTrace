import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

import SolTrace

STPopup {
    id: root

    required property var filterModel
    required property var elementModel
    signal pickFromViewport()

    readonly property bool allContributions:
        filterModel.contribution_mode === FluxContribution.All
    readonly property var contributionModes: [
        qsTr("All"), qsTr("Coming Immediately From"), qsTr("Coming From")
    ]

    margins: 1
    padding: 8

    contentItem: ColumnLayout {
        spacing: 6

        Label {
            Layout.fillWidth: true
            text: qsTr("Ray Contributions")
            font.bold: true
        }

        STComboBox {
            Layout.fillWidth: true
            model: root.contributionModes
            currentIndex: root.filterModel.contribution_mode
            onActivated: root.filterModel.contribution_mode = currentIndex

            ToolTip.visible: hovered
            ToolTip.text: qsTr("For a ray that goes B → C → A, Coming Immediately From matches C. Coming From matches B or C.")
        }

        STSearchField {
            id: elementSearch
            Layout.fillWidth: true
            visible: !root.allContributions
        }

        STButton {
            Layout.fillWidth: true
            visible: !root.allContributions
            text: qsTr("Pick from Viewport")
            left_text_icon: "\uf245"
            onClicked: root.pickFromViewport()
        }

        ListView {
            Layout.fillWidth: true
            Layout.preferredHeight: 180
            visible: !root.allContributions
            clip: true

            model: EntityListFilter {
                sourceModel: root.visible ? root.elementModel : null
                name_filter: elementSearch.text
            }

            ScrollBar.vertical: STScrollBar { }

            delegate: CheckDelegate {
                required property string name
                required property db_entity entity

                width: ListView.view.width
                text: name
                checked: root.filterModel.upstream_elements.some(
                             selected => selected === entity)
                onToggled: root.filterModel.set_upstream_selected(entity, checked)
            }
        }

        Label {
            Layout.fillWidth: true
            visible: !root.allContributions &&
                     root.filterModel.upstream_elements.length === 0
            text: qsTr("Select at least one element.")
        }

        STSwitch {
            Layout.fillWidth: true
            visible: root.allContributions
            text: qsTr("Include Direct Sun Rays")
            checked: root.filterModel.include_direct_sun_rays
            onToggled: root.filterModel.include_direct_sun_rays = checked

            ToolTip.visible: hovered
            ToolTip.text: qsTr("Include hits with no previous physical ray interaction.")
        }

        STSwitch {
            Layout.fillWidth: true
            text: qsTr("Only Rays Terminating Here")
            checked: root.filterModel.terminal_interactions_only
            onToggled: root.filterModel.terminal_interactions_only = checked

            ToolTip.visible: hovered
            ToolTip.text: qsTr("Include only rays absorbed by the mapped element.")
        }

        STButton {
            Layout.alignment: Qt.AlignRight
            text: qsTr("Reset Filters")
            onClicked: {
                elementSearch.text = ""
                root.filterModel.reset_contribution_filters()
            }
        }
    }
}
