#include "scene_models/entity_name_model.h"

#include "data/components.h"

#include <QQmlEngine>

namespace SolTrace::GUI::Data {

EntityListFilter::EntityListFilter(QObject* parent)
    : QSortFilterProxyModel(parent) {
    connect(this,
            &EntityListFilter::name_filter_changed,
            this,
            &EntityListFilter::invalidate);
    connect(this,
            &EntityListFilter::excluded_entities_changed,
            this,
            &EntityListFilter::invalidate);
}

void EntityListFilter::set_accept_entity(QJSValue const& callback) {
    if (m_accept_entity.strictlyEquals(callback)) return;
    m_accept_entity = callback;
    invalidate();
    emit accept_entity_changed();
}

int EntityListFilter::proxy_row(int source_row) const {
    if (!sourceModel()) return -1;
    return mapFromSource(sourceModel()->index(source_row, 0)).row();
}

bool EntityListFilter::filterAcceptsRow(int source_row,
                                        QModelIndex const& source_parent) const {
    auto const* model = sourceModel();
    if (!model) return false;

    auto const index = model->index(source_row, 0, source_parent);
    if (!m_name_filter.isEmpty() &&
        !index.data(ROLE_FOR_MEMBER(EntityNamePair, name)).toString()
             .contains(m_name_filter, Qt::CaseInsensitive)) {
        return false;
    }

    if (m_excluded_entities.isEmpty() && !m_accept_entity.isCallable()) return true;

    auto const entity =
        index.data(ROLE_FOR_MEMBER(EntityNamePair, entity)).value<Entity>();
    if (m_excluded_entities.contains(entity)) return false;
    if (!m_accept_entity.isCallable()) return true;

    auto* engine = qmlEngine(this);
    if (!engine) return false;
    auto const accepted = m_accept_entity.call({ engine->toScriptValue(entity) });
    return accepted.isBool() && accepted.toBool();
}

void NameModel::recompute(SolTrace::GUI::Data::Entity e) {
    if (!m_host or !e.is_valid() or !m_host->valid(e)) return;

    set_name(m_host->name_of(e));
}

NameModel::NameModel(QObject* parent) : QObject(parent) { }

void NameModel::reset(Database* database) {
    if (m_host) {
        QObject::disconnect(m_host->identity.self(), nullptr, this, nullptr);
    }

    m_host = database;

    if (!m_host) return;

    connect(m_host->identity.self(),
            &ComponentAPIBase::changed,
            this,
            &NameModel::recompute);
}

void NameModel::update_name(QString name) {
    if (!m_host or !m_node.is_valid() or !m_host->valid(m_node)) return;

    if (m_host->name_of(m_node) != m_name) {
        m_host->identity.patch(
            m_node, [&](IdentityComponent& ident) { ident.name = m_name; });
    }
}

EntityNamePair
EntityNamePair::record_for_entity(Database&                   db,
                                  SolTrace::GUI::Data::Entity entity) {
    return EntityNamePair {
        .name         = db.name_of(entity),
        .entity       = entity,
        .has_children = !db.children_of(entity).empty(),
    };
}

} // namespace SolTrace::GUI::Data
