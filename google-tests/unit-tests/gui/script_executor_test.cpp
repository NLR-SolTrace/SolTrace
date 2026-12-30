#include "data/components.h"
#include "data/database.h"
#include "scripting/script_executor.h"

#include <QJsonArray>

#include <gtest/gtest.h>

#include <utility>

namespace SolTrace::GUI::Scripting {
namespace {

ScriptExecutionRequest request_for(SolTrace::GUI::Data::Database& database,
                                   QString                         source) {
    return ScriptExecutionRequest {
        .source      = std::move(source),
        .source_name = QStringLiteral("Executor Test"),
        .database    = &database,
    };
}

TEST(ScriptExecutor, UsesFreshEngineForEveryInvocation) {
    SolTrace::GUI::Data::Database database(QStringLiteral("Script"));

    auto first = ScriptExecutor::execute(request_for(
        database,
        QStringLiteral("(function() { globalThis.persisted = 42; })")));
    ASSERT_TRUE(first.success) << first.error.toStdString();

    auto second = ScriptExecutor::execute(request_for(
        database,
        QStringLiteral(
            "(function() {"
            " if (typeof persisted !== 'undefined')"
            "   throw new Error('state leaked');"
            "})")));
    EXPECT_TRUE(second.success) << second.error.toStdString();
}

TEST(ScriptExecutor, NormalizesParabolaInputFromExistingScripts) {
    SolTrace::GUI::Data::Database database(QStringLiteral("Script"));
    auto result = ScriptExecutor::execute(request_for(database, QStringLiteral(R"(
        (function() {
            const geometry = db.create_geometry();
            db.set_geometry_properties(geometry, { surface: {
                surface_type: "PARABOLA", focal_length_x: 0, focal_length_y: 50
            } });
            const curved = db.get_geometry_properties(geometry).surface;
            if (curved.surface_type !== "PARABOLA" ||
                curved.vertex_curv_x !== 0 || curved.vertex_curv_y !== 0.01)
                throw new Error("Legacy focal lengths were not converted");
            db.set_geometry_properties(geometry, { surface: {
                surface_type: "PARABOLA", vertex_curv_x: 0, vertex_curv_y: 0
            } });
            if (db.get_geometry_properties(geometry).surface.surface_type !== "FLAT")
                throw new Error("Zero curvature did not produce a flat surface");
        })
    )")));
    EXPECT_TRUE(result.success) << result.error.toStdString();
}

TEST(ScriptExecutor, UsesGuiDefaultForNewSun) {
    SolTrace::GUI::Data::Database database(QStringLiteral("Script"));
    auto result = ScriptExecutor::execute(request_for(database, QStringLiteral(R"(
        (function() {
            db.set_sun_direction([0, 0, 1]);
            const sun = db.get_ray_source();
            if (sun.shape !== "gaussian" || sun.sigma !== 2.73)
                throw new Error("Unexpected Gaussian default");
            db.set_sun_shape({ shape: "pillbox" });
            if (db.get_ray_source().half_width !== 4.65)
                throw new Error("Unexpected pillbox default");
        })
    )")));
    EXPECT_TRUE(result.success) << result.error.toStdString();
}

TEST(ScriptExecutor, ConvertsArgumentsAndForwardsConsoleOutput) {
    SolTrace::GUI::Data::Database database(QStringLiteral("Script"));
    auto request = request_for(
        database,
        QStringLiteral(
            "(function(label, position) {"
            " const entity = db.create();"
            " db.set_identity(entity, label);"
            " db.set_transform(entity, { position: position });"
            " console.log('created', label);"
            "})"));
    request.arguments = {
        QStringLiteral("Mirror"),
        QJsonArray { 1.0, 2.0, 3.0 },
    };

    QVector<QString> messages;
    auto result = ScriptExecutor::execute(
        request,
        [&messages](ScriptLogLevel, QString const& message) {
            messages.push_back(message);
        });

    ASSERT_TRUE(result.success) << result.error.toStdString();
    ASSERT_EQ(messages.size(), 1);
    EXPECT_EQ(messages.front(), QStringLiteral("created Mirror"));

    auto const elements =
        database.as_registry().view<SolTrace::GUI::Data::ElementComponent>();
    ASSERT_EQ(elements.size(), 1u);
    auto const entity = *elements.begin();
    EXPECT_EQ(database.name_of(entity), QStringLiteral("Mirror"));
    auto const* transform = database.transform.get(entity);
    ASSERT_NE(transform, nullptr);
    EXPECT_EQ(transform->position, glm::dvec3(1.0, 2.0, 3.0));
}

TEST(ScriptExecutor, OmitsOptionalAppCapabilitiesByDefault) {
    SolTrace::GUI::Data::Database database(QStringLiteral("Script"));
    auto result = ScriptExecutor::execute(request_for(
        database,
        QStringLiteral(
            "(function() {"
            " if (typeof sim !== 'undefined') throw new Error('sim exposed');"
            " if (typeof scenes !== 'undefined')"
            "   throw new Error('scenes exposed');"
            " if (typeof refs === 'undefined')"
            "   throw new Error('refs missing');"
            "})")));

    EXPECT_TRUE(result.success) << result.error.toStdString();
}

TEST(ScriptExecutor, ReturnsStructuredEvaluationAndRuntimeErrors) {
    SolTrace::GUI::Data::Database database(QStringLiteral("Script"));

    auto evaluation = ScriptExecutor::execute(
        request_for(database, QStringLiteral("(function(")));
    EXPECT_FALSE(evaluation.success);
    EXPECT_TRUE(evaluation.error.contains(QStringLiteral("evaluation")));

    auto runtime = ScriptExecutor::execute(request_for(
        database,
        QStringLiteral("(function() {\n"
                       "    function fail() { throw new Error('failure'); }\n"
                       "    fail();\n"
                       "})")));
    EXPECT_FALSE(runtime.success);
    EXPECT_TRUE(runtime.error.contains(QStringLiteral("runtime")));
    EXPECT_TRUE(runtime.error.contains(QStringLiteral("failure")));
    EXPECT_EQ(runtime.line, 2);
    EXPECT_TRUE(runtime.stack.contains(QStringLiteral("fail")));
}

} // namespace
} // namespace SolTrace::GUI::Scripting
