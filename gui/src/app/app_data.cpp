#include "app/app_data.h"

#include "app/app_settings.h"
#include "app_build_info.h"

#include <QClipboard>
#include <QGuiApplication>

namespace SolTrace::GUI::App {

static QString build_info_string() {
    auto tag = BuildInfo::git_tag[0] == '\0'
                   ? QStringLiteral("(none)")
                   : QString::fromUtf8(BuildInfo::git_tag);

    return QStringLiteral("SolTrace build\n"
                          "Version: %1\n"
                          "Commit: %2\n"
                          "Describe: %3\n"
                          "Branch: %4\n"
                          "Tag: %5\n"
                          "Dirty: %6\n"
                          "Prerelease: %7")
        .arg(QString::fromUtf8(BuildInfo::version),
             QString::fromUtf8(BuildInfo::git_commit),
             QString::fromUtf8(BuildInfo::git_describe),
             QString::fromUtf8(BuildInfo::git_branch),
             tag,
             QString::fromUtf8(BuildInfo::git_dirty),
             BuildInfo::is_prerelease ? QStringLiteral("true")
                                      : QStringLiteral("false"));
}

void AppData::reset_all_settings() {
    AppSettings::clear_session();
    AppSettings::load_session(*this);
    emit notification(
        Support::ANotification::info(tr("Settings reset to defaults.")));
}

AppData* AppData::create(QQmlEngine* qmlEngine, QJSEngine*) {
    return new AppData(nullptr, qmlEngine, "");
}

AppData::AppData(QObject*       parent,
                 QQmlEngine*    engine,
                 const QString& documentation_directory)
    : m_log_list(current_log_list()),
      m_color_maps(new SolTrace::GUI::Data::ColorMapModel(this)),
      m_file_source(new DatabaseModule(this)),
      m_docs(new DocumentationModule(this, AppSettings::startup_locale())),
      m_sun(new SunModule(this)),
      m_materials(new MaterialsModule(this)),
      m_layout(new LayoutModule(this)),
      m_view(new ViewModule(this)),
      m_simulation(new SimulationModule(this)),
      m_intersections(new IntersectionsModule(this)),
      m_flux(new FluxModule(engine, this)),
      m_ray_volume(new RayVolumeModule(m_simulation, this)),
      m_exporter(new ExportModule(this)),
      m_script(new Scripting::Script(this)) {

    set_current_version_info(
        QString("%1 %2").arg(BuildInfo::version).arg(BuildInfo::git_commit));
    set_current_build_info(build_info_string());
    set_is_prerelease(BuildInfo::is_prerelease);


    connect(m_file_source,
            &DatabaseModule::current_database_value_changed,
            this,
            &AppData::set_current_database);

    connect(
        m_file_source, &DatabaseModule::notify, this, &AppData::notification);

    connect(
        m_simulation, &SimulationModule::notify, this, &AppData::notification);

    connect(m_layout, &LayoutModule::notify, this, &AppData::notification);

    connect(m_sun, &SunModule::notify, this, &AppData::notification);

    connect(m_flux, &FluxModule::notify, this, &AppData::notification);
    connect(m_ray_volume, &RayVolumeModule::notify, this, &AppData::notification);

    connect(m_exporter, &ExportModule::notify, this, &AppData::notification);

    connect(m_script, &Scripting::Script::notify, this, &AppData::notification);

    connect(this,
            &AppData::current_database_value_changed,
            this,
            &AppData::new_database);

    connect(this,
            &AppData::new_database,
            m_simulation,
            &SimulationModule::set_current_database);

    connect(
        this, &AppData::new_database, m_sun, &SunModule::set_current_database);

    connect(this,
            &AppData::new_database,
            m_materials,
            &MaterialsModule::set_current_database);

    connect(this,
            &AppData::new_database,
            m_layout,
            &LayoutModule::set_current_database);

    connect(m_simulation,
            &SimulationModule::new_results,
            this,
            &AppData::new_results);

    connect(this,
            &AppData::new_database,
            m_script,
            &Scripting::Script::set_database);

    m_script->set_services(m_file_source, m_simulation, m_flux);

    connect(qApp, &QCoreApplication::aboutToQuit, this, [this] {
        AppSettings::save_session(*this);
    });

    connect(this,
            &AppData::new_results,
            m_intersections,
            &IntersectionsModule::set_results);

    connect(this, &AppData::new_results, m_flux, &FluxModule::set_results);
    connect(this, &AppData::new_results, m_ray_volume, &RayVolumeModule::set_results);

    connect(
        this, &AppData::new_results, m_exporter, &ExportModule::set_results);

    connect(m_flux->pending_flux_maps(),
            &SolTrace::GUI::Data::PendingFluxMapModel::map_count_changed,
            m_exporter,
            &ExportModule::flux_map_count_changed);

    connect(m_simulation,
            &SimulationModule::edit_result_copy_requested,
            this,
            [this](SolTrace::GUI::Data::SimulationResultPtr result) {
                if (!m_file_source->append_clone(result)) return;

                m_view->set_workflow_phase(ViewModule::WorkflowPhase::Simulate);
                m_view->set_simulation_content_view(false);
            });

    AppSettings::load_session(*this);
    connect(this, &AppData::language_preference_changed, this, [this] {
        AppSettings::save_language_preference(*this);
    });

    m_file_source->create_startup_scene();
}

void AppData::copy_build_info_to_clipboard() {
    QGuiApplication::clipboard()->setText(current_build_info());
    emit notification(
        Support::ANotification::info(tr("Copied build info to clipboard.")));
}

void AppData::copy_text_to_clipboard(QString text) {
    QGuiApplication::clipboard()->setText(std::move(text));
}

AppData::~AppData() {
    AppSettings::save_session(*this);
}

} // namespace SolTrace::GUI::App
