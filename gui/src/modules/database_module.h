#pragma once

#include "data/database.h"
#include "data/simulationresult.h"
#include "support/notification.h"
#include "support/qt_helpers.h"
#include "support/structmodel.h"

#include <QObject>
#include <QPointer>
#include <QUrl>

#include <variant>

namespace SolTrace::GUI::App {

/// One open database shown in the load/start workflow.
struct DatabaseRecord {
    QPointer<SolTrace::GUI::Data::Database> database;

    RECORD_META(DatabaseRecord, SM_EXPOSE_RO(database), );
};

/// One persisted file URL exposed to QML's recent-files menu.
struct RecentFileRecord {
    QString url;

    RECORD_META(RecentFileRecord, SM_EXPOSE_RO(url), );
};

/// Shared recent-files model with a role name that does not conflict with QML
/// controls' final properties.
class RecentFileModel : public Support::StructModelAdapter<RecentFileRecord> {
    Q_OBJECT

public:
    explicit RecentFileModel(QObject* parent = nullptr);

    QStringList urls() const;
    void        reset_urls(QStringList const& urls);
};

/// Successful result from asynchronous database loading.
struct LoadedFile {
    // TODO: Store this in the DB
    QString                                        provenance = { };
    std::unique_ptr<SolTrace::GUI::Data::Database> ptr;
};

/// Failed database load result packaged as a user notification.
struct LoadFileFailed {
    Support::ANotification notification;

    LoadFileFailed(QString message)
        : notification(Support::ANotification::error(message)) { }
};

/// QML-facing controller for opening, saving, creating, and switching
/// databases.
///
/// The model rows represent open databases. The module owns loaded database
/// instances and exposes the selected one through current_database.
class DatabaseModule : public Support::StructModelAdapter<DatabaseRecord> {
    Q_OBJECT
    QML_ELEMENT

    QOBJECT_WRITABLE_PROPERTY(SolTrace::GUI::Data::Database, current_database)
    QOBJECT_READONLY_PROPERTY(RecentFileModel, recent_files)
    Q_PROPERTY(QUrl examples_folder READ examples_folder CONSTANT)
    Q_WRITABLE_PROPERTY(QString,
                        default_example_filename,
                        "Power-tower-surround_singlefacet.json")
    Q_PROPERTY(QUrl default_example READ default_example)

    QUrl examples_folder() const;
    QUrl default_example() const;

    Q_WRITABLE_PROPERTY(bool, is_loading, false)
    Q_READONLY_PROPERTY(int, load_progress)
    Q_READONLY_PROPERTY(QString, load_status)

    void file_ready(QUrl, LoadedFile);
    void file_failed(QUrl, LoadFileFailed);
    void save_recent_files() const;

public:
    DatabaseModule(QObject* parent = nullptr);

    /// Create the initial blank scene, which can be discarded if untouched.
    void create_startup_scene();

    /// Suggest a JSON path for the current scene in the given save folder.
    QUrl suggested_save_url(QUrl const& folder) const;

public slots:
    /// Open a native file picker and load the selected SolTrace input file.
    bool open_file_dialog();

    /// Open a native file picker and save the current database.
    void save_current_dialog();

    /// Load a database from a URL. name_override is used for display only.
    void load_url(QUrl, QString name_override = "");

    /// Check whether a URL names a readable local SolTrace input file.
    bool validate_file(QUrl url) const;

    /// Move a valid file to the front of the persisted recent-files list.
    void add_recent_file(QUrl url);

    /// Remove every entry from the persisted recent-files list.
    void clear_recent_files();

    /// Replace the current selection with a new blank database.
    void load_new();

    /// Select the open database at model row index.
    bool set_current(int);

    /// Save a specific open database to path.
    void save_db_at_index(int, QUrl);

    /// Save current_database to path.
    void save_current(QUrl path);

    /// Export current_database to a JSON file path.
    bool export_current_json(QString path);

    /// Remove the database at index from the open database list.
    void delete_db_at_index(int index);

    /// Add a new blank database to the open database list.
    void append_new(QString);

    /// Clone a simulation result into an editable database.
    bool append_clone(SolTrace::GUI::Data::SimulationResultPtr);

signals:
    void notify(SolTrace::GUI::Support::ANotification);
    void cancel_current_load(QPrivateSignal);

private:
    QString suggested_save_filename() const;

    QPointer<Data::Database> m_startup_scene;
};

} // namespace SolTrace::GUI::App
