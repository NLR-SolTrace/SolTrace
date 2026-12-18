#include "api_rpc.h"

#include "modules/database_module.h"
#include "modules/flux_module.h"
#include "modules/simulation_module.h"
#include "scripting/script.h"

#include <QCoreApplication>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMetaMethod>
#include <QUuid>

#ifndef Q_OS_WASM
#    include <QLocalSocket>
#endif

#include <QMap>
#include <climits>
#include <cmath>

namespace SolTrace::GUI::Scripting {
namespace {

using Data::Entity;

QJsonObject failure(QJsonValue id, int code, QString message) {
    return { { "jsonrpc", "2.0" },
             { "id", id.isUndefined() ? QJsonValue(QJsonValue::Null) : id },
             { "error",
               QJsonObject { { "code", code }, { "message", message } } } };
}

QJsonObject success(QJsonValue id, QJsonValue result) {
    return { { "jsonrpc", "2.0" }, { "id", id }, { "result", result } };
}

bool is_read_only(QString const& method) {
    if (method.startsWith("db.")) {
        const auto name = method.mid(3);
        return name.startsWith("get_") || name.startsWith("vec3") ||
               name.startsWith("quat") || name == "valid" ||
               name == "find_tag" || name == "can_set_parent" ||
               name == "entity_id" || name == "entity_from_id";
    }
    return method == "sim.status" || method == "sim.list_runners" ||
           method == "sim.list_results" || method == "scenes.list" ||
           method == "flux.list" || method == "flux.list_elements" ||
           method == "flux.get_stats" || method == "script.last_run" ||
           method == "api.reference" || method == "api.list" ||
           method == "api.info";
}

QJsonObject type_schema(QMetaType type) {
    if (type == QMetaType::fromType<Entity>())
        return { { "type", QJsonArray { "integer", "null" } },
                 { "minimum", 0 },
                 { "maximum", static_cast<qint64>(UINT32_MAX) },
                 { "description",
                   "Numeric entity handle scoped to the selected scene or "
                   "result" } };
    switch (type.id()) {
    case QMetaType::Int: return { { "type", "integer" } };
    case QMetaType::Double: return { { "type", "number" } };
    case QMetaType::Bool: return { { "type", "boolean" } };
    case QMetaType::QString: return { { "type", "string" } };
    case QMetaType::QJsonObject: return { { "type", "object" } };
    case QMetaType::QJsonArray: return { { "type", "array" } };
    default: return { };
    }
}

QVariant convert(QJsonValue value, QMetaType type) {
    if (type == QMetaType::fromType<Entity>()) {
        if (value.isNull()) return QVariant::fromValue(Entity { });
        const double n = value.toDouble(-1);
        if (n >= 0 && n <= UINT32_MAX && std::trunc(n) == n)
            return QVariant::fromValue(
                Entity { static_cast<entt::entity>(static_cast<uint32_t>(n)) });
        return { };
    }
    switch (type.id()) {
    case QMetaType::Int: {
        const double n = value.toDouble(NAN);
        if (std::isfinite(n) && n >= INT_MIN && n <= INT_MAX &&
            std::trunc(n) == n)
            return QVariant(static_cast<int>(n));
        break;
    }
    case QMetaType::Double:
        if (value.isDouble()) return QVariant(value.toDouble());
        break;
    case QMetaType::Bool:
        if (value.isBool()) return QVariant(value.toBool());
        break;
    case QMetaType::QString:
        if (value.isString()) return QVariant(value.toString());
        break;
    case QMetaType::QJsonObject:
        if (value.isObject()) return QVariant::fromValue(value.toObject());
        break;
    case QMetaType::QJsonArray:
        if (value.isArray()) return QVariant::fromValue(value.toArray());
        break;
    case QMetaType::QJsonValue: return QVariant::fromValue(value);
    }
    return { };
}

QJsonValue serialize(QVariant value) {
    if (!value.isValid()) return QJsonValue::Null;
    if (value.metaType() == QMetaType::fromType<Entity>()) {
        const auto entity = value.value<Entity>();
        return entity.is_valid() ? QJsonValue(static_cast<qint64>(
                                       entt::to_integral(entity.value)))
                                 : QJsonValue(QJsonValue::Null);
    }
    if (value.metaType() == QMetaType::fromType<QVector<Entity>>()) {
        QJsonArray array;
        for (auto entity : value.value<QVector<Entity>>())
            array.append(serialize(QVariant::fromValue(entity)));
        return array;
    }
    if (value.metaType() == QMetaType::fromType<QJsonValue>())
        return value.value<QJsonValue>();
    if (value.metaType() == QMetaType::fromType<QJsonObject>())
        return value.value<QJsonObject>();
    if (value.metaType() == QMetaType::fromType<QJsonArray>())
        return value.value<QJsonArray>();
    return QJsonValue::fromVariant(value);
}

QList<QMetaMethod> slots_for(QObject* object, QString name = { }) {
    QList<QMetaMethod> methods;
    const auto*        meta = object->metaObject();
    for (int i = meta->methodOffset(); i < meta->methodCount(); ++i) {
        const auto method = meta->method(i);
        if (method.methodType() == QMetaMethod::Slot &&
            method.access() == QMetaMethod::Public &&
            (name.isEmpty() || method.name() == name.toLatin1()))
            methods.append(method);
    }
    return methods;
}

QJsonObject input_schema(QList<QMetaMethod> const& methods) {
    QJsonObject union_properties;
    QJsonArray  alternatives;
    QJsonArray  common_required;
    bool        first = true;
    for (const auto& method : methods) {
        QJsonObject properties;
        QJsonArray  required;
        for (int p = 0; p < method.parameterCount(); ++p) {
            const auto name   = QString::fromLatin1(method.parameterNames()[p]);
            auto       schema = type_schema(method.parameterMetaType(p));
            properties.insert(name, schema);
            union_properties.insert(name, schema);
            required.append(name);
        }
        alternatives.append(QJsonObject { { "type", "object" },
                                          { "properties", properties },
                                          { "required", required },
                                          { "additionalProperties", false } });
        if (first) common_required = required;
        else {
            QJsonArray intersection;
            for (auto key : common_required)
                if (required.contains(key)) intersection.append(key);
            common_required = intersection;
        }
        first = false;
    }
    QJsonObject schema { { "type", "object" },
                         { "properties", union_properties },
                         { "required", common_required },
                         { "additionalProperties", false } };
    if (alternatives.size() > 1) schema.insert("anyOf", alternatives);
    return schema;
}

QJsonObject
invoke(QObject* object, QString method_name, QJsonValue params, QJsonValue id) {
    const auto methods = slots_for(object, method_name);
    if (methods.isEmpty()) return failure(id, -32601, "Unknown API method");
    for (const auto& method : methods) {
        const auto count = method.parameterCount();
        if (count > 10) continue;
        const auto object_params = params.toObject();
        const auto array_params  = params.toArray();
        if ((params.isArray() ? array_params.size() : object_params.size()) !=
            count)
            continue;
        QList<QVariant> values;
        for (int i = 0; i < count; ++i) {
            const auto parameter =
                QString::fromLatin1(method.parameterNames()[i]);
            const auto value = params.isArray()
                                   ? array_params.at(i)
                                   : object_params.value(parameter);
            if (value.isUndefined()) break;
            auto converted = convert(value, method.parameterMetaType(i));
            if (!converted.isValid()) break;
            values.append(std::move(converted));
        }
        if (values.size() != count) continue;
        QGenericArgument args[10];
        QByteArray       type_names[10];
        for (int i = 0; i < count; ++i) {
            type_names[i] = method.parameterTypeName(i);
            args[i]       = QGenericArgument(type_names[i].constData(),
                                             values[i].constData());
        }
        QVariant               returned;
        QGenericReturnArgument result;
        if (method.returnMetaType().id() != QMetaType::Void) {
            returned = QVariant(method.returnMetaType());
            result = QGenericReturnArgument(method.typeName(), returned.data());
        }
        if (!method.invoke(object,
                           Qt::DirectConnection,
                           result,
                           args[0],
                           args[1],
                           args[2],
                           args[3],
                           args[4],
                           args[5],
                           args[6],
                           args[7],
                           args[8],
                           args[9]))
            return failure(id, -32603, "API invocation failed");
        return success(id, serialize(returned));
    }
    return failure(id, -32602, "Arguments do not match an API signature");
}

} // namespace

ApiRpcServer::ApiRpcServer(Script* script)
    : QObject(script),
      m_script(script)
#ifndef Q_OS_WASM
      ,
      m_directory(QDir::tempPath() + "/soltrace-api-XXXXXX")
#endif
{
#ifndef Q_OS_WASM
    connect(&m_server,
            &QLocalServer::newConnection,
            this,
            &ApiRpcServer::accept_connections);
#endif
}

QString ApiRpcServer::start(bool writable) {
#ifdef Q_OS_WASM
    return { };
#else
    stop();
    m_writable = writable;
    m_token    = QUuid::createUuid().toString(QUuid::WithoutBraces) +
                 QUuid::createUuid().toString(QUuid::WithoutBraces);

    // Windows and unix-en do things differently here...

#    ifdef Q_OS_WIN
    const QString endpoint =
        "soltrace-" + QUuid::createUuid().toString(QUuid::WithoutBraces);
#    else
    if (!m_directory.isValid()) return { };
    const QString endpoint = m_directory.path() + "/rpc";
#    endif

    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!m_server.listen(endpoint)) return { };
    return QString::fromUtf8(
        QJsonDocument(QJsonObject { { "endpoint", m_server.fullServerName() },
                                    { "token", m_token },
                                    { "writable", writable },
                                    { "api_version", 1 } })
            .toJson(QJsonDocument::Compact));
#endif
}

void ApiRpcServer::stop() {
#ifndef Q_OS_WASM
    m_server.close();
    for (auto* socket : m_server.findChildren<QLocalSocket*>()) {
        socket->abort();
        socket->deleteLater();
    }
#endif
    m_token.clear();
}

#ifndef Q_OS_WASM
void ApiRpcServer::accept_connections() {
    while (auto* socket = m_server.nextPendingConnection()) {
        connect(
            socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
            constexpr qint64 max_size = 8 * 1024 * 1024;
            const auto handle = [this, socket](QJsonValue value) -> QJsonValue {
                const auto request = value.toObject();
                const auto id      = request.value("id");
                if (!value.isObject() || request.value("jsonrpc") != "2.0" ||
                    !request.value("method").isString() ||
                    (!id.isUndefined() && !id.isString() && !id.isDouble() &&
                     !id.isNull()))
                    return failure(
                        QJsonValue::Null, -32600, "Invalid JSON-RPC request");
                QJsonObject response;
                if (request.value("method") == "rpc.authenticate") {
                    const bool authenticated =
                        !m_token.isEmpty() && request.value("params")
                                                      .toObject()
                                                      .value("token")
                                                      .toString() == m_token;
                    socket->setProperty("authenticated", authenticated);
                    response =
                        authenticated
                            ? success(id, true)
                            : failure(id, -32001, "Authentication failed");
                } else if (!socket->property("authenticated").toBool()) {
                    response = failure(id, -32001, "Authenticate first");
                } else {
                    response = execute(m_script, request, m_writable);
                }
                return id.isUndefined() ? QJsonValue() : QJsonValue(response);
            };

            while (socket->canReadLine()) {
                const auto line = socket->readLine(max_size + 1);
                if (!line.endsWith('\n') || line.size() > max_size) {
                    socket->abort();
                    return;
                }
                QJsonParseError parse_error;
                const auto      document =
                    QJsonDocument::fromJson(line, &parse_error);
                QJsonDocument response;
                if (parse_error.error != QJsonParseError::NoError) {
                    response = QJsonDocument(
                        failure(QJsonValue::Null, -32700, "Invalid JSON"));
                } else if (document.isArray()) {
                    const auto requests = document.array();
                    if (requests.isEmpty()) {
                        response = QJsonDocument(failure(
                            QJsonValue::Null, -32600, "Empty JSON-RPC batch"));
                    } else {
                        QJsonArray replies;
                        for (const auto request : requests) {
                            const auto reply = handle(request);
                            if (reply.isObject()) replies.append(reply);
                        }
                        if (!replies.isEmpty())
                            response = QJsonDocument(replies);
                    }
                } else {
                    const auto reply = handle(document.object());
                    if (reply.isObject())
                        response = QJsonDocument(reply.toObject());
                }
                if (!response.isNull())
                    socket->write(response.toJson(QJsonDocument::Compact) +
                                  '\n');
            }
            if (socket->bytesAvailable() > max_size) socket->abort();
        });
    }
}
#endif

QJsonObject
ApiRpcServer::execute(Script* script, QJsonObject request, bool writable) {
    // TODO: We have got to do some state caching here

    const auto id     = request.value("id");
    const auto method = request.value("method").toString();
    auto       params = request.value("params");

    if (request.value("jsonrpc") != "2.0" || method.isEmpty())
        return failure(id, -32600, "Invalid JSON-RPC request");

    if (params.isUndefined()) params = QJsonObject { };

    if (!params.isObject() && !params.isArray())
        return failure(id, -32602, "Expected named or positional arguments");

    if (!writable && !is_read_only(method))
        return failure(id, -32002, "API connection is read-only");

    ScriptDBInterface db(script->m_database);
    db.update_working_directory(script->working_directory());

    ScriptSimulationInterface sim(script->m_simulation);

    ScriptSceneInterface scenes(
        script->m_databases, &db, script->working_directory());

    ScriptFluxInterface flux(script->m_flux, script->working_directory());

    const QMap<QString, QObject*> objects {
        { "db", &db }, { "sim", &sim }, { "scenes", &scenes }, { "flux", &flux }
    };

    if (method == "api.info")
        return success(
            id, QJsonObject { { "api_version", 1 }, { "writable", writable } });

    if (method == "script.last_run") return success(id, script->last_run());

    if (method == "api.reference")
        return success(id,
                       QJsonArray::fromVariantList(script->api_reference()));

    if (method == "api.list") {

        QHash<QString, QString> descriptions;

        for (const auto& value : script->api_reference()) {
            const auto entry = value.toMap();
            descriptions.insert(entry.value("qualifiedName").toString(),
                                entry.value("details").toString());
        }

        QJsonArray tools;

        for (auto it = objects.begin(); it != objects.end(); ++it) {

            QMap<QString, QList<QMetaMethod>> groups;

            for (auto slot : slots_for(it.value())) {
                groups[QString::fromLatin1(slot.name())].append(slot);
            }

            for (auto group = groups.begin(); group != groups.end(); ++group) {

                const auto name = it.key() + "." + group.key();

                if (!writable && !is_read_only(name)) continue;

                tools.append(QJsonObject {
                    { "name", name },
                    { "description", descriptions.value(name, name) },
                    { "inputSchema", input_schema(group.value()) },
                    { "readOnly", is_read_only(name) },
                });
            }
        }
        tools.append(QJsonObject {
            { "name", "script.last_run" },
            { "description",
              "Read the last executed script, its console output "
              "and error diagnostics." },
            {
                "inputSchema",
                QJsonObject {
                    { "type", "object" },
                    { "properties", QJsonObject { } },
                    { "additionalProperties", false },
                },
            },
            { "readOnly", true },
        });
        return success(id, tools);
    }

    const auto dot = method.indexOf('.');

    auto* object = objects.value(method.left(dot), nullptr);

    if (!object || dot < 0) return failure(id, -32601, "Unknown API namespace");

    if (object == &db && !script->m_database)
        return failure(id, -32003, "No current scene");

    try {
        return invoke(object, method.mid(dot + 1), params, id);
    } catch (std::exception const& error) {
        return failure(id, -32603, QString::fromUtf8(error.what()));
    }
}

} // namespace SolTrace::GUI::Scripting
