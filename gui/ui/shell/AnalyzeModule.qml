import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Effects
import QtQuick.Layouts

import SolTrace

ColumnLayout {
    id: root

    InlineDocumentation {
        key: "workflow.analyze"
        Layout.fillWidth: true
        Layout.leftMargin: 10
        Layout.rightMargin: 10
        Layout.bottomMargin: 8
    }


    STTabBar {
        id: bar
        compact: true

        currentIndex: Math.min(App.view.analyze_section, 4)
        onCurrentIndexChanged: App.view.analyze_section = currentIndex

        Layout.fillWidth: true

        model: [qsTr("Results"), qsTr("Intersections"), qsTr("Flux"),
                qsTr("Ray Volume"), qsTr("Export")]
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 1
        color: Material.dividerColor
    }

    StackLayout {
        currentIndex: bar.currentIndex
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 8

        ResultListPane {}

        AnalyzeIntersections {

        }

        AnalyzeFlux {

        }

        AnalyzeRayVolume {}

        AnalyzeExport {

        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 1
        color: Material.dividerColor
    }

    WorkflowStepper {
        previous: qsTr("Trace Scene")
        currentIndex: ViewModule.Analyze
    }
}
