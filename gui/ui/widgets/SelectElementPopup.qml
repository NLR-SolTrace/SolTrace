SelectItemPopup {
    signal selectedElement(db_entity element)

    source_model: AppData.layout.all_elements_model
    onSelectedEntity: (entity) => selectedElement(entity)
}
