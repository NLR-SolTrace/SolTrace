import QtQuick
import QtQuick.Templates as T

T.AbstractButton {
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true

    Accessible.role: Accessible.Button
    Accessible.name: text

    Keys.onReturnPressed: event => {
        if (!event.isAutoRepeat) click()
    }
    Keys.onEnterPressed: event => {
        if (!event.isAutoRepeat) click()
    }
}
