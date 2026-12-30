#include "script.h"
#include "scripting/api_rpc.h"
#include "scripting/schema_builder.h"

#include <QDebug>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QUrl>

#include "modules/database_module.h"
#include "modules/flux_module.h"
#include "modules/simulation_module.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <optional>
#include <utility>

namespace SolTrace::GUI::Scripting {

namespace {

struct HeaderBlock {
    QString   text;
    qsizetype body_start = 0;
    QString   error;
};

QString normalize_header_line(QString line) {
    line = line.trimmed();
    if (line.startsWith('*')) { line = line.mid(1).trimmed(); }
    return line;
}

HeaderBlock first_comment_block(QString const& code) {
    if (code.startsWith("/*")) {
        auto end = code.indexOf("*/", 2);
        if (end < 0) { return { { }, 0, "Unterminated block comment header" }; }
        return { code.mid(2, end - 2), end + 2, { } };
    }

    if (!code.startsWith("//")) {
        return { { }, 0, "Script must start with a comment header" };
    }

    QStringList lines;
    qsizetype   position = 0;

    while (position < code.size()) {
        auto line_end = code.indexOf('\n', position);
        if (line_end < 0) { line_end = code.size(); }

        auto line = code.mid(position, line_end - position);
        if (line.endsWith('\r')) { line.chop(1); }
        if (!line.startsWith("//")) { break; }
        lines << line.mid(2);
        position = line_end < code.size() ? line_end + 1 : line_end;
    }

    return { lines.join('\n'), position, { } };
}

bool parse_number(QString const& text, double& value) {
    bool ok = false;
    value   = text.toDouble(&ok);
    return ok;
}

void parse_range(QString const& range, ScriptProperty& property) {

    auto parts = range.split("..", Qt::KeepEmptyParts);

    if (parts.empty()) {
        property.error = "Invalid range";
        return;
    }

    auto lower = parts.value(0);
    auto upper = parts.value(1);

    if (upper.contains("=")) {
        upper                  = upper.replace("=", "");
        property.max_inclusive = true;
    }

    if (!lower.isEmpty()) {
        property.min_bounded = true;
        if (!parse_number(lower, property.min)) {
            property.error = "Invalid lower bound";
            return;
        }
    }

    if (!upper.isEmpty()) {
        property.max_bounded = true;
        if (!parse_number(upper, property.max)) {
            property.error = "Invalid upper bound";
            return;
        }
    }

    if (!property.min_bounded && !property.max_bounded) {
        property.error = "Range must include at least one bound";
        return;
    }

    if (property.min_bounded && property.max_bounded &&
        property.min > property.max) {
        property.error = "Lower bound exceeds upper bound";
    }
}

ScriptProperty parse_property(QString const& line) {
    auto parts = line.simplified().split(' ', Qt::SkipEmptyParts);

    ScriptProperty property;
    if (parts.size() < 4) {
        property.error = "PROPERTY requires name, type, and initial value";
        return property;
    }

    static QRegularExpression const identifier_pattern { QStringLiteral(
        "^[A-Za-z_$][A-Za-z0-9_$]*$") };

    property.identifier = parts[1];
    if (!identifier_pattern.match(property.identifier).hasMatch()) {
        property.error = "PROPERTY name must be a valid JavaScript identifier";
        return property;
    }

    auto name = property.identifier.toLower();
    name.replace("_", " ");
    name[0] = name[0].toUpper();

    property.name  = name;
    property.type  = parts[2].toLower();
    property.value = parts[3];
    if (parts.size() > 4) { property.extra = parts.mid(4).join(' '); }

    if (property.name.isEmpty()) {
        property.error = "PROPERTY name is empty";
        return property;
    }

    if (property.type == "integer" || property.type == "real") {
        if (property.type == "integer") {
            property.decimals = 0;
        } else {
            property.step = 0.1;
        }
        if (property.extra.isEmpty()) {
            property.error = "Numeric PROPERTY requires a range";
            return property;
        }
        parse_range(property.extra, property);
        return property;
    }

    if (property.type == "vec3") {
        if (!property.extra.isEmpty() && property.extra != "unit") {
            property.error = "vec3 PROPERTY only supports unit";
            return property;
        }
        property.unit = property.extra;
        return property;
    }

    if (property.type == "string") { return property; }

    property.error = "Unsupported PROPERTY type";
    return property;
}

QString property_display_name(QString identifier) {
    auto name = identifier.toLower();
    name.replace('_', ' ');
    if (!name.isEmpty()) name[0] = name[0].toUpper();
    return name;
}

bool json_finite_number(QJsonValue const& value, double& result) {
    if (!value.isDouble()) return false;
    result = value.toDouble();
    return std::isfinite(result);
}

ScriptProperty parse_json_property(QJsonObject const& object) {
    ScriptProperty property;

    auto const id_value = object.value(QStringLiteral("id"));
    if (!id_value.isString()) {
        property.error = QStringLiteral("id must be a string");
        return property;
    }

    property.identifier = id_value.toString().trimmed();
    static QRegularExpression const identifier_pattern { QStringLiteral(
        "^[A-Za-z_$][A-Za-z0-9_$]*$") };
    if (!identifier_pattern.match(property.identifier).hasMatch()) {
        property.error =
            QStringLiteral("id must be a valid JavaScript identifier");
        return property;
    }

    auto const name_value = object.value(QStringLiteral("name"));
    if (!name_value.isUndefined() && !name_value.isString()) {
        property.error = QStringLiteral("name must be a string");
        return property;
    }
    property.name = name_value.toString().trimmed();
    if (property.name.isEmpty()) {
        property.name = property_display_name(property.identifier);
    }

    auto const description_value = object.value(QStringLiteral("description"));
    if (!description_value.isUndefined() && !description_value.isString()) {
        property.error = QStringLiteral("description must be a string");
        return property;
    }
    property.description = description_value.toString().trimmed();

    auto const type_value = object.value(QStringLiteral("type"));
    if (!type_value.isString()) {
        property.error = QStringLiteral("type must be a string");
        return property;
    }
    property.type = type_value.toString().trimmed().toLower();
    if (property.type == QStringLiteral("vector3") ||
        property.type == QStringLiteral("vector3d")) {
        property.type = QStringLiteral("vec3");
    }

    auto const default_value = object.value(QStringLiteral("default"));
    if (default_value.isUndefined()) {
        property.error = QStringLiteral("default is required");
        return property;
    }

    if (property.type == QStringLiteral("integer") ||
        property.type == QStringLiteral("real")) {
        double value = 0.0;
        if (!json_finite_number(default_value, value)) {
            property.error = QStringLiteral("default must be a finite number");
            return property;
        }

        if (property.type == QStringLiteral("integer")) {
            if (std::trunc(value) != value ||
                value < std::numeric_limits<int>::min() ||
                value > std::numeric_limits<int>::max()) {
                property.error = QStringLiteral(
                    "integer default must fit in a 32-bit integer");
                return property;
            }
            property.value    = QString::number(static_cast<int>(value));
            property.decimals = 0;
        } else {
            property.value = QString::number(value, 'g', 15);
            property.step  = 0.1;
        }

        auto const minimum = object.value(QStringLiteral("minimum"));
        if (!minimum.isUndefined()) {
            if (!json_finite_number(minimum, property.min)) {
                property.error =
                    QStringLiteral("minimum must be a finite number");
                return property;
            }
            property.min_bounded = true;
        }

        auto const maximum = object.value(QStringLiteral("maximum"));
        if (!maximum.isUndefined()) {
            if (!json_finite_number(maximum, property.max)) {
                property.error =
                    QStringLiteral("maximum must be a finite number");
                return property;
            }
            property.max_bounded   = true;
            property.max_inclusive = true;
        }

        if (property.type == QStringLiteral("integer")) {
            for (auto const* bound_name : { "minimum", "maximum" }) {
                auto const bound = object.value(QLatin1String(bound_name));
                if (!bound.isUndefined() &&
                    (std::trunc(bound.toDouble()) != bound.toDouble() ||
                     bound.toDouble() < std::numeric_limits<int>::min() ||
                     bound.toDouble() > std::numeric_limits<int>::max())) {
                    property.error =
                        QStringLiteral("%1 must fit in a 32-bit integer")
                            .arg(QLatin1String(bound_name));
                    return property;
                }
            }
        }

        if (property.min_bounded && property.max_bounded &&
            property.min > property.max) {
            property.error = QStringLiteral("minimum exceeds maximum");
            return property;
        }
        if (property.min_bounded && value < property.min) {
            property.error = QStringLiteral("default is below minimum");
            return property;
        }
        if (property.max_bounded && value > property.max) {
            property.error = QStringLiteral("default exceeds maximum");
            return property;
        }

        auto const step = object.value(QStringLiteral("step"));
        if (!step.isUndefined()) {
            if (!json_finite_number(step, property.step) ||
                property.step <= 0.0 ||
                (property.type == QStringLiteral("integer") &&
                 std::trunc(property.step) != property.step)) {
                property.error =
                    property.type == QStringLiteral("integer")
                        ? QStringLiteral("step must be a positive integer")
                        : QStringLiteral("step must be a positive number");
                return property;
            }
        }

        auto const decimals = object.value(QStringLiteral("decimals"));
        if (!decimals.isUndefined()) {
            double decimal_value = 0.0;
            if (!json_finite_number(decimals, decimal_value) ||
                std::trunc(decimal_value) != decimal_value ||
                decimal_value < 0.0 || decimal_value > 12.0) {
                property.error =
                    QStringLiteral("decimals must be an integer from 0 to 12");
                return property;
            }
            property.decimals = static_cast<int>(decimal_value);
        }

        return property;
    }

    if (property.type == QStringLiteral("string")) {
        if (!default_value.isString()) {
            property.error = QStringLiteral("default must be a string");
            return property;
        }
        property.value = default_value.toString();

        auto const choices = object.value(QStringLiteral("choices"));
        if (!choices.isUndefined()) {
            if (!choices.isArray() || choices.toArray().isEmpty()) {
                property.error =
                    QStringLiteral("choices must be a non-empty string array");
                return property;
            }
            for (auto const& choice : choices.toArray()) {
                if (!choice.isString()) {
                    property.error =
                        QStringLiteral("choices must contain only strings");
                    return property;
                }
                property.choices.push_back(choice.toString());
            }
            if (!property.choices.contains(property.value)) {
                property.error =
                    QStringLiteral("default must be one of choices");
                return property;
            }
        }
        return property;
    }

    if (property.type == QStringLiteral("vec3") ||
        property.type == QStringLiteral("position")) {
        if (!default_value.isArray() || default_value.toArray().size() != 3) {
            property.error =
                QStringLiteral("default must be an array of three numbers");
            return property;
        }

        QJsonArray vector;
        for (auto const& component : default_value.toArray()) {
            double value = 0.0;
            if (!json_finite_number(component, value)) {
                property.error = QStringLiteral(
                    "default must be an array of three finite numbers");
                return property;
            }
            vector.push_back(value);
        }
        property.value = QString::fromUtf8(
            QJsonDocument(vector).toJson(QJsonDocument::Compact));
        property.step = 0.1;

        auto const step = object.value(QStringLiteral("step"));
        if (!step.isUndefined() && (!json_finite_number(step, property.step) ||
                                    property.step <= 0.0)) {
            property.error = QStringLiteral("step must be a positive number");
            return property;
        }

        auto const decimals = object.value(QStringLiteral("decimals"));
        if (!decimals.isUndefined()) {
            double decimal_value = 0.0;
            if (!json_finite_number(decimals, decimal_value) ||
                std::trunc(decimal_value) != decimal_value ||
                decimal_value < 0.0 || decimal_value > 12.0) {
                property.error =
                    QStringLiteral("decimals must be an integer from 0 to 12");
                return property;
            }
            property.decimals = static_cast<int>(decimal_value);
        }

        auto const unit = object.value(QStringLiteral("unit"));
        if (!unit.isUndefined() && !unit.isString()) {
            property.error = QStringLiteral("unit must be a string");
            return property;
        }
        property.unit = unit.toString();
        return property;
    }

    property.error = QStringLiteral(
        "type must be integer, real, string, vec3, vector3d, or position");
    return property;
}

QString script_function(QString const&                 code,
                        qsizetype                      body_start,
                        QVector<ScriptProperty> const& properties) {
    QStringList arguments;
    for (auto const& property : properties) {
        arguments << property.identifier;
    }

    qsizetype body_start_line = 1;
    for (qsizetype i = 0; i < body_start && i < code.size(); ++i) {
        if (code.at(i) == QLatin1Char('\n')) { ++body_start_line; }
    }

    auto body = code.mid(body_start);
    return QStringLiteral("(function(%1) {%2%3\n})")
        .arg(arguments.join(QStringLiteral(", ")),
             QString(body_start_line - 1, QLatin1Char('\n')),
             body);
}

bool looks_like_legacy_function_script(QString const& code,
                                       qsizetype      body_start) {
    auto body = code.mid(body_start).trimmed();
    return body.startsWith(QStringLiteral("(function")) ||
           body.startsWith(QStringLiteral("function"));
}

QString normalize_config_key(QString key) {
    return key.trimmed().toLower().replace('-', "_").replace(' ', "_");
}

QJsonValue config_value(QJsonObject const&             config,
                        std::initializer_list<QString> keys) {
    for (auto const& key : keys) {
        auto value = config.value(key);
        if (!value.isUndefined()) return value;
    }

    for (auto it = config.constBegin(); it != config.constEnd(); ++it) {
        auto const input_key = normalize_config_key(it.key());
        for (auto const& key : keys) {
            if (input_key == normalize_config_key(key)) return it.value();
        }
    }

    return QJsonValue(QJsonValue::Undefined);
}

bool json_bool(QJsonValue const& value, bool fallback) {
    return value.isUndefined() ? fallback : value.toBool(fallback);
}

uint32_t json_uint(QJsonValue const& value, uint32_t fallback) {
    if (value.isUndefined()) return fallback;
    auto number = value.toDouble(fallback);
    if (number < 0.0) return fallback;
    return static_cast<uint32_t>(number);
}

std::optional<App::SimulationModule::Runner>
runner_from_value(QJsonValue const&                 value,
                  App::SimulationRunnerModel const* runners) {
    if (value.isUndefined()) return std::nullopt;

    if (value.isDouble()) {
        const auto number = value.toInt(-1);
        if (number < App::SimulationModule::CPU || number > App::SimulationModule::GPU)
            return std::nullopt;
        return static_cast<App::SimulationModule::Runner>(number);
    }

    auto key = normalize_config_key(value.toString());
    if (key == QStringLiteral("cpu") || key == QStringLiteral("legacy") ||
        key == QStringLiteral("native")) {
        return App::SimulationModule::CPU;
    }
    if (key == QStringLiteral("embree")) return App::SimulationModule::Embree;
    if (key == QStringLiteral("gpu") || key == QStringLiteral("optix")) {
        return App::SimulationModule::GPU;
    }

    if (key.endsWith(QStringLiteral("_runner"))) {
        key.chop(QStringLiteral("_runner").size());
    }

    if (runners) {
        for (int i = 0; i < runners->rowCount(); ++i) {
            auto const* record = runners->get_at(i);
            if (!record) continue;
            auto name = normalize_config_key(record->name);
            if (name == key) return record->runner;
        }
    }

    return std::nullopt;
}

QString resolve_script_file_path(QString const& working_directory,
                                 QString const& relative_path,
                                 bool           must_exist) {
    if (relative_path.isEmpty() || QFileInfo(relative_path).isAbsolute()) {
        return { };
    }

    auto base_dir  = QDir(working_directory.isEmpty() ? QDir::currentPath()
                                                      : working_directory);
    auto base_path = QDir::cleanPath(base_dir.absolutePath());
    auto file_path = QDir::cleanPath(base_dir.filePath(relative_path));

    if (file_path == base_path ||
        !file_path.startsWith(base_path + QDir::separator())) {
        return { };
    }

    if (must_exist && !QFileInfo(file_path).isFile()) return { };
    return file_path;
}

} // namespace

// =============================================================================

ScriptPropertyModel::ScriptPropertyModel(QObject* parent)
    : StructTableModel(parent) { }

ScriptPositionEditor::ScriptPositionEditor(ScriptPropertyModel* properties,
                                           QObject*             parent)
    : QObject(parent), m_properties(properties) { }

bool ScriptPositionEditor::begin(QString identifier) {
    if (!m_properties) return false;

    for (int row = 0; row < m_properties->rowCount(); ++row) {
        auto const* property = m_properties->get_at(row);
        if (!property || property->identifier != identifier ||
            property->type != QStringLiteral("position")) {
            continue;
        }

        QJsonParseError error;
        auto const      document =
            QJsonDocument::fromJson(property->value.toUtf8(), &error);
        auto const vector = document.array();
        if (error.error != QJsonParseError::NoError || vector.size() != 3) {
            return false;
        }

        auto const position =
            QVector3D(static_cast<float>(vector[0].toDouble()),
                      static_cast<float>(vector[1].toDouble()),
                      static_cast<float>(vector[2].toDouble()));

        m_row = row;
        if (m_name != property->name) {
            m_name = property->name;
            emit name_changed();
        }
        if (m_step != property->step || m_decimals != property->decimals) {
            m_step     = property->step;
            m_decimals = property->decimals;
            emit metadata_changed();
        }
        if (m_position != position) {
            m_position = position;
            emit position_changed();
        }
        if (!m_active) {
            m_active = true;
            emit active_changed();
        }
        return true;
    }

    return false;
}

void ScriptPositionEditor::set_position(QVector3D position) {
    if (!m_active || !m_properties || m_row < 0) return;
    if (m_position == position) return;

    m_position = position;
    emit position_changed();

    auto const value = QString::fromUtf8(
        QJsonDocument(QJsonArray { position.x(), position.y(), position.z() })
            .toJson(QJsonDocument::Compact));
    m_properties->setData(m_properties->index(m_row, 0), value, value_role);
}

void ScriptPositionEditor::end() {
    if (!m_active && m_row < 0) return;
    m_row = -1;
    if (m_active) {
        m_active = false;
        emit active_changed();
    }
}


// =============================================================================

ScriptSimulationInterface::ScriptSimulationInterface(App::SimulationModule* sim,
                                                     QObject* parent)
    : QObject(parent), m_simulation(sim) { }

bool ScriptSimulationInterface::start(QJsonObject config) {
    if (!m_simulation || m_simulation->is_running()) return false;
    if (!m_simulation->current_database()) return false;

    const auto runner_value = config_value(config, { "runner", "runner_name" });
    auto selected = runner_from_value(runner_value, m_simulation->runners());
    if (!runner_value.isUndefined() && !selected) return false;
    const auto index = config.value("runner_index");
    if (!index.isUndefined()) {
        const int row = index.toInt(-1);
        if (row < 0 || row >= m_simulation->runners()->rowCount()) return false;
        selected = m_simulation->runners()->runner_at(row);
    }
    if (selected) {
        auto const& available = m_simulation->runners()->vector();
        if (std::none_of(available.begin(),
                         available.end(),
                         [selected](auto const& record) {
                             return record.runner == *selected;
                         }))
            return false;
    }
    const auto valid_uint =
        [](QJsonValue value, double minimum, double maximum) {
            if (value.isUndefined()) return true;
            const double n = value.toDouble(-1);
            return n >= minimum && n <= maximum && std::trunc(n) == n;
        };
    const auto limit = m_simulation->ray_count_limit();
    if (!valid_uint(config_value(config, { "ray_count", "rays" }), 1, limit) ||
        !valid_uint(
            config_value(config, { "max_ray_count", "max_rays_traced" }),
            1,
            limit) ||
        !valid_uint(config_value(config, { "max_threads", "threads" }),
                    1,
                    UINT32_MAX) ||
        !valid_uint(
            config_value(config, { "seed_value", "seed" }), 0, UINT32_MAX))
        return false;

    auto old_runner         = m_simulation->runner();
    auto old_ray_count      = m_simulation->ray_count();
    auto old_max_ray_count  = m_simulation->max_ray_count();
    auto old_max_threads    = m_simulation->max_threads();
    auto old_seed_value     = m_simulation->seed_value();
    auto old_sun_shape      = m_simulation->sun_shape();
    auto old_optical_errors = m_simulation->optical_errors();
    auto old_point_focus    = m_simulation->point_focus_system();

    if (selected) m_simulation->set_runner(*selected);

    m_simulation->set_ray_count(json_uint(
        config_value(config,
                     { QStringLiteral("ray_count"), QStringLiteral("rays") }),
        m_simulation->ray_count()));
    m_simulation->set_max_ray_count(
        json_uint(config_value(config,
                               { QStringLiteral("max_ray_count"),
                                 QStringLiteral("max_rays_traced") }),
                  m_simulation->max_ray_count()));
    m_simulation->set_max_threads(
        json_uint(config_value(config,
                               { QStringLiteral("max_threads"),
                                 QStringLiteral("threads") }),
                  m_simulation->max_threads()));
    m_simulation->set_seed_value(json_uint(
        config_value(config,
                     { QStringLiteral("seed_value"), QStringLiteral("seed") }),
        m_simulation->seed_value()));
    m_simulation->set_sun_shape(
        json_bool(config_value(config,
                               { QStringLiteral("sun_shape"),
                                 QStringLiteral("include_sun_shape_errors") }),
                  m_simulation->sun_shape()));
    m_simulation->set_optical_errors(
        json_bool(config_value(config,
                               { QStringLiteral("optical_errors"),
                                 QStringLiteral("include_optical_errors") }),
                  m_simulation->optical_errors()));
    m_simulation->set_point_focus_system(json_bool(
        config_value(config, { QStringLiteral("point_focus_system") }),
        m_simulation->point_focus_system()));

    m_simulation->run();
    auto started = m_simulation->is_running();

    m_simulation->set_runner(old_runner);
    m_simulation->set_ray_count(old_ray_count);
    m_simulation->set_max_ray_count(old_max_ray_count);
    m_simulation->set_max_threads(old_max_threads);
    m_simulation->set_seed_value(old_seed_value);
    m_simulation->set_sun_shape(old_sun_shape);
    m_simulation->set_optical_errors(old_optical_errors);
    m_simulation->set_point_focus_system(old_point_focus);

    return started;
}

QJsonArray ScriptSimulationInterface::list_runners() {
    QJsonArray runners;
    if (m_simulation) {
        for (auto const& runner : m_simulation->runners()->vector()) {
            runners.append(
                QJsonObject { { "name", runner.name },
                              { "id", static_cast<int>(runner.runner) } });
        }
    }
    return runners;
}

QJsonObject ScriptSimulationInterface::status() {
    if (!m_simulation) return { };
    const auto result = m_simulation->current_result();
    return {
        { "running", m_simulation->is_running() },
        { "progress", m_simulation->progress() },
        { "stage", m_simulation->current_stage() },
        { "elapsed_seconds", m_simulation->elapsed_seconds() },
        { "runner", static_cast<int>(m_simulation->runner()) },
        { "last_run_runner", m_simulation->last_run_runner() },
        { "last_run_status", m_simulation->last_run_status() },
        { "last_run_error", m_simulation->last_run_error() },
        { "last_run_result_id", m_simulation->last_run_result_id() },
        { "result_id",
          result ? result->id.toString(QUuid::WithoutBraces) : QString { } },
    };
}

QJsonArray ScriptSimulationInterface::list_results() {
    QJsonArray results;
    if (!m_simulation) return results;
    for (auto const& row : m_simulation->results()->vector()) {
        if (!row.result) continue;
        results.append(QJsonObject {
            { "id", row.result->id.toString(QUuid::WithoutBraces) },
            { "name", row.name },
            { "ray_count", static_cast<qint64>(row.ray_count) },
            { "sun_ray_count", static_cast<qint64>(row.result->sun_ray_count) },
            { "max_rays_reached", row.result->max_rays_reached },
            { "flux_map_count",
              static_cast<qint64>(row.result->flux_maps.size()) },
        });
    }
    return results;
}

bool ScriptSimulationInterface::select_result(QString result_id) {
    if (!m_simulation || m_simulation->is_running()) return false;
    for (int i = 0; i < m_simulation->results()->rowCount(); ++i) {
        auto result = m_simulation->results()->result_at(i);
        if (result && result->id == QUuid(result_id)) {
            m_simulation->select_result(i);
            return true;
        }
    }
    return false;
}

bool ScriptSimulationInterface::cancel() {
    if (!m_simulation || !m_simulation->is_running()) return false;
    m_simulation->cancel();
    return true;
}

QJsonArray ScriptSceneInterface::list() {
    QJsonArray scenes;
    if (!m_databases) return scenes;
    for (int i = 0; i < m_databases->rowCount(); ++i) {
        auto* row = m_databases->get_at(i);
        if (!row || !row->database) continue;
        scenes.append(QJsonObject {
            { "index", i },
            { "name", row->database->name() },
            { "current", row->database == m_databases->current_database() } });
    }
    return scenes;
}

ScriptSceneInterface::ScriptSceneInterface(
    App::DatabaseModule* databases,
    ScriptDBInterface*   database_interface,
    QString              working_directory,
    QObject*             parent)
    : QObject(parent),
      m_databases(databases),
      m_database_interface(database_interface),
      m_working_directory(std::move(working_directory)) { }

bool ScriptSceneInterface::set_current_index(int index) {
    if (!m_databases || !m_databases->set_current(index)) return false;
    if (m_database_interface) {
        m_database_interface->set_database(m_databases->current_database());
    }
    return true;
}

bool ScriptSceneInterface::set_current_name(QString name) {
    if (!m_databases) return false;

    for (int i = 0; i < m_databases->rowCount(); ++i) {
        auto const* record = m_databases->get_at(i);
        if (record && record->database && record->database->name() == name) {
            return set_current_index(i);
        }
    }

    return false;
}

bool ScriptSceneInterface::new_blank(QString name) {
    if (!m_databases) return false;
    m_databases->append_new(name.isEmpty() ? QStringLiteral("Untitled") : name);
    if (m_database_interface) {
        m_database_interface->set_database(m_databases->current_database());
    }
    return true;
}

bool ScriptSceneInterface::new_from_file(QString relative_path,
                                         QString name_override) {
    if (!m_databases) return false;

    auto path = resolve_script_file_path(
        m_working_directory, relative_path, true /* must_exist */);
    if (path.isEmpty()) return false;

    m_databases->load_url(QUrl::fromLocalFile(path), name_override);
    return true;
}

bool ScriptSceneInterface::export_json(QString relative_path) {
    if (!m_databases) return false;

    auto path = resolve_script_file_path(
        m_working_directory, relative_path, false /* must_exist */);
    if (path.isEmpty()) return false;

    return m_databases->export_current_json(path);
}


// =============================================================================

static QStringList get_builtin_scripts() {
    QStringList files;

    QDirIterator it(":/assets/scripts/", // e.g. ":/scripts"
                    QStringList() << "*.js",
                    QDir::Files,
                    QDirIterator::Subdirectories);

    while (it.hasNext()) {
        files << it.next();
    }

    return files;
}

ScriptFluxInterface::ScriptFluxInterface(App::FluxModule* flux,
                                         QString          working_directory,
                                         QObject*         parent)
    : QObject(parent),
      m_flux(flux),
      m_working_directory(std::move(working_directory)) { }

QJsonObject ScriptFluxInterface::generate(QJsonObject config) {
    const auto error = [](QString message) {
        return QJsonObject { { "error", message } };
    };
    const auto result = m_flux ? m_flux->result() : nullptr;
    if (!result || !result->database)
        return error("No selected simulation result");
    if (config.contains("result_id") &&
        QUuid(config.value("result_id").toString()) != result->id)
        return error("Result selection changed");
    const auto n = config.value("element_id").toDouble(-1);
    if (n < 0 || n > UINT32_MAX || std::trunc(n) != n)
        return error("Invalid element ID");
    const Data::Entity entity { static_cast<entt::entity>(
        static_cast<uint32_t>(n)) };
    if (!result->database->valid(entity))
        return error("Invalid element in the selected result");

    Analysis::FluxMapBakeOptions opts;
    const int                    width  = config.value("width").toInt(1024);
    const int                    height = config.value("height").toInt(width);
    const int    smoothing = config.value("smoothing_radius").toInt(2);
    const int    detail    = config.value("surface_detail").toInt(2);
    const double dni       = config.value("dni").toDouble(1000.0);
    if (width < 1 || width > 4096 || height < 1 || height > 4096 ||
        smoothing < 0 || smoothing > 8 || detail < 1 || detail > 16 ||
        !std::isfinite(dni) || dni < 0)
        return error("Invalid flux map dimensions or settings");
    opts.image_resolution = { static_cast<unsigned>(width),
                              static_cast<unsigned>(height) };
    opts.surface_detail   = detail;
    opts.smoothing_radius = smoothing;
    opts.dni              = dni;
    opts.color_map_id     = config.value("color_map_id").toString("classic");
    opts.include_direct_sun_rays =
        config.value("include_direct_sun_rays").toBool(true);
    opts.terminal_interactions_only =
        config.value("terminal_interactions_only").toBool(false);
    const auto mode = config.value("contribution_mode").toString("all");
    if (mode == "immediately_from")
        opts.contribution_mode = Analysis::FluxContribution::ImmediatelyFrom;
    else if (mode == "from")
        opts.contribution_mode = Analysis::FluxContribution::From;
    else if (mode != "all")
        return error("Invalid contribution mode");
    if (opts.contribution_mode != Analysis::FluxContribution::All) {
        opts.include_direct_sun_rays = false;
        for (const auto id : config.value("upstream_elements").toArray()) {
            const auto n = id.toDouble(-1);
            if (n < 0 || n > UINT32_MAX || std::trunc(n) != n)
                return error("Invalid upstream element ID");
            Data::Entity upstream { static_cast<entt::entity>(
                static_cast<uint32_t>(n)) };
            if (!result->database->valid(upstream))
                return error("Invalid upstream element");
            if (!opts.upstream_elements.contains(upstream))
                opts.upstream_elements.append(upstream);
        }
        if (opts.upstream_elements.isEmpty())
            return error("Select upstream elements");
    }
    auto id = m_flux->generate(entity, std::move(opts));
    if (!id) return error("Could not start map generation for this element");
    return { { "map_id", QString::number(id) },
             { "result_id", result->id.toString(QUuid::WithoutBraces) } };
}

QJsonObject ScriptFluxInterface::list_elements(QJsonObject filter) {
    const auto result = m_flux ? m_flux->result() : nullptr;
    if (!result || !result->database)
        return { { "error", "No selected simulation result" } };
    // The result owns an immutable snapshot with a separate entity ID space.
    ScriptDBInterface db(const_cast<Data::Database*>(result->database.get()));
    auto              summary  = db.get_elements(filter);
    auto              elements = summary.value("elements").toArray();
    for (int i = 0; i < elements.size(); ++i) {
        auto       entry  = elements[i].toObject();
        auto       entity = db.entity_from_id(entry.value("id"));
        const auto hit    = result->entity_to_ray_ids.find(entity.value);
        entry.insert("ray_count",
                     hit == result->entity_to_ray_ids.end()
                         ? qint64(0)
                         : static_cast<qint64>(hit->second.size()));
        elements[i] = entry;
    }
    summary.insert("elements", elements);
    summary.insert("result_id", result->id.toString(QUuid::WithoutBraces));
    return summary;
}

QJsonObject ScriptFluxInterface::get_stats(QString map_id) {
    const auto result = m_flux ? m_flux->result() : nullptr;
    if (!result) return { { "error", "No selected simulation result" } };
    bool       ok = false;
    const auto id = map_id.toULongLong(&ok);
    if (!ok || !id) return { { "error", "Invalid map ID" } };
    const auto entry = result->flux_maps.find(id);
    if (entry != result->flux_maps.end() && entry->second.artifact) {
        const auto& artifact   = *entry->second.artifact;
        const auto& stats      = artifact.data.stats;
        const auto& generation = artifact.generation;
        QJsonArray  upstream;
        for (auto entity : generation.upstream_elements)
            upstream.append(
                static_cast<qint64>(entt::to_integral(entity.value)));
        return {
            { "map_id", map_id },
            { "result_id", result->id.toString(QUuid::WithoutBraces) },
            { "status", "complete" },
            { "name", m_flux->computed_maps_model()->name_of_map(id) },
            { "element_id",
              static_cast<qint64>(
                  entt::to_integral(entry->second.entity.value)) },
            { "dni", generation.dni },
            { "width", generation.image_resolution.width() },
            { "height", generation.image_resolution.height() },
            { "surface_detail",
              static_cast<qint64>(generation.surface_detail) },
            { "smoothing_radius",
              static_cast<qint64>(generation.smoothing_radius) },
            { "color_map_id", generation.color_map_id },
            { "include_direct_sun_rays", generation.include_direct_sun_rays },
            { "terminal_interactions_only",
              generation.terminal_interactions_only },
            { "contribution_mode",
              generation.contribution_mode == Analysis::FluxContribution::All
                  ? "all"
              : generation.contribution_mode ==
                      Analysis::FluxContribution::ImmediatelyFrom
                  ? "immediately_from"
                  : "from" },
            { "upstream_elements", upstream },
            { "source_ray_count", static_cast<qint64>(stats.source_ray_count) },
            { "plotted_ray_count",
              static_cast<qint64>(stats.plotted_ray_count) },
            { "power_per_ray", stats.power_per_ray },
            { "plotted_power", stats.plotted_power },
            { "peak_flux", stats.peak_flux },
            { "min_flux", stats.min_flux },
            { "average_flux", stats.average_flux },
            { "sigma_flux", stats.sigma_flux },
            { "uniformity", stats.uniformity },
            { "peak_flux_uncertainty", stats.peak_flux_uncertainty },
            { "average_flux_uncertainty", stats.average_flux_uncertainty },
            { "centroid",
              QJsonArray { stats.centroid.x(),
                           stats.centroid.y(),
                           stats.centroid.z() } },
            { "local_centroid",
              QJsonArray { stats.local_centroid.x(),
                           stats.local_centroid.y(),
                           stats.local_centroid.z() } },
        };
    }
    for (auto const& pending : m_flux->pending_flux_maps()->vector()) {
        if (pending.map_id == id)
            return { { "map_id", map_id },
                     { "status", "pending" },
                     { "progress", pending.progress } };
    }
    const auto failure = m_flux->pending_flux_maps()->failure(id);
    return { { "map_id", map_id },
             { "status", failure.isEmpty() ? "missing" : "failed" },
             { "error",
               failure.isEmpty() ? QString("Unknown map") : failure } };
}

QJsonArray ScriptFluxInterface::list() {
    QJsonArray maps;
    const auto result = m_flux ? m_flux->result() : nullptr;
    if (!result) return maps;
    for (auto const& [id, record] : result->flux_maps)
        maps.append(get_stats(QString::number(id)));
    for (auto const& pending : m_flux->pending_flux_maps()->vector())
        maps.append(get_stats(QString::number(pending.map_id)));
    return maps;
}

bool ScriptFluxInterface::export_map(QString map_id, QString relative_path) {
    const auto result = m_flux ? m_flux->result() : nullptr;
    if (!result) return false;
    const auto entry = result->flux_maps.find(map_id.toULongLong());
    const auto path =
        resolve_script_file_path(m_working_directory, relative_path, false);
    if (path.isEmpty() || entry == result->flux_maps.end() ||
        !entry->second.artifact)
        return false;
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) &&
           entry->second.artifact->render.bin_map.save(&file, "PNG") &&
           file.commit();
}

bool ScriptFluxInterface::rename_map(QString map_id, QString name) {
    bool ok = false;
    const auto id = map_id.toULongLong(&ok);
    return m_flux && ok && id &&
           m_flux->computed_maps_model()->rename_map(id, name);
}

bool ScriptFluxInterface::delete_map(QString map_id) {
    const auto result = m_flux ? m_flux->result() : nullptr;
    const auto id     = map_id.toULongLong();
    if (!result || !result->flux_maps.contains(id)) return false;
    m_flux->delete_map(id);
    return !result->flux_maps.contains(id);
}

Script::Script(QObject* parent)
    : QObject { parent },
      m_properties { new ScriptPropertyModel(this) },
      m_position_editor { new ScriptPositionEditor(m_properties, this) } {
    connect(this, &Script::code_changed, this, &Script::parse);

    m_rpc = new ApiRpcServer(this);
    set_working_directory(QDir::homePath());
    set_builtin_scripts(get_builtin_scripts());
    connect(this, &Script::runStarted, this, [this](QString source) {
        m_last_run        = { { "source", source }, { "running", true } };
        m_last_run_output = { };
    });
    connect(this, &Script::logged, this, [this](int level, QString message) {
        m_last_run_output.append(
            QJsonObject { { "level", level }, { "message", message } });
    });
    connect(
        this, &Script::runDiagnostic, this, [this](int line, QString stack) {
            m_last_run.insert("line", line);
            m_last_run.insert("stack", stack);
        });
    connect(this, &Script::runCompleted, this, [this] {
        m_last_run.insert("running", false);
    });
}

void Script::set_database(SolTrace::GUI::Data::Database* db) {
    qDebug() << Q_FUNC_INFO << db;
    m_position_editor->end();
    m_database = db;
}

void Script::set_services(App::DatabaseModule*   databases,
                          App::SimulationModule* simulation, App::FluxModule* flux) {
    m_flux = flux;
    m_databases  = databases;
    m_simulation = simulation;
}

namespace {

void parse_script_header(QString const&          source,
                         QStringList&            errors,
                         QVector<ScriptProperty>& properties,
                         QString&                title,
                         QStringList&            descriptions) {
    auto header = first_comment_block(source);
    if (!header.error.isEmpty()) { errors << header.error; }

    auto const json_header   = header.text.trimmed().startsWith('{');
    bool       saw_directive = false;
    bool       saw_title     = false;

    if (errors.isEmpty() && json_header) {
        QJsonParseError parse_error;
        auto            document =
            QJsonDocument::fromJson(header.text.toUtf8(), &parse_error);
        if (parse_error.error != QJsonParseError::NoError) {
            errors << Script::tr("Invalid JSON header: %1")
                          .arg(parse_error.errorString());
        } else if (!document.isObject()) {
            errors << Script::tr("JSON header must contain an object");
        } else {
            auto const manifest = document.object();

            auto const schema_version =
                manifest.value(QStringLiteral("schema_version"));
            if (!schema_version.isUndefined() &&
                (!schema_version.isDouble() ||
                 schema_version.toDouble() != 1.0)) {
                errors << QStringLiteral("schema_version must be 1");
            }

            auto const title_value = manifest.value(QStringLiteral("title"));
            if (!title_value.isString() ||
                title_value.toString().trimmed().isEmpty()) {
                errors << Script::tr("JSON header requires a title");
            } else {
                title     = title_value.toString().trimmed();
                saw_title = true;
            }

            auto const description =
                manifest.value(QStringLiteral("description"));
            if (description.isString()) {
                descriptions << description.toString();
            } else if (description.isArray()) {
                for (auto const& line : description.toArray()) {
                    if (!line.isString()) {
                        errors << QStringLiteral(
                            "description array must contain only strings");
                        break;
                    }
                    descriptions << line.toString();
                }
            } else if (!description.isUndefined()) {
                errors << QStringLiteral(
                    "description must be a string or string array");
            }

            auto const parameter_values =
                manifest.value(QStringLiteral("parameters"));
            if (!parameter_values.isUndefined() &&
                !parameter_values.isArray()) {
                errors << QStringLiteral("parameters must be an array");
            } else {
                QSet<QString> identifiers;
                for (auto const& value : parameter_values.toArray()) {
                    if (!value.isObject()) {
                        errors << QStringLiteral(
                            "Each parameter must be an object");
                        continue;
                    }

                    auto       property = parse_json_property(value.toObject());
                    auto const label    = property.identifier.isEmpty()
                                              ? QStringLiteral("<unknown>")
                                              : property.identifier;
                    if (!property.error.isEmpty()) {
                        errors << Script::tr("Parameter %1: %2")
                                      .arg(label, property.error);
                    } else if (identifiers.contains(property.identifier)) {
                        errors << Script::tr("Duplicate parameter id: %1")
                                      .arg(property.identifier);
                    } else {
                        identifiers.insert(property.identifier);
                    }
                    properties << std::move(property);
                }
            }
        }
    } else if (errors.isEmpty()) {
        auto lines = header.text.split('\n');
        for (auto const& raw_line : std::as_const(lines)) {
            auto line = normalize_header_line(raw_line);
            if (line.isEmpty()) { continue; }

            auto keyword_end = line.indexOf(QRegularExpression("\\s"));
            auto keyword     = keyword_end < 0 ? line : line.left(keyword_end);
            auto rest =
                keyword_end < 0 ? QString { } : line.mid(keyword_end).trimmed();
            keyword = keyword.toUpper();

            if (!saw_directive) {
                saw_directive = true;
                if (keyword != "TITLE") {
                    errors << "Header must start with TITLE";
                }
            }

            if (keyword == "TITLE") {
                if (saw_title) {
                    errors << "Header contains multiple TITLE lines";
                }
                saw_title = true;
                title     = rest;
                if (title.isEmpty()) { errors << "TITLE requires text"; }
                continue;
            }

            if (keyword == "DESC") {
                descriptions << rest;
                continue;
            }

            if (keyword == "PROPERTY") {
                auto property = parse_property(line);
                if (!property.error.isEmpty()) {
                    errors << QString("PROPERTY %1: %2")
                                  .arg(property.name.isEmpty() ? "<unknown>"
                                                               : property.name,
                                       property.error);
                }
                properties << property;
                continue;
            }

            errors << QString("Unknown header directive: %1").arg(keyword);
        }
    }

    if (!saw_title && errors.isEmpty()) {
        errors << "Header must include TITLE";
    }
}

} // namespace

bool Script::parse() {
    m_position_editor->end();

    QStringList             errors;
    QVector<ScriptProperty> properties;
    QString                 title;
    QStringList             descriptions;
    parse_script_header(code(), errors, properties, title, descriptions);

    set_title(title);
    set_description(descriptions.join('\n'));
    set_parse_errors(errors);
    set_valid(errors.isEmpty());
    m_properties->replace(properties);

    return valid();
}

void Script::run() {
    qDebug() << Q_FUNC_INFO;
    const auto script_code = code();
    emit runStarted(script_code);

    if (!m_database) {
        auto message = tr("No database available.");
        qCritical().noquote() << "[Script]" << message;
        emit logged((int)ScriptLogLevel::Error, message);
        qDebug() << Q_FUNC_INFO << "No db.";
        emit runCompleted();
        return;
    }

    auto header = first_comment_block(script_code);
    auto source = looks_like_legacy_function_script(script_code, header.body_start)
                      ? script_code
                      : script_function(
                            script_code, header.body_start, m_properties->vector());

    QVector<QJsonValue> arguments;
    arguments.reserve(m_properties->rowCount());

    for (auto const& arg : *m_properties) {
        bool ok = false;
        if (arg.type == "integer") {
            arguments.push_back(arg.value.toInt(&ok));
        } else if (arg.type == "real") {
            arguments.push_back(arg.value.toDouble(&ok));
        } else if (arg.type == "string") {
            arguments.push_back(arg.value);
            ok = true;
        } else if (arg.type == "vec3" || arg.type == "position") {
            auto value = arg.value;
            value.replace('{', ' ');
            value.replace('}', ' ');
            value.replace('[', ' ');
            value.replace(']', ' ');
            value.replace(',', ' ');

            auto parts = value.split(' ', Qt::SkipEmptyParts);

            switch (parts.size()) {
            case 1: {
                auto d = parts.value(0).toDouble(&ok);

                if (!ok) { break; }

                arguments.push_back(QJsonArray { d, d, d });
                break;
            }
            case 3: {
                auto d1 = parts.value(0).toDouble(&ok);
                if (!ok) { break; }
                auto d2 = parts.value(1).toDouble(&ok);
                if (!ok) { break; }
                auto d3 = parts.value(2).toDouble(&ok);
                if (!ok) { break; }

                arguments.push_back(QJsonArray { d1, d2, d3 });
                break;
            } break;
            default: ok = false; break;
            }
        }

        if (!ok) {
            qDebug() << Q_FUNC_INFO << "Bad arg";
            auto message =
                QString("Invalid argument value for %1.").arg(arg.name);
            qCritical().noquote() << "[Script]" << message;
            emit logged((int)ScriptLogLevel::Error, message);
            emit runCompleted();
            return;
        }
    }

    const auto result = ScriptExecutor::execute(
        ScriptExecutionRequest {
            .source            = source,
            .source_name       = title(),
            .working_directory = working_directory(),
            .arguments         = std::move(arguments),
            .database          = m_database,
            .scene_api_factory =
                [this](ScriptDBInterface* database_api, QObject* parent) {
                    return new ScriptSceneInterface(
                        m_databases, database_api, working_directory(), parent);
                },
            .simulation_api_factory =
                [this](QObject* parent) {
                    return new ScriptSimulationInterface(m_simulation, parent);
                },
            .flux_api_factory = [this](QObject* parent) {
                return new ScriptFluxInterface(m_flux, working_directory(), parent);
            },
        },
        [this](ScriptLogLevel level, QString const& message) {
            emit logged(static_cast<int>(level), message);
        });

    if (!result.success && (result.line > 0 || !result.stack.isEmpty())) {
        // The generated wrapper adds a closing line after the script's body.
        const auto last_line = script_code.count(QLatin1Char('\n')) + 1;
        emit runDiagnostic(std::min<qsizetype>(result.line, last_line), result.stack);
    }
    emit runCompleted();
}

void Script::notify_error(QString message) {
    emit notify(Support::ANotification::error(std::move(message)));
}

QJsonObject Script::last_run() const {
    auto snapshot = m_last_run;
    snapshot.insert("output", m_last_run_output);
    return snapshot;
}

bool Script::start_rpc(bool writable) {
    set_rpc_connection(m_rpc->start(writable));
    return !rpc_connection().isEmpty();
}

void Script::stop_rpc() {
    m_rpc->stop();
    set_rpc_connection({ });
}

QString Script::mcp_executable() const {
#ifdef SOLTRACE_HAS_MCP
#    ifdef Q_OS_WIN
    const auto name = QStringLiteral("soltrace-mcp.exe");
#    else
    const auto name = QStringLiteral("soltrace-mcp");
#    endif
    const auto path =
        QDir(QCoreApplication::applicationDirPath()).filePath(name);
    return QFileInfo(path).isExecutable() ? path : QString { };
#else
    return { };
#endif
}

QString Script::api_markdown() {
    ScriptDBInterface api(m_database);
    return SchemaBuilder::build_markdown(&api);
}

QVariantList Script::api_reference() {
    ScriptDBInterface api(m_database);
    return SchemaBuilder::build_reference(&api);
}

int Script::header_length(QString const& source) const {
    const auto header = first_comment_block(source);
    if (header.body_start == 0 && source.startsWith(QLatin1String("/*"))) return -1;
    return static_cast<int>(header.body_start);
}

QString Script::header_json(QString const& source) const {
    const auto header = first_comment_block(source);
    if (!header.error.isEmpty() || !header.text.trimmed().startsWith('{')) {
        return { };
    }
    const auto document = QJsonDocument::fromJson(header.text.toUtf8());
    return document.isObject() ? header.text : QString { };
}

QStringList Script::header_errors(QString const& source) const {
    QStringList errors;
    QVector<ScriptProperty> properties;
    QString title;
    QStringList descriptions;
    parse_script_header(source, errors, properties, title, descriptions);
    return errors;
}

QString Script::parameter_error(QString const& json) const {
    const auto document = QJsonDocument::fromJson(json.toUtf8());
    if (!document.isObject()) return tr("Invalid parameter definition.");
    return parse_json_property(document.object()).error;
}

bool Script::save_to(QUrl path, QString code) {
    auto file = QSaveFile(path.toLocalFile());

    if (!file.open(QFile::WriteOnly)) {
        qCritical() << Q_FUNC_INFO << "Unable to open write path " << path;
        return false;
    }

    {
        auto stream = QTextStream(&file);

        stream << code;

        stream.flush();
    }

    if (!file.commit()) {
        qCritical() << Q_FUNC_INFO << "Unable to commit write " << path;
        return false;
    }

    return true;
}

} // namespace SolTrace::GUI::Scripting
