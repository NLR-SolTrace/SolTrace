#include "modules/database_module.h"

#include "simulation_data.hpp"

#include <gtest/gtest.h>

#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>

#include <filesystem>
#include <vector>

namespace
{

namespace SD   = SolTrace::Data;
namespace App  = SolTrace::GUI::App;
namespace Data = SolTrace::GUI::Data;

using namespace SolTrace::GUI::Support;

std::filesystem::path simple_test_case_path()
{
    return std::filesystem::path(SOLTRACE_REPO_ROOT) /
           "gui/assets/examples/legacy_stinput/simple_test_case.stinput";
}

QUrl simple_test_case_url()
{
    return QUrl::fromLocalFile(
        QString::fromStdString(simple_test_case_path().string()));
}

bool wait_for_load(App::DatabaseModule& module)
{
    if (!module.is_loading()) return true;

    QEventLoop loop;
    QObject::connect(&module,
                     &App::DatabaseModule::is_loading_changed,
                     &loop,
                     &QEventLoop::quit);
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);
    loop.exec();
    return !module.is_loading();
}

} // namespace

TEST(DatabaseModuleSave, SuggestsPortableJsonNamesForTheCurrentScene)
{
    App::DatabaseModule module;
    QTemporaryDir       temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    auto const folder = QUrl::fromLocalFile(temp_dir.path());

    module.append_new(QStringLiteral("North Field.stinput"));
    module.append_new(QStringLiteral("South Field.JSON."));
    EXPECT_EQ(module.suggested_save_url(folder).toLocalFile(),
              temp_dir.filePath(QStringLiteral("South Field.json")));
    ASSERT_TRUE(module.set_current(0));
    EXPECT_EQ(module.suggested_save_url(folder).toLocalFile(),
              temp_dir.filePath(QStringLiteral("North Field.json")));

    auto* const scene = module.current_database();
    scene->set_name(QStringLiteral("  Field #2 / 50%: Test?.  "));
    auto const suggestion = module.suggested_save_url(folder);
    EXPECT_EQ(suggestion.toLocalFile(),
              temp_dir.filePath(QStringLiteral("Field #2 _ 50%_ Test_.json")));
    EXPECT_TRUE(suggestion.fragment().isEmpty());

    scene->set_name(QStringLiteral("NUL.scene"));
    EXPECT_EQ(module.suggested_save_url(folder).fileName(),
              QStringLiteral("_NUL.scene.json"));

    scene->set_name(QStringLiteral("   "));
    EXPECT_EQ(module.suggested_save_url(folder).fileName(),
              QStringLiteral("Untitled.json"));
}

TEST(DatabaseModuleSave, SaveCurrentWritesLoadableSceneFileAndNotifies)
{
    App::DatabaseModule        module;
    std::vector<ANotification> notifications;

    QObject::connect(&module,
                     &App::DatabaseModule::notify,
                     [&notifications](ANotification notification)
                     { notifications.push_back(notification); });

    module.load_url(QUrl(), QStringLiteral("save-test"));

    ASSERT_EQ(module.rowCount(), 1);
    ASSERT_NE(module.current_database(), nullptr);

    SD::SimulationData source;
    ASSERT_TRUE(source.import_from_file(simple_test_case_path().string()));
    module.current_database()->import(source, false, nullptr);
    EXPECT_TRUE(module.current_database()->modified());

    QTemporaryDir temp_dir;
    ASSERT_TRUE(temp_dir.isValid());

    auto const save_path =
        temp_dir.filePath(QStringLiteral("saved_scene.json"));
    module.save_current(QUrl::fromLocalFile(save_path));
    EXPECT_FALSE(module.current_database()->modified());

    QFileInfo const saved_file(save_path);
    ASSERT_TRUE(saved_file.isFile());
    EXPECT_GT(saved_file.size(), 0);

    SD::SimulationData saved;
    ASSERT_NO_THROW(saved.import_json_file(save_path.toStdString()));
    EXPECT_EQ(saved.get_number_of_ray_sources(),
              source.get_number_of_ray_sources());
    EXPECT_EQ(saved.get_number_of_elements(), source.get_number_of_elements());

    ASSERT_FALSE(notifications.empty());
    auto const& last_notification = notifications.back();
    EXPECT_EQ(last_notification.type, ANotification::INFO);
    EXPECT_EQ(last_notification.message,
              QStringLiteral("File successfully saved."));
}

TEST(DatabaseModified, TracksPersistentContentButNotSelection)
{
    Data::Database database(QStringLiteral("modified-test"));
    EXPECT_FALSE(database.modified());

    auto const entity = database.create();
    database.identity.set(
        entity, Data::IdentityComponent { .name = QStringLiteral("Element") });
    EXPECT_TRUE(database.modified());

    database.set_modified(false);
    database.select(Data::Entity(entity));
    EXPECT_FALSE(database.modified());

    database.set_name(QStringLiteral("renamed"));
    EXPECT_TRUE(database.modified());
}

TEST(DatabaseModuleDelete, SelectsAnotherDatabaseWhenDeletingCurrent)
{
    App::DatabaseModule module;
    module.append_new(QStringLiteral("first"));
    module.append_new(QStringLiteral("second"));

    ASSERT_TRUE(module.set_current(0));
    auto* const second = module.get_at(1)->database.data();

    module.delete_db_at_index(0);

    ASSERT_EQ(module.rowCount(), 1);
    EXPECT_EQ(module.current_database(), second);
    EXPECT_EQ(module.get_at(0)->database.data(), second);
}

TEST(DatabaseModuleDelete, ReplacesLastDatabaseWithBlank)
{
    App::DatabaseModule module;
    module.append_new(QStringLiteral("only"));
    auto* const deleted = module.current_database();

    module.delete_db_at_index(0);

    ASSERT_EQ(module.rowCount(), 1);
    ASSERT_NE(module.current_database(), nullptr);
    EXPECT_NE(module.current_database(), deleted);
    EXPECT_EQ(module.current_database()->name(), QStringLiteral("Untitled"));
    EXPECT_EQ(module.get_at(0)->database.data(), module.current_database());
}

TEST(DatabaseModuleLoad, RemovesOnlyTheUntouchedStartupScene)
{
    App::DatabaseModule module;
    module.create_startup_scene();
    ASSERT_EQ(module.rowCount(), 1);
    ASSERT_NE(module.current_database(), nullptr);
    EXPECT_FALSE(module.current_database()->modified());

    module.load_new();
    auto* const manual_scene = module.current_database();
    ASSERT_EQ(module.rowCount(), 2);
    ASSERT_NE(manual_scene, nullptr);
    EXPECT_EQ(manual_scene->name(), QStringLiteral("Untitled"));

    module.load_url(simple_test_case_url());
    ASSERT_TRUE(wait_for_load(module));

    ASSERT_EQ(module.rowCount(), 2);
    EXPECT_EQ(module.get_at(0)->database.data(), manual_scene);
    ASSERT_NE(module.current_database(), nullptr);
    EXPECT_EQ(module.get_at(1)->database.data(), module.current_database());
    EXPECT_EQ(module.current_database()->name(),
              simple_test_case_url().fileName());
}

TEST(DatabaseModuleLoad, FailedLoadKeepsStartupSceneUntilASuccessfulLoad)
{
    App::DatabaseModule module;
    module.create_startup_scene();
    auto* const startup = module.current_database();
    ASSERT_NE(startup, nullptr);

    QTemporaryDir temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    module.load_url(QUrl::fromLocalFile(temp_dir.filePath("missing.json")));
    ASSERT_TRUE(wait_for_load(module));
    ASSERT_EQ(module.rowCount(), 1);
    EXPECT_EQ(module.current_database(), startup);
    EXPECT_EQ(module.load_progress(), 0);
    EXPECT_EQ(module.load_status(), QStringLiteral("Load failed"));

    module.load_url(simple_test_case_url());
    EXPECT_EQ(module.load_status(), QStringLiteral("Reading scene…"));
    ASSERT_TRUE(wait_for_load(module));
    ASSERT_EQ(module.rowCount(), 1);
    ASSERT_NE(module.current_database(), nullptr);
    EXPECT_EQ(module.load_progress(), 100);
    EXPECT_EQ(module.load_status(), QStringLiteral("Scene loaded"));
    EXPECT_EQ(module.current_database()->name(),
              simple_test_case_url().fileName());
}

TEST(DatabaseModuleLoad, FailureMessagesShowTheFilenameAndCause)
{
    App::DatabaseModule module;
    ANotification notification;
    QObject::connect(&module, &App::DatabaseModule::notify, &module,
                     [&notification](ANotification note) { notification = note; });

    QTemporaryDir temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    const auto folder = temp_dir.filePath(QStringLiteral("long-folder/scene-files"));
    ASSERT_TRUE(QDir().mkpath(folder));

    const struct {
        const char* name;
        QByteArray contents;
        const char* reason;
    } cases[] = {
        { "missing.json", {}, "File not found" },
        { "empty.json", "", "file is empty" },
        { "bad.json", "{\n  ?\n}", "Invalid JSON at line 2" },
        { "other.json", "{}", "Missing or invalid SolTrace scene schema version" },
        { "future.json", R"({"schema_version":"2099.01.01"})",
          "Unsupported scene schema 2099.01.01" },
        { "bad.stinput", "not a SolTrace scene\n", "missing or invalid sun data" },
        { "unknown.txt", "text", "Choose a .json or .stinput scene file" },
    };

    for (const auto& test : cases) {
        SCOPED_TRACE(test.name);
        const auto path = QDir(folder).filePath(QString::fromLatin1(test.name));
        if (!test.contents.isNull()) {
            QFile input(path);
            ASSERT_TRUE(input.open(QIODevice::WriteOnly));
            ASSERT_EQ(input.write(test.contents), test.contents.size());
        }

        notification = {};
        module.load_url(QUrl::fromLocalFile(path));
        ASSERT_TRUE(wait_for_load(module));
        EXPECT_EQ(notification.type, ANotification::ERROR);
        EXPECT_TRUE(notification.message.contains(QString::fromLatin1(test.name)));
        EXPECT_TRUE(notification.message.contains(QString::fromLatin1(test.reason)))
            << notification.message.toStdString();
        EXPECT_FALSE(notification.message.contains(folder));
        EXPECT_EQ(module.rowCount(), 0);
    }
}

TEST(DatabaseModuleLoad, KeepsStartupSceneEditedWhileFileIsLoading)
{
    App::DatabaseModule module;
    module.create_startup_scene();
    auto* const startup = module.current_database();
    ASSERT_NE(startup, nullptr);

    module.load_url(simple_test_case_url());
    ASSERT_TRUE(module.is_loading());
    startup->set_name(QStringLiteral("Edited scene"));
    startup->set_modified(false); // Saving clears the dirty flag.
    ASSERT_TRUE(wait_for_load(module));

    ASSERT_EQ(module.rowCount(), 2);
    EXPECT_EQ(module.get_at(0)->database.data(), startup);
    EXPECT_EQ(module.get_at(1)->database.data(), module.current_database());
}

TEST(DatabaseModuleFiles, ValidateFileAcceptsReadableLocalSceneFilesOnly)
{
    App::DatabaseModule module;
    QTemporaryDir       temp_dir;
    ASSERT_TRUE(temp_dir.isValid());

    auto const supported_path =
        temp_dir.filePath(QStringLiteral("scene.STINPUT"));
    QFile supported_file(supported_path);
    ASSERT_TRUE(supported_file.open(QIODevice::WriteOnly));
    supported_file.close();

    auto const unsupported_path =
        temp_dir.filePath(QStringLiteral("scene.txt"));
    QFile unsupported_file(unsupported_path);
    ASSERT_TRUE(unsupported_file.open(QIODevice::WriteOnly));
    unsupported_file.close();

    EXPECT_TRUE(module.validate_file(QUrl::fromLocalFile(supported_path)));
    EXPECT_FALSE(module.validate_file(QUrl::fromLocalFile(unsupported_path)));
    EXPECT_FALSE(module.validate_file(QUrl::fromLocalFile(temp_dir.path())));
    EXPECT_FALSE(module.validate_file(
        QUrl(QStringLiteral("https://example.com/scene.stinput"))));
    EXPECT_FALSE(module.validate_file(QUrl::fromLocalFile(
        temp_dir.filePath(QStringLiteral("missing.json")))));
}

TEST(DatabaseModuleFiles, RecentFilesAreSharedOrderedLimitedAndPersisted)
{
    App::DatabaseModule module;
    QTemporaryDir       temp_dir;
    ASSERT_TRUE(temp_dir.isValid());
    module.clear_recent_files();

    QStringList paths;
    for (int i = 0; i < 6; ++i)
    {
        auto const path =
            temp_dir.filePath(QStringLiteral("scene-%1.json").arg(i));
        QFile file(path);
        ASSERT_TRUE(file.open(QIODevice::WriteOnly));
        file.close();
        paths.push_back(path);
        module.add_recent_file(QUrl::fromLocalFile(path));
    }

    ASSERT_EQ(module.recent_files()->rowCount(), 5);
    EXPECT_EQ(module.recent_files()->roleNames().value(Qt::UserRole), "url");
    ASSERT_NE(module.recent_files()->get_at(0), nullptr);
    EXPECT_EQ(module.recent_files()->get_at(0)->url,
              QUrl::fromLocalFile(paths.back()).toString());

    module.add_recent_file(QUrl::fromLocalFile(paths[2]));
    ASSERT_EQ(module.recent_files()->rowCount(), 5);
    ASSERT_NE(module.recent_files()->get_at(0), nullptr);
    EXPECT_EQ(module.recent_files()->get_at(0)->url,
              QUrl::fromLocalFile(paths[2]).toString());

    App::DatabaseModule restored;
    EXPECT_EQ(restored.recent_files()->urls(), module.recent_files()->urls());
    restored.clear_recent_files();
}
