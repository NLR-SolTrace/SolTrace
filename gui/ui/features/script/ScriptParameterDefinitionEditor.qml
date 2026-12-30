pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import SolTrace

STDialog {
    id: root

    required property var module
    required property var parameters
    property int parameterIndex: -1
    property var original: ({})
    property bool attemptedSave: false
    readonly property string parameterType: type_field.currentValue ?? ""
    readonly property bool numeric: parameterType === "integer" || parameterType === "real"
    readonly property bool vector: parameterType === "vec3" || parameterType === "position"
    readonly property bool stringType: parameterType === "string"
    readonly property var definition: buildDefinition()
    readonly property string error: attemptedSave ? definitionError() : ""

    signal updated(int index, var definition)

    modal: true
    closePolicy: Popup.CloseOnEscape
    anchors.centerIn: parent
    width: Math.min((parent?.width ?? 572) - 32, 540)
    height: Math.min((parent?.height ?? 632) - 32, 600, implicitHeight)
    title: parameterIndex < 0 ? qsTr("Add Parameter") : qsTr("Edit Parameter")

    function fieldText(value) {
        return String(value ?? "")
    }

    function show(index, definition) {
        parameterIndex = index
        original = definition ?? {}
        attemptedSave = false
        let type = String(original.type ?? "").trim().toLowerCase()
        if (type === "vector3" || type === "vector3d") type = "vec3"
        const typeIndex = type_field.indexOfValue(type)
        type_field.currentIndex = typeIndex < 0 ? 0 : typeIndex
        identifier.text = fieldText(original.id)
        display_name.text = fieldText(original.name)
        description.text = fieldText(original.description)
        const value = original.default
        number_default.text = typeof value === "number" ? String(value) : "0"
        string_default.text = typeof value === "string" ? value : ""
        x_default.text = Array.isArray(value) ? fieldText(value[0]) : "0"
        y_default.text = Array.isArray(value) ? fieldText(value[1]) : "0"
        z_default.text = Array.isArray(value) ? fieldText(value[2]) : "0"
        minimum.text = fieldText(original.minimum)
        maximum.text = fieldText(original.maximum)
        step.text = fieldText(original.step)
        decimals.text = fieldText(original.decimals)
        unit.text = fieldText(original.unit)
        choices.text = Array.isArray(original.choices) ? original.choices.join("\n") : ""
        scroll.contentItem.contentY = 0
        open()
    }

    function numericValue(text) {
        return text.trim().length ? Number(text) : NaN
    }

    function buildDefinition() {
        const edited = Object.assign({}, original)
        edited.id = identifier.text.trim()
        edited.type = parameterType
        if (display_name.text.length) edited.name = display_name.text
        else delete edited.name
        if (description.text.length) edited.description = description.text
        else delete edited.description

        delete edited.minimum
        delete edited.maximum
        delete edited.step
        delete edited.decimals
        delete edited.unit
        delete edited.choices

        if (numeric) {
            edited.default = numericValue(number_default.text)
            if (minimum.text.trim().length) edited.minimum = numericValue(minimum.text)
            if (maximum.text.trim().length) edited.maximum = numericValue(maximum.text)
        } else if (vector) {
            edited.default = [numericValue(x_default.text), numericValue(y_default.text), numericValue(z_default.text)]
            if (unit.text.length) edited.unit = unit.text
        } else if (stringType) {
            edited.default = string_default.text
            const existingChoices = original.choices
            if (Array.isArray(existingChoices) && existingChoices.length &&
                choices.text === existingChoices.join("\n")) {
                edited.choices = existingChoices
            } else if (choices.text.length) {
                edited.choices = choices.text.split("\n")
            }
        }

        if (numeric || vector) {
            if (step.text.trim().length) edited.step = numericValue(step.text)
            if (decimals.text.trim().length) edited.decimals = numericValue(decimals.text)
        }
        return edited
    }

    function definitionError() {
        const error = module.parameter_error(JSON.stringify(definition))
        if (error.length) return error
        if (parameters.some((entry, index) =>
                index !== parameterIndex && String(entry.id ?? "").trim() === definition.id)) {
            return qsTr("Duplicate parameter ID: %1").arg(definition.id)
        }
        return ""
    }

    function saveDefinition() {
        attemptedSave = true
        if (error.length) return
        updated(parameterIndex, definition)
        accept()
    }

    onOpened: identifier.focusInput()

    component Field: STFormRow {
        id: field
        property alias text: input.text
        property alias placeholderText: input.placeholderText

        function focusInput() { input.forceActiveFocus() }

        STTextField {
            id: input
            Layout.fillWidth: true
            Accessible.name: field.label
        }
    }

    contentItem: STScrollView {
        id: scroll
        clip: true
        contentWidth: availableWidth
        implicitHeight: form.implicitHeight + 2

        ColumnLayout {
            id: form
            width: Math.max(0, scroll.availableWidth - 12)
            spacing: 8

            STFormRow {
                label: qsTr("Type")

                STComboBox {
                    id: type_field
                    Layout.fillWidth: true
                    Accessible.name: qsTr("Type")
                    textRole: "label"
                    valueRole: "value"
                    model: [
                        { label: qsTr("Integer"), value: "integer" },
                        { label: qsTr("Real"), value: "real" },
                        { label: qsTr("String"), value: "string" },
                        { label: qsTr("3D Vector"), value: "vec3" },
                        { label: qsTr("Position"), value: "position" }
                    ]
                }
            }

            Field {
                id: identifier
                label: qsTr("Parameter ID")
                placeholderText: qsTr("JavaScript identifier")
            }

            Field {
                id: display_name
                label: qsTr("Display Name")
                placeholderText: qsTr("Optional")
            }

            Field {
                id: description
                label: qsTr("Description")
                placeholderText: qsTr("Optional")
            }

            Field {
                id: number_default
                visible: root.numeric
                label: qsTr("Default Value")
            }

            Field {
                id: string_default
                visible: root.stringType
                label: qsTr("Default Value")
            }

            RowLayout {
                visible: root.vector
                Layout.fillWidth: true

                Field { id: x_default; label: qsTr("Default X") }
                Field { id: y_default; label: qsTr("Default Y") }
                Field { id: z_default; label: qsTr("Default Z") }
            }

            RowLayout {
                visible: root.numeric
                Layout.fillWidth: true

                Field { id: minimum; label: qsTr("Minimum"); placeholderText: qsTr("Optional") }
                Field { id: maximum; label: qsTr("Maximum"); placeholderText: qsTr("Optional") }
            }

            RowLayout {
                visible: root.numeric || root.vector
                Layout.fillWidth: true

                Field { id: step; label: qsTr("Step"); placeholderText: qsTr("Optional") }
                Field { id: decimals; label: qsTr("Decimal Places"); placeholderText: qsTr("Optional") }
            }

            Field {
                id: unit
                visible: root.vector
                label: qsTr("Unit")
                placeholderText: qsTr("Optional")
            }

            STFormRow {
                visible: root.stringType
                label: qsTr("Choices (one per line)")

                STScrollView {
                    id: choices_scroll
                    Layout.fillWidth: true
                    Layout.preferredHeight: 90
                    clip: true
                    contentWidth: availableWidth

                    TextArea {
                        id: choices
                        width: choices_scroll.availableWidth
                        Accessible.name: qsTr("Choices")
                        placeholderText: qsTr("Optional")
                        textFormat: TextEdit.PlainText
                        wrapMode: TextEdit.Wrap
                        selectByMouse: true
                    }
                }
            }
        }
    }

    footer: ColumnLayout {
        Label {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            visible: text.length > 0
            wrapMode: Text.Wrap
            text: root.error
        }

        STDialogButtonBox {
            Layout.fillWidth: true

            STButton {
                text: qsTr("Cancel")
                onClicked: root.reject()
            }

            STButton {
                text: root.parameterIndex < 0 ? qsTr("Add") : qsTr("Save")
                onClicked: root.saveDefinition()
            }
        }
    }
}
