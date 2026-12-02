#include "data/entity.h"

#include <QCoreApplication>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QStandardItemModel>
#include <QVariantMap>
#include <QtQml/qqml.h>

#include <gtest/gtest.h>

#include <memory>

namespace {

TEST(SelectItemPopup, SupportsUnloadedAndRepeatedlyClearedSource) {
    using SolTrace::GUI::Data::Entity;
    qmlRegisterTypesAndRevisions<Entity>("SolTrace", 1);

    const auto ui_path = QStringLiteral(SOLTRACE_REPO_ROOT "/gui/ui/");
    const auto register_type = [&](char const* name, char const* path) {
        qmlRegisterType(QUrl::fromLocalFile(ui_path + QString::fromUtf8(path)),
                        "SolTrace", 1, 0, name);
    };
    register_type("STPopup", "controls/STPopup.qml");
    register_type("STSearchField", "controls/STSearchField.qml");
    register_type("STTextField", "controls/STTextField.qml");
    register_type("WellRectangle", "controls/containers/WellRectangle.qml");
    register_type("STItemDelegate", "controls/STItemDelegate.qml");
    register_type("STScrollBar", "controls/STScrollBar.qml");
    register_type("STButton", "controls/STButton.qml");

    QQmlEngine engine;
    engine.rootContext()->setContextProperty(
        QStringLiteral("App"),
        QVariantMap {
            { QStringLiteral("theme"),
              QVariantMap { { QStringLiteral("glassColor"),
                              QStringLiteral("transparent") } } },
        });

    QQmlComponent component(
        &engine,
        QUrl::fromLocalFile(ui_path + "widgets/SelectItemPopup.qml"));
    ASSERT_TRUE(component.isReady()) << component.errorString().toStdString();
    std::unique_ptr<QObject> popup(component.create());
    ASSERT_NE(popup, nullptr) << component.errorString().toStdString();

    QObject* list = nullptr;
    for (auto* child : popup->findChildren<QObject*>()) {
        if (child->inherits("QQuickListView")) {
            list = child;
            break;
        }
    }
    ASSERT_NE(list, nullptr);
    EXPECT_EQ(list->property("count").toInt(), 0);

    QStandardItemModel source(2, 1);
    constexpr int name_role   = Qt::UserRole + 1;
    constexpr int entity_role = Qt::UserRole + 2;
    source.setItemRoleNames({ { name_role, "name" }, { entity_role, "entity" } });
    for (int row = 0; row < source.rowCount(); ++row) {
        source.setData(
            source.index(row, 0),
            row == 0 ? QStringLiteral("First") : QStringLiteral("Second"),
            name_role);
        source.setData(
            source.index(row, 0),
            QVariant::fromValue(Entity(static_cast<entt::entity>(row))),
            entity_role);
    }
    for (int iteration = 0; iteration < 2; ++iteration) {
        ASSERT_TRUE(popup->setProperty(
            "source_model", QVariant::fromValue(static_cast<QObject*>(&source))));
        QCoreApplication::processEvents();
        EXPECT_EQ(list->property("count").toInt(), 2);

        ASSERT_TRUE(popup->setProperty(
            "source_model", QVariant::fromValue<QObject*>(nullptr)));
        QCoreApplication::processEvents();
        EXPECT_EQ(list->property("count").toInt(), 0);
    }
}

} // namespace
