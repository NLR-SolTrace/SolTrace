#include "schema_builder.h"
#include "scripting/script_db_interface.h"
#include "scripting/script.h"

#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QMetaMethod>
#include <QMetaObject>
#include <QRegularExpression>
#include <QStringList>
#include <QSet>

#include <algorithm>

namespace SolTrace::GUI::Scripting {

struct FunctionExport {
    QString name;
    QString desc;
};

static QString load_export_docs() {
    QFile file(QStringLiteral(":/docs/script/db_schema.md"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Unable to load script schema docs from resource"
                    << file.fileName() << file.errorString();
        return { };
    }

    return QString::fromUtf8(file.readAll());
}

static QString load_app_api_docs() {
    QFile file(QStringLiteral(":/docs/script/app_schema.md"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Unable to load app script schema docs from resource"
                    << file.fileName() << file.errorString();
        return { };
    }

    return QString::fromUtf8(file.readAll()).trimmed();
}

static QString load_reference_api_docs() {
    QFile file(QStringLiteral(":/docs/script/refs_schema.md"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Unable to load script reference docs from resource"
                    << file.fileName() << file.errorString();
        return { };
    }

    return QString::fromUtf8(file.readAll()).trimmed();
}

static QVector<FunctionExport> parse_exports(QString const& docs) {
    QVector<FunctionExport> ret;
    auto                    lines = docs.split('\n');
    int                     pos   = 0;

    while (pos < lines.size()) {
        while (pos < lines.size() && lines[pos].trimmed() != "---") {
            ++pos;
        }
        if (pos >= lines.size()) break;
        ++pos;

        while (pos < lines.size() && lines[pos].trimmed().isEmpty()) {
            ++pos;
        }
        if (pos >= lines.size()) break;

        auto name = lines[pos].trimmed();
        ++pos;

        QStringList body_lines;
        while (pos < lines.size() && lines[pos].trimmed() != "---") {
            body_lines << lines[pos].trimmed();
            ++pos;
        }

        ret.push_back(FunctionExport {
            name,
            body_lines.join('\n').trimmed(),
        });
    }

    return ret;
}

struct FunctionRecord {
    QString                          name;
    QString                          desc;
    QVector<QPair<QString, QString>> args;
    QString                          return_type;

    QJsonObject to_object() const {
        QJsonObject ret;
        ret[QStringLiteral("name")]        = name;
        ret[QStringLiteral("description")] = desc;

        if (args.size()) {
            QJsonArray jargs;

            for (auto const& p : args) {
                jargs.push_back(QJsonObject {
                    { "name", p.first },
                    { "type", p.second },
                });
            }

            ret[QStringLiteral("args")] = jargs;
        }

        if (return_type.size()) {
            ret[QStringLiteral("returns")] = return_type;
        }

        return ret;
    }
};

static QString clean_type(QString s) {
    s.replace("void", "");
    s.replace("SolTrace::GUI::Data::", "");
    s.replace("QVector<Entity>", "[Entity]");
    s.replace("QList<", "[");
    s.replace(">", "]");
    return s;
}

static void append_methods(QJsonArray& methods, const QMetaObject& meta,
                           QHash<QString, QString> const& descriptions) {
    QSet<QString> seen;
    for (int i = meta.methodCount() - 1; i >= meta.methodOffset(); --i) {
        auto method = meta.method(i);
        if (method.methodType() != QMetaMethod::Slot || (method.attributes() & QMetaMethod::Cloned)) continue;
        const QString name = QString::fromLatin1(method.name());
        if (!descriptions.contains(name) || seen.contains(name)) continue;
        seen.insert(name);
        FunctionRecord record;
        record.name = name;
        record.desc = descriptions.value(name);
        for (int p = 0; p < method.parameterCount(); ++p) {
            record.args.emplace_back(QString::fromLatin1(method.parameterNames()[p]),
                                     clean_type(QString::fromLatin1(method.parameterTypeName(p))));
        }
        record.return_type = clean_type(method.typeName());
        methods.append(record.to_object());
    }
}

QJsonObject SchemaBuilder::build(ScriptDBInterface* iface, QString task) {

    QJsonArray all_methods;

    QHash<QString, QMetaMethod> method_lookup;

    auto meta_obj = iface->metaObject();

    for (int i = 0; i < meta_obj->methodCount(); i++) {
        auto meta_func                  = meta_obj->method(i);
        method_lookup[meta_func.name()] = meta_func;
    }

    auto exports = parse_exports(load_export_docs());

    for (auto const& exp : exports) {
        auto name = exp.name;
        auto desc = exp.desc;
        if (!method_lookup.contains(name)) {
            qCritical() << "Missing script function" << name << "for schema";
        }

        auto const& info = method_lookup.value(name);

        FunctionRecord record;

        record.name = name;
        record.desc = desc;

        auto pnames = info.parameterNames();
        auto ptypes = info.parameterTypes();

        for (int i = 0; i < std::min(pnames.size(), ptypes.size()); ++i) {
            record.args.emplace_back(clean_type(pnames[i]),
                                     clean_type(ptypes[i]));
        }

        record.return_type = clean_type(info.typeName());

        all_methods.push_back(record.to_object());
    }

    auto sim_methods = QJsonArray {
        FunctionRecord {
            .name = QStringLiteral("start"),
            .desc = QStringLiteral(
                "Start a simulation using the current scene and current runner "
                "settings, patched by an optional config object."),
            .args = { { QStringLiteral("config"), QStringLiteral("object") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
    };

    auto scenes_methods = QJsonArray {
        FunctionRecord {
            .name = QStringLiteral("set_current_index"),
            .desc = QStringLiteral("Select an open scene by zero-based index."),
            .args = { { QStringLiteral("index"), QStringLiteral("int") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("set_current_name"),
            .desc = QStringLiteral(
                "Select the first open scene with the given display name."),
            .args = { { QStringLiteral("name"), QStringLiteral("string") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("new_blank"),
            .desc = QStringLiteral("Create a new blank scene and select it."),
            .args = { { QStringLiteral("name"), QStringLiteral("string") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("new_from_file"),
            .desc = QStringLiteral(
                "Load a scene file relative to the script working directory."),
            .args        = { { QStringLiteral("relative_path"),
                               QStringLiteral("string") },
                             { QStringLiteral("name_override"),
                               QStringLiteral("string") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("export_json"),
            .desc = QStringLiteral(
                "Export the current scene to JSON relative to the script "
                "working directory."),
            .args        = { { QStringLiteral("relative_path"),
                               QStringLiteral("string") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
    };

    append_methods(sim_methods, ScriptSimulationInterface::staticMetaObject, {
        {"list_runners", "List available simulation runners."},
        {"status", "Read current simulation progress and selected result ID."},
        {"list_results", "List completed simulation results and their IDs."},
        {"select_result", "Select a completed simulation result by ID."},
        {"cancel", "Cancel the running simulation."},
    });
    append_methods(scenes_methods, ScriptSceneInterface::staticMetaObject, {
        {"list", "List open scenes and the current selection."},
    });
    QJsonArray flux_methods;
    append_methods(flux_methods, ScriptFluxInterface::staticMetaObject, {
        {"generate", "Start a flux map for an element of the selected result; returns a map ID."},
        {"list_elements", "Query element IDs and hit counts in the selected immutable result scene."},
        {"list", "List completed and pending maps of the selected result."},
        {"get_stats", "Get map status and flux statistics by map ID."},
        {"export_map", "Export a completed map as PNG relative to the working directory."},
        {"rename_map", "Rename a completed map by ID; an empty name restores the default label."},
        {"delete_map", "Delete a completed map by ID."},
    });

    auto const refs_methods = QJsonArray {
        FunctionRecord {
            .name = QStringLiteral("scope"),
            .desc = QStringLiteral(
                "Open a shared, database-scoped reference namespace."),
            .args = { { QStringLiteral("name"), QStringLiteral("string") } },
            .return_type = QStringLiteral("ReferenceScope"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("scopes"),
            .desc = QStringLiteral(
                "Return namespaces that currently contain references."),
            .return_type = QStringLiteral("[string]"),
        }
            .to_object(),
    };

    auto const reference_scope_methods = QJsonArray {
        FunctionRecord {
            .name = QStringLiteral("single"),
            .desc = QStringLiteral("Open a named one-entity reference."),
            .args = { { QStringLiteral("name"), QStringLiteral("string") } },
            .return_type = QStringLiteral("SingleReference"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("group"),
            .desc = QStringLiteral("Open a named multi-entity reference."),
            .args = { { QStringLiteral("name"), QStringLiteral("string") } },
            .return_type = QStringLiteral("ReferenceGroup"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("single_names"),
            .desc = QStringLiteral(
                "Return populated single-reference names in the scope."),
            .return_type = QStringLiteral("[string]"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("group_names"),
            .desc = QStringLiteral(
                "Return populated group-reference names in the scope."),
            .return_type = QStringLiteral("[string]"),
        }
            .to_object(),
    };

    auto const single_reference_methods = QJsonArray {
        FunctionRecord {
            .name = QStringLiteral("get"),
            .desc = QStringLiteral(
                "Return the referenced entity, or an invalid entity when "
                "unset."),
            .return_type = QStringLiteral("Entity"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("set"),
            .desc = QStringLiteral(
                "Replace the reference without deleting the previous "
                "entity."),
            .args = { { QStringLiteral("entity"), QStringLiteral("Entity") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("clear"),
            .desc = QStringLiteral(
                "Remove the reference without deleting its entity."),
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
    };

    auto const reference_group_methods = QJsonArray {
        FunctionRecord {
            .name = QStringLiteral("entities"),
            .desc = QStringLiteral("Return all valid entities in the group."),
            .return_type = QStringLiteral("[Entity]"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("add"),
            .desc = QStringLiteral("Add an entity idempotently."),
            .args = { { QStringLiteral("entity"), QStringLiteral("Entity") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("remove"),
            .desc = QStringLiteral(
                "Remove an entity reference without deleting the entity."),
            .args = { { QStringLiteral("entity"), QStringLiteral("Entity") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("contains"),
            .desc = QStringLiteral("Test whether an entity is in the group."),
            .args = { { QStringLiteral("entity"), QStringLiteral("Entity") } },
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
        FunctionRecord {
            .name = QStringLiteral("clear"),
            .desc = QStringLiteral(
                "Empty the group without deleting its entities."),
            .return_type = QStringLiteral("bool"),
        }
            .to_object(),
    };

    return QJsonObject {
        { QStringLiteral("app"), QStringLiteral("SolTrace") },
        { QStringLiteral("runtime"),
          QJsonObject {
              { QStringLiteral("language"), QStringLiteral("javascript") },
              { QStringLiteral("global_objects"),
                QJsonArray() << "db" << "refs" << "sim" << "scenes" << "flux" },
          } },

        {
            QStringLiteral("api"),
            QJsonObject {
                { QStringLiteral("db"), all_methods },
                { QStringLiteral("refs"), refs_methods },
                { QStringLiteral("ReferenceScope"), reference_scope_methods },
                { QStringLiteral("SingleReference"), single_reference_methods },
                { QStringLiteral("ReferenceGroup"), reference_group_methods },
                { QStringLiteral("sim"), sim_methods },
                { QStringLiteral("flux"), flux_methods },
                { QStringLiteral("scenes"), scenes_methods },
            },
        },

        { QStringLiteral("task"), task },
    };
}

QString SchemaBuilder::build_markdown(ScriptDBInterface* iface, QString task) {

    auto schema = build(iface, task);

    QStringList lines;
    lines << QStringLiteral("# SolTrace Script API") << QString { }
          << QStringLiteral("Runtime: JavaScript")
          << QStringLiteral("Global objects: db, refs, sim, scenes, flux");

    if (!task.isEmpty()) {
        lines << QString { } << QStringLiteral("Task: %1").arg(task);
    }

    auto methods = schema[QStringLiteral("api")]
                       .toObject()[QStringLiteral("db")]
                       .toArray();

    for (auto const& value : methods) {
        auto method = value.toObject();

        QStringList args;
        for (auto const& arg_value : method[QStringLiteral("args")].toArray()) {
            auto arg  = arg_value.toObject();
            auto name = arg[QStringLiteral("name")].toString();
            auto type = arg[QStringLiteral("type")].toString();

            args << (type.isEmpty() ? name
                                    : QStringLiteral("%1: %2").arg(name, type));
        }

        auto returns = method[QStringLiteral("returns")].toString();
        auto suffix = returns.isEmpty() ? QString { }
                                        : QStringLiteral(" -> %1").arg(returns);

        lines << QString { }
              << QStringLiteral("## db.%1(%2)%3")
                     .arg(method[QStringLiteral("name")].toString(),
                          args.join(QStringLiteral(", ")),
                          suffix)
              << QString { }
              << method[QStringLiteral("description")].toString();
    }

    auto reference_docs = load_reference_api_docs();
    if (!reference_docs.isEmpty()) { lines << QString { } << reference_docs; }

    auto app_docs = load_app_api_docs();
    if (!app_docs.isEmpty()) { lines << QString { } << app_docs; }

    return lines.join('\n').trimmed();
}

static void collect_reference_details(QHash<QString, QString>& details,
                                      QString const& docs) {
    static const QRegularExpression heading(
        QStringLiteral(R"(^## ([\w.]+)\([^\n]*\)[^\S\n]*$)"),
        QRegularExpression::MultilineOption);
    auto sections = heading.globalMatch(docs);
    if (!sections.hasNext()) return;

    auto current = sections.next();
    while (true) {
        const auto next = sections.hasNext() ? sections.next()
                                            : QRegularExpressionMatch();
        const auto end = next.hasMatch() ? next.capturedStart() : docs.size();
        details.insert(current.captured(1),
                       docs.mid(current.capturedEnd(), end - current.capturedEnd())
                           .trimmed());
        if (!next.hasMatch()) break;
        current = next;
    }
}

QVariantList SchemaBuilder::build_reference(ScriptDBInterface* iface) {
    QHash<QString, QString> details;
    collect_reference_details(details, load_app_api_docs());
    collect_reference_details(details, load_reference_api_docs());

    const auto api = build(iface, {}).value(QStringLiteral("api")).toObject();
    const auto objects = { "db", "sim", "scenes", "flux", "refs", "ReferenceScope",
                           "SingleReference", "ReferenceGroup" };
    QHash<QString, QStringList> db_signatures;
    const auto* meta_object = iface->metaObject();
    for (int i = meta_object->methodOffset(); i < meta_object->methodCount(); ++i) {
        const auto method = meta_object->method(i);
        const auto name = QString::fromLatin1(method.name());
        const auto parameter_names = method.parameterNames();
        QStringList parameters;
        for (int argument = 0; argument < method.parameterCount(); ++argument) {
            parameters.append(QStringLiteral("%1: %2").arg(
                QString::fromLatin1(parameter_names.value(argument)),
                clean_type(QString::fromLatin1(method.parameterTypeName(argument)))));
        }
        auto& signatures = db_signatures[name];
        const auto signature = QStringLiteral("db.%1(%2)").arg(
            name, parameters.join(QStringLiteral(", ")));
        if (!signatures.contains(signature)) signatures.append(signature);
    }

    QVariantList entries;

    for (const auto* object : objects) {
        const auto object_name = QString::fromLatin1(object);
        const auto methods = api.value(object_name).toArray();
        for (auto const& value : methods) {
            const auto method = value.toObject();
            const auto description =
                method.value(QStringLiteral("description")).toString();
            const auto name = method.value(QStringLiteral("name")).toString();
            const auto qualified_name = object_name + QLatin1Char('.') + name;
            QStringList parameters;
            for (auto const& parameter :
                 method.value(QStringLiteral("args")).toArray()) {
                const auto argument = parameter.toObject();
                parameters.append(QStringLiteral("%1: %2").arg(
                    argument.value(QStringLiteral("name")).toString(),
                    argument.value(QStringLiteral("type")).toString()));
            }
            const auto signature = QStringLiteral("%1(%2)").arg(
                qualified_name, parameters.join(QStringLiteral(", ")));
            const auto signatures = object_name == QStringLiteral("db")
                                        ? db_signatures.value(name, { signature })
                                        : QStringList { signature };
            auto entry = method.toVariantMap();
            entry.insert(QStringLiteral("qualifiedName"), qualified_name);
            entry.insert(QStringLiteral("category"),
                         object_name.front().isUpper() ? QStringLiteral("refs") : object_name);
            entry.insert(QStringLiteral("signatures"), signatures);
            entry.insert(QStringLiteral("summary"), description.section(QLatin1Char('\n'), 0, 0));
            entry.insert(QStringLiteral("details"), details.value(qualified_name, description));
            entries.append(entry);
        }
    }
    return entries;
}

} // namespace SolTrace::GUI::Scripting
