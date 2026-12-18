import QtQuick

import SolTrace

InlineListEditor {
    id: root

    property var source_model: null
    property string filterText

    onFilterTextChanged: clearSelection()

    function selectSourceIndex(sourceIndex) {
        const filteredIndex = filtered_model.proxy_row(sourceIndex)
        if (filteredIndex < 0) {
            clearSelection()
            return
        }
        currentIndex = filteredIndex
        editing = true
    }

    model: EntityListFilter {
        id: filtered_model
        sourceModel: root.source_model
        name_filter: root.filterText
    }
}
