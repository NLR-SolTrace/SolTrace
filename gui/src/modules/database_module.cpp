#include "database_module.h"
#include "support/asynctask.h"
#include "support/math_utility.h"
#include "support/result.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTimer>
#include <QWindow>
#include <QtConcurrent/qtconcurrentrun.h>
#include <QtCore/qfileinfo.h>
#include <QtCore/qfuturewatcher.h>
#include <QtGlobal>

#include <exception>
#include <nlohmann/json.hpp>
#include <utility>

namespace SolTrace::GUI::App {

namespace {

QString import_name_filter() {
    return DatabaseModule::tr("SolTrace Files (*.stinput *.json)") +
           QStringLiteral(";;") + DatabaseModule::tr("All Files (*)");
}

constexpr qsizetype MAX_RECENT_FILE_COUNT = 5;
constexpr auto      LAST_SAVE_FOLDER = "save_file_history/last_selected_folder";

bool has_supported_file_suffix(QFileInfo const& file) {
    auto const suffix = file.suffix();
    return suffix.compare(QStringLiteral("stinput"), Qt::CaseInsensitive) ==
               0 ||
           suffix.compare(QStringLiteral("json"), Qt::CaseInsensitive) == 0;
}

QString wasm_temp_import_template(QString const& file_name) {
    auto suffix = QFileInfo(file_name).suffix();
    if (suffix.isEmpty()) { suffix = QStringLiteral("stinput"); }

    return QDir::tempPath() + QStringLiteral("/soltrace-import-XXXXXX.") +
           suffix;
}

#if defined(Q_OS_WASM) && !defined(__EMSCRIPTEN_PTHREADS__)
struct DirectTaskControl : TaskControl {
    void suspendIfRequested() const override { }
    bool cancelRequested() const override { return false; }

    void setProgressValue(int) const override { }
    void setProgressValueAndText(int, QString) const override { }
};
#endif

} // namespace

RecentFileModel::RecentFileModel(QObject* parent)
    : StructModelAdapter(parent) { }

QStringList RecentFileModel::urls() const {
    QStringList result;
    result.reserve(rowCount());

    for (auto const& record : *this) {
        result.push_back(record.url);
    }

    return result;
}

void RecentFileModel::reset_urls(QStringList const& urls) {
    QVector<RecentFileRecord> records;
    records.reserve(urls.size());

    for (auto const& url : urls) {
        records.push_back(RecentFileRecord { .url = url });
    }

    store_reset(std::move(records));
}

static Support::Result<LoadedFile, LoadFileFailed>
load_file(Support::TaskControl&          control,
          QString                        fname,
          SolTrace::GUI::Data::Database* new_db) {

    // Take control of that free pointer...
    std::unique_ptr<SolTrace::GUI::Data::Database> destination(new_db);

    const auto display_name = QFileInfo(destination->name()).fileName();
    auto fail = [&](QString const& reason, QString const& diagnostic = QString()) {
        qWarning() << "Scene load failed" << fname
                   << (diagnostic.isEmpty() ? reason : diagnostic);
        auto detail = reason.simplified();
        constexpr qsizetype detail_limit = 180;
        if (detail.size() > detail_limit) {
            detail = detail.left(detail_limit - 1) + QChar(0x2026);
        }
        return Support::return_failure(
            DatabaseModule::tr("Could not load “%1”. %2")
                .arg(display_name, detail));
    };

    QString stage = DatabaseModule::tr("opening the file");

    try {
        if (fname.isEmpty()) {
            return fail(DatabaseModule::tr("Choose a local scene file."));
        }
        const QFileInfo file(fname);
        if (!file.exists()) {
            return fail(DatabaseModule::tr("File not found."));
        }
        if (!file.isFile()) {
            return fail(DatabaseModule::tr("The location is not a file."));
        }
        if (!has_supported_file_suffix(file)) {
            return fail(DatabaseModule::tr("Choose a .json or .stinput scene file."));
        }

        QFile readable_file(fname);
        if (!readable_file.open(QIODevice::ReadOnly)) {
            return fail(readable_file.errorString());
        }
        if (readable_file.size() == 0) {
            return fail(DatabaseModule::tr("The file is empty."));
        }
        readable_file.close();

        auto new_data = std::make_shared<SD::SimulationData>();
        stage = DatabaseModule::tr("reading scene data");

        const bool legacy_import = file.suffix().compare(
            QStringLiteral("stinput"), Qt::CaseInsensitive) == 0;
        if (legacy_import) {
            std::string error;
            if (!new_data->import_from_file(fname.toStdString(), error)) {
                return fail(QString::fromStdString(error));
            }
        } else {
            new_data->import_json_file(fname.toStdString());
        }

        ASYNC_TASK_SYNC_POINT(control);

        stage = DatabaseModule::tr("importing content");

        destination->import(*new_data, legacy_import, &control);

        stage = DatabaseModule::tr("finalizing");

        // We cannot store non-copy types into Qt types, sigh.

        ASYNC_TASK_SYNC_POINT(control);

        return LoadedFile {
            .provenance = fname,
            .ptr        = std::move(destination),
        };
    } catch (nlohmann::ordered_json::parse_error const& e) {
        const auto diagnostic = QString::fromUtf8(e.what());
        static const QRegularExpression location(
            QStringLiteral(R"(at line (\d+), column (\d+))"));
        const auto match = location.match(diagnostic);
        return fail(match.hasMatch()
                        ? DatabaseModule::tr("Invalid JSON at line %1, column %2.")
                              .arg(match.captured(1), match.captured(2))
                        : DatabaseModule::tr("Invalid JSON near byte %1.").arg(e.byte),
                    diagnostic);
    } catch (nlohmann::ordered_json::exception const& e) {
        const auto diagnostic = QString::fromUtf8(e.what());
        const auto prefix_end = diagnostic.indexOf(QStringLiteral("] "));
        return fail(prefix_end >= 0 ? diagnostic.mid(prefix_end + 2) : diagnostic,
                    diagnostic);
    } catch (std::exception const& e) {
        return fail(QString::fromUtf8(e.what()));
    } catch (...) {
        return fail(DatabaseModule::tr("Unexpected error while %1.").arg(stage));
    }
}

QUrl DatabaseModule::examples_folder() const {
    QDir appDir(QCoreApplication::applicationDirPath());
#ifdef Q_OS_MACOS
    appDir.cdUp(); // Contents/
    appDir.cd("Resources/examples");
#else
    QDir installedExamples(appDir);
    installedExamples.cdUp();
    if (installedExamples.cd("share/SolTrace/assets/examples")) {
        return QUrl::fromLocalFile(installedExamples.absolutePath());
    }

    appDir.cd("examples"); // Local build tree fallback.
#endif
    return QUrl::fromLocalFile(appDir.absolutePath());
}

void DatabaseModule::file_ready(QUrl, LoadedFile result) {
    if (!result.ptr) {
        set_load_status(tr("Load canceled"));
    } else {
        set_load_progress(95);
        set_load_status(tr("Opening scene…"));

        // Set owner for ptr...

        auto* database = result.ptr.release();

        database->setParent(this);
        database->set_modified(false);
        store_push_append({ .database = database });

        // The loaded scene is already selected by rowsInserted.
        if (m_startup_scene) {
            for (int row = 0; row < rowCount(); ++row) {
                if (get_at(row)->database == m_startup_scene) {
                    delete_db_at_index(row);
                    break;
                }
            }
        }

        set_load_progress(100);
        set_load_status(tr("Scene loaded"));
        notify(Support::ANotification::info(
            DatabaseModule::tr("Loaded scene: %1").arg(database->name())));
    }

    set_is_loading(false);
}

void DatabaseModule::file_failed(QUrl, LoadFileFailed reason) {
    set_load_status(tr("Load failed"));
    emit this->notify(reason.notification);
    set_is_loading(false);
}

void DatabaseModule::load_url(QUrl url, QString name_override) {
    if (is_loading()) {
        emit notify(Support::ANotification::warning(DatabaseModule::tr(
            "A file is already loading. Please wait for it to finish.")));
        return;
        // emit cancel_current_load(QPrivateSignal {});
    }

    set_is_loading(false);

    auto new_source = url;

    if (new_source.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "new database";

        if (name_override.isEmpty()) name_override = "Untitled";

        this->store_push_append(DatabaseRecord {
            .database = new SolTrace::GUI::Data::Database(name_override, this),
        });

        return;
    }

    qDebug() << Q_FUNC_INFO << new_source;

    set_load_progress(0);
    set_load_status(tr("Reading scene…"));
    set_is_loading(true);

    auto fname = url.fileName();

    if (!name_override.isEmpty()) { fname = name_override; }

    if (fname.isEmpty()) { fname = "Untitled"; }

    // Now we have to do this in this round about way. If we have the thread
    // create the the database, there is no clean way to migrate it to our
    // thread. Setting parent, and setting current thread do not cut it.
    // Therefore we create it here, and send it to the thread for mutation.
    // Since there is nothing listening to signals, and the thread is the only
    // one with control of the database, this is essentially safe.

    // This also gets tricky, as we can't just wrap this in a shared pointer or
    // unique pointer and send it off to the async task, which takes copies.
    // So we just do a raw new, NOT giving it a parent, and immediately send it
    // to the task, which then wraps it.
    auto ptr = new SolTrace::GUI::Data::Database(fname);

#if defined(Q_OS_WASM) && !defined(__EMSCRIPTEN_PTHREADS__)
    auto local_path = new_source.toLocalFile();
    QTimer::singleShot(0, this, [this, url, local_path, ptr]() {
        DirectTaskControl control;
        auto              result = load_file(control, local_path, ptr);

        if (result) {
            file_ready(url, std::move(result.get_success()));
        } else {
            file_failed(url, std::move(result.get_failure()));
        }
    });
#else
    auto task = launch_async_task<LoadedFile, LoadFileFailed>(
        url,
        this,
        &DatabaseModule::file_ready,
        &DatabaseModule::file_failed,
        load_file,
        new_source.toLocalFile(),
        std::move(ptr));

    connect(task,
            &Support::AsyncTaskBase::progress,
            this,
            &DatabaseModule::set_load_progress);
    connect(task,
            &Support::AsyncTaskBase::progress_status,
            this,
            &DatabaseModule::set_load_status);
    connect(this,
            &DatabaseModule::cancel_current_load,
            task,
            &Support::AsyncTaskBase::cancel);
#endif
}

void DatabaseModule::load_new() {
    load_url(QUrl());
}

void DatabaseModule::create_startup_scene() {
    if (rowCount() != 0 || is_loading()) return;

    load_new();
    auto const* record = get_at(0);
    if (!record || !record->database || record->database->modified()) return;

    auto* const database = record->database.data();
    m_startup_scene      = database;
    connect(
        database, &Data::Database::modified_changed, this, [this, database] {
            // Keep edited scenes even after a save clears the dirty flag.
            if (m_startup_scene == database && database->modified()) {
                m_startup_scene.clear();
            }
        });
}

bool DatabaseModule::open_file_dialog() {
#ifndef Q_OS_WASM
    return false;
#else
    if (is_loading()) {
        emit notify(Support::ANotification::warning(DatabaseModule::tr(
            "A file is already loading. Please wait for it to finish.")));
        return true;
    }

    QFileDialog::getOpenFileContent(
        import_name_filter(),
        [this](QString const& file_name, QByteArray const& content) {
            if (file_name.isEmpty()) { return; }

            QTemporaryFile file(wasm_temp_import_template(file_name));
            file.setAutoRemove(false);

            if (!file.open()) {
                emit notify(Support::ANotification::error(
                    DatabaseModule::tr(
                        "Could not create a temporary import file: %1")
                        .arg(file.errorString())));
                return;
            }

            auto const bytes_written = file.write(content);
            if (bytes_written != content.size()) {
                emit notify(Support::ANotification::error(
                    DatabaseModule::tr("Could not stage the selected file: %1")
                        .arg(file.errorString())));
                return;
            }

            auto const temp_path = file.fileName();
            file.close();

            load_url(QUrl::fromLocalFile(temp_path),
                     QFileInfo(file_name).fileName());
        });

    return true;
#endif
}

DatabaseModule::DatabaseModule(QObject* parent)
    : StructModelAdapter { parent }, m_recent_files(new RecentFileModel(this)) {

    QSettings settings;
    settings.beginGroup(QStringLiteral("file_history"));
    auto const stored_recent_files =
        settings.value(QStringLiteral("recent_files"));
    settings.endGroup();

    auto recent_files = stored_recent_files.toStringList();
    if (recent_files.isEmpty()) {
        for (auto const& value : stored_recent_files.toList()) {
            recent_files.push_back(value.toString());
        }
    }
    recent_files.removeAll(QString());
    recent_files.removeDuplicates();
    if (recent_files.size() > MAX_RECENT_FILE_COUNT) {
        recent_files = recent_files.first(MAX_RECENT_FILE_COUNT);
    }
    m_recent_files->reset_urls(recent_files);

    connect(this,
            &DatabaseModule::rowsInserted,
            this,
            [this](QModelIndex const& parent, int first, int last) {
                set_current(first);
            });
}

bool DatabaseModule::validate_file(QUrl url) const {
    if (!url.isLocalFile()) return false;

    QFileInfo const file(url.toLocalFile());
    return file.isFile() && file.isReadable() &&
           has_supported_file_suffix(file);
}

void DatabaseModule::save_recent_files() const {
    QSettings settings;
    settings.beginGroup(QStringLiteral("file_history"));
    settings.setValue(QStringLiteral("recent_files"), m_recent_files->urls());
    settings.endGroup();
}

void DatabaseModule::add_recent_file(QUrl url) {
    if (!validate_file(url)) return;

    auto const normalized_url =
        QUrl::fromLocalFile(QFileInfo(url.toLocalFile()).absoluteFilePath())
            .toString();
    auto recent_files = m_recent_files->urls();

    recent_files.removeAll(normalized_url);
    recent_files.prepend(normalized_url);

    if (recent_files.size() > MAX_RECENT_FILE_COUNT) {
        recent_files = recent_files.first(MAX_RECENT_FILE_COUNT);
    }

    m_recent_files->reset_urls(recent_files);
    save_recent_files();
}

void DatabaseModule::clear_recent_files() {
    m_recent_files->reset_urls({ });
    save_recent_files();
}

bool DatabaseModule::set_current(int index) {
    auto db = this->get_at(index);

    if (!db) return false;

    set_current_database(db->database);

    return true;
}

static bool save_common(SolTrace::GUI::Data::Database& source,
                        QString                        path,
                        DatabaseModule&                notification,
                        bool                           emit_success = true) {
    auto result = source.export_to_simdata();

    if (!result) {
        emit notification.notify(Support::ANotification::error(
            DatabaseModule::tr(
                "Unable to save database. An error occurred while "
                "packing content: %1")
                .arg(result.get_failure())));
        return false;
    }

    auto pack = result.get_success();

    try {
        pack->data->export_json_file(path.toStdString());
    } catch (std::exception const& ex) {
        emit notification.notify(Support::ANotification::error(
            DatabaseModule::tr(
                "An exception occurred while trying to save content: %1")
                .arg(ex.what())));

        return false;
    }

    source.set_modified(false);

    if (emit_success) {
        emit notification.notify(Support::ANotification::info(
            DatabaseModule::tr("File successfully saved.")));
    }
    if (!pack->material_warning.isEmpty()) {
        emit notification.notify(
            Support::ANotification::warning(pack->material_warning));
    }

    return true;
}

void DatabaseModule::save_db_at_index(int index, QUrl path) {
    auto db = this->get_at(index);

    if (!db or !db->database) {
        notify(Support::ANotification::error(DatabaseModule::tr(
            "An internal error was encountered trying to save the scene.")));
        return;
    }

    save_common(*(db->database), path.toLocalFile(), *this);
}

void DatabaseModule::save_current(QUrl path) {
    if (!m_current_database) {
        notify(Support::ANotification::error(DatabaseModule::tr(
            "An internal error was encountered trying to save the scene.")));
        return;
    }

    save_common(*m_current_database, path.toLocalFile(), *this);
}

bool DatabaseModule::export_current_json(QString path) {
    if (!m_current_database) {
        notify(Support::ANotification::error(DatabaseModule::tr(
            "An internal error was encountered trying to save the scene.")));
        return false;
    }

    return save_common(*m_current_database, std::move(path), *this);
}

QString DatabaseModule::suggested_save_filename() const {
    static QRegularExpression const scene_suffix(
        QStringLiteral(R"((?:\.(?:json|stinput))+$)"),
        QRegularExpression::CaseInsensitiveOption);
    static QRegularExpression const invalid_characters(
        QStringLiteral(R"([<>:"/\\|?*\x00-\x1f\x7f])"));
    static QRegularExpression const trailing_dots_or_spaces(
        QStringLiteral(R"([.\s]+$)"));
    static QRegularExpression const windows_device_name(
        QStringLiteral(
            R"(^(?:CON|PRN|AUX|NUL|(?:COM|LPT)[1-9\x{B9}\x{B2}\x{B3}]) *(?:\.|$))"),
        QRegularExpression::CaseInsensitiveOption);

    auto name = m_current_database ? m_current_database->name() : QString();
    name      = name.trimmed();
    name.remove(trailing_dots_or_spaces);
    name.remove(scene_suffix);
    name.remove(trailing_dots_or_spaces);
    name.replace(invalid_characters, QStringLiteral("_"));

    if (name.isEmpty()) name = QStringLiteral("Untitled");
    if (windows_device_name.match(name).hasMatch()) name.prepend(u'_');

    return name + QStringLiteral(".json");
}

QUrl DatabaseModule::suggested_save_url(QUrl const& folder) const {
    auto path = folder.toLocalFile();
    if (path.isEmpty() || !QDir(path).exists()) {
        path =
            QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (path.isEmpty() || !QDir(path).exists()) path = QDir::homePath();
    }

    return QUrl::fromLocalFile(
        QDir(path).absoluteFilePath(suggested_save_filename()));
}

void DatabaseModule::save_current_dialog() {
    if (!m_current_database) {
        notify(Support::ANotification::error(DatabaseModule::tr(
            "An internal error was encountered trying to save the scene.")));
        return;
    }

#ifndef Q_OS_WASM
    auto const  folder     = QSettings().value(LAST_SAVE_FOLDER).toUrl();
    auto const  suggestion = suggested_save_url(folder);
    auto* const dialog     = new QFileDialog;
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(tr("Save Scene"));
    dialog->setAcceptMode(QFileDialog::AcceptSave);
    dialog->setFileMode(QFileDialog::AnyFile);
    dialog->setNameFilter(tr("JSON files (*.json)"));
    dialog->setDefaultSuffix(QStringLiteral("json"));
    dialog->setDirectory(QFileInfo(suggestion.toLocalFile()).absolutePath());
    dialog->selectFile(suggestion.fileName());

    if (auto* const parent = QGuiApplication::focusWindow()) {
        dialog->winId();
        dialog->windowHandle()->setTransientParent(parent);
    }

    connect(dialog,
            &QFileDialog::fileSelected,
            this,
            [this, database = m_current_database](QString const& path) {
                if (database && save_common(*database, path, *this)) {
                    QSettings().setValue(
                        LAST_SAVE_FOLDER,
                        QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
                }
            });
    dialog->open();
#else
    QTemporaryFile file(QDir::tempPath() +
                        QStringLiteral("/soltrace-export-XXXXXX.json"));
    file.setAutoRemove(true);

    if (!file.open()) {
        emit notify(Support::ANotification::error(
            DatabaseModule::tr("Could not create a temporary export file: %1")
                .arg(file.errorString())));
        return;
    }

    auto const temp_path = file.fileName();
    file.close();

    if (!save_common(
            *m_current_database, temp_path, *this, false /* emit_success */)) {
        return;
    }

    QFile exported_file(temp_path);
    if (!exported_file.open(QIODevice::ReadOnly)) {
        emit notify(Support::ANotification::error(
            DatabaseModule::tr("Could not read the exported scene: %1")
                .arg(exported_file.errorString())));
        return;
    }

    auto const content = exported_file.readAll();
    QFileDialog::saveFileContent(content, suggested_save_filename());

    emit notify(Support::ANotification::info(
        DatabaseModule::tr("File successfully saved.")));
#endif
}

void DatabaseModule::delete_db_at_index(int index) {
    auto const* record = get_at(index);
    if (!record || !record->database) return;

    auto* const database_to_delete = record->database.data();
    if (m_startup_scene == database_to_delete) m_startup_scene.clear();

    auto const deleting_current =
        !m_current_database || database_to_delete == m_current_database;

    if (rowCount() == 1) {
        // Keep a valid database selected throughout deletion. rowsInserted
        // selects the newly-created database before the old row is removed.
        load_new();
    } else if (deleting_current) {
        // Select an adjacent row while indices still refer to the pre-removal
        // model. For the first row that means its successor; otherwise use the
        // predecessor.
        set_current(index == 0 ? 1 : index - 1);
    }

    store_push_remove(index, 1);
    database_to_delete->deleteLater();
}

void DatabaseModule::append_new(QString new_name) {
    load_url({ }, new_name);
}

bool DatabaseModule::append_clone(
    SolTrace::GUI::Data::SimulationResultPtr result) {
    if (!result || !result->database) {
        emit notify(Support::ANotification::warning(DatabaseModule::tr(
            "Select a simulation result before creating an editable copy.")));
        return false;
    }

    auto clone_name = result->database->name() + " Copy";
    auto clone      = result->database->clone(clone_name, this);
    if (!clone) {
        emit notify(Support::ANotification::error(DatabaseModule::tr(
            "Could not create an editable copy of this result.")));
        return false;
    }

    this->store_push_append(DatabaseRecord {
        .database = clone,
    });
    emit notify(Support::ANotification::info(
        DatabaseModule::tr("Created editable scene: %1").arg(clone_name)));

    return true;
}

QUrl DatabaseModule::default_example() const {
    auto path =
        examples_folder().toLocalFile() + "/" + m_default_example_filename;
    return QUrl::fromLocalFile(path);
}

} // namespace SolTrace::GUI::App
