#include "data/database.h"

#include "composite_element.hpp"
#include "native_runner.hpp"
#include "single_element.hpp"
#include "simulation_data.hpp"
#include "simulation_result.hpp"
#include "simulation_runner.hpp"
#include "stage_element.hpp"
#include "sun.hpp"

#include <gtest/gtest.h>

#include <glm/geometric.hpp>
#include <glm/mat3x3.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace {

namespace SD = SolTrace::Data;

constexpr double kTransformTolerance = 1.0e-7;
constexpr double kValueTolerance     = 1.0e-12;

struct ElementSnapshot {
    std::string name;
    bool        enabled = false;

    glm::dvec3 origin { 0.0 };
    glm::dvec3 x_axis { 0.0 };
    glm::dvec3 y_axis { 0.0 };
    glm::dvec3 z_axis { 0.0 };
    glm::dvec3 aim_axis { 0.0 };

    std::string aperture_json;
    std::string surface_json;
    std::string optics_json;
};

std::string dump_json(nlohmann::ordered_json const& node) {
    return node.dump();
}

std::string dump_aperture(SD::Element const& element) {
    auto aperture = element.get_aperture();
    if (!aperture) return "null";

    nlohmann::ordered_json node;
    aperture->write_json(node);
    return dump_json(node);
}

std::string dump_surface(SD::Element const& element) {
    auto surface = element.get_surface();
    if (!surface) return "null";

    nlohmann::ordered_json node;
    surface->write_json(node);
    return dump_json(node);
}

std::string dump_optics(std::shared_ptr<const SD::OpticalPropertySet> optics) {
    if (!optics) return "null";

    nlohmann::ordered_json node;
    optics->write_json(node);
    return dump_json(node);
}

glm::dvec3 normalized_or_zero(glm::dvec3 const& vector) {
    auto length = glm::length(vector);
    if (length == 0.0) return glm::dvec3 { 0.0 };
    return vector / length;
}

double vec_error(glm::dvec3 const& actual, glm::dvec3 const& expected) {
    return glm::length(actual - expected);
}

std::string vec_to_string(glm::dvec3 const& vector) {
    std::ostringstream out;
    out << std::setprecision(12) << "(" << vector.x << ", " << vector.y << ", "
        << vector.z << ")";
    return out.str();
}

ElementSnapshot snapshot_element(SD::Element const& element) {
    auto local_to_global = element.get_local_to_global();
    auto origin          = element.get_origin_global();
    auto z_axis =
        normalized_or_zero(local_to_global * glm::dvec3 { 0.0, 0.0, 1.0 });

    return ElementSnapshot {
        .name    = element.get_name(),
        .enabled = element.is_enabled(),
        .origin  = origin,
        .x_axis =
            normalized_or_zero(local_to_global * glm::dvec3 { 1.0, 0.0, 0.0 }),
        .y_axis =
            normalized_or_zero(local_to_global * glm::dvec3 { 0.0, 1.0, 0.0 }),
        .z_axis = z_axis,
        .aim_axis =
            normalized_or_zero(element.get_aim_vector_global() - origin),
        .aperture_json = dump_aperture(element),
        .surface_json  = dump_surface(element),
        .optics_json   = dump_optics(element.get_optical_property_set()),
    };
}

std::int64_t quantize(double value) {
    return static_cast<std::int64_t>(std::llround(value * 1.0e6));
}

auto sort_key(ElementSnapshot const& item) {
    return std::tuple {
        quantize(item.origin.x), quantize(item.origin.y),
        quantize(item.origin.z), quantize(item.aim_axis.x),
        quantize(item.aim_axis.y), quantize(item.aim_axis.z),
        quantize(item.x_axis.x), quantize(item.x_axis.y),
        quantize(item.x_axis.z), item.aperture_json,
        item.surface_json,
    };
}

bool is_legacy_numeric_name(std::string const& name) {
    return !name.empty() && std::all_of(name.begin(), name.end(), [](char c) {
               return c >= '0' && c <= '9';
           });
}

bool is_import_normalized_element_name(std::string const& name) {
    constexpr std::string_view prefix = "Element ";

    return name.size() > prefix.size() &&
           name.compare(0, prefix.size(), prefix) == 0 &&
           is_legacy_numeric_name(name.substr(prefix.size()));
}

void expect_names_equal(std::string const& actual,
                        std::string const& expected) {
    EXPECT_EQ(actual, expected);
}

void expect_legacy_names_compatible(std::string const& actual,
                                    std::string const& expected) {
    if (!is_legacy_numeric_name(expected)) {
        EXPECT_EQ(actual, expected);
        return;
    }

    EXPECT_TRUE(is_import_normalized_element_name(actual))
        << "actual name: " << actual << ", expected legacy name: "
        << expected;
}

std::vector<ElementSnapshot>
collect_single_element_snapshots(SD::SimulationData const& data) {
    std::vector<ElementSnapshot> snapshots;
    snapshots.reserve(data.get_number_of_elements());

    for (auto iter = data.get_const_iterator(); !data.is_at_end(iter); ++iter) {
        auto const& element = *iter->second;
        if (!element.is_single()) continue;

        snapshots.push_back(snapshot_element(element));
    }

    std::sort(
        snapshots.begin(), snapshots.end(), [](auto const& a, auto const& b) {
            return sort_key(a) < sort_key(b);
        });

    return snapshots;
}

std::string mismatch_diagnostic(ElementSnapshot const& actual,
                                ElementSnapshot const& expected) {
    std::ostringstream out;
    out << std::setprecision(12) << "name actual/expected: " << actual.name
        << " / " << expected.name
        << "\norigin error: " << vec_error(actual.origin, expected.origin)
        << "\n  actual origin:   " << vec_to_string(actual.origin)
        << "\n  expected origin: " << vec_to_string(expected.origin)
        << "\naim error: " << vec_error(actual.aim_axis, expected.aim_axis)
        << "\n  actual aim:      " << vec_to_string(actual.aim_axis)
        << "\n  expected aim:    " << vec_to_string(expected.aim_axis)
        << "\nx axis error: " << vec_error(actual.x_axis, expected.x_axis)
        << "\n  actual x axis:   " << vec_to_string(actual.x_axis)
        << "\n  expected x axis: " << vec_to_string(expected.x_axis)
        << "\ny axis error: " << vec_error(actual.y_axis, expected.y_axis)
        << "\n  actual y axis:   " << vec_to_string(actual.y_axis)
        << "\n  expected y axis: " << vec_to_string(expected.y_axis)
        << "\nz axis error: " << vec_error(actual.z_axis, expected.z_axis)
        << "\n  actual z axis:   " << vec_to_string(actual.z_axis)
        << "\n  expected z axis: " << vec_to_string(expected.z_axis);
    return out.str();
}

std::string max_error_summary(std::vector<ElementSnapshot> const& actual,
                              std::vector<ElementSnapshot> const& expected) {
    auto count = std::min(actual.size(), expected.size());

    struct MaxError {
        double value = 0.0;
        size_t index = 0;
    };

    auto update = [](MaxError& max_error, double value, size_t index) {
        if (value > max_error.value) {
            max_error.value = value;
            max_error.index = index;
        }
    };

    MaxError origin;
    MaxError aim;
    MaxError x_axis;
    MaxError y_axis;
    MaxError z_axis;

    for (size_t i = 0; i < count; ++i) {
        update(origin, vec_error(actual[i].origin, expected[i].origin), i);
        update(aim, vec_error(actual[i].aim_axis, expected[i].aim_axis), i);
        update(x_axis, vec_error(actual[i].x_axis, expected[i].x_axis), i);
        update(y_axis, vec_error(actual[i].y_axis, expected[i].y_axis), i);
        update(z_axis, vec_error(actual[i].z_axis, expected[i].z_axis), i);
    }

    std::ostringstream out;
    out << std::setprecision(12) << "max origin error: " << origin.value
        << " at " << origin.index << "\nmax aim error: " << aim.value << " at "
        << aim.index << "\nmax x axis error: " << x_axis.value << " at "
        << x_axis.index << "\nmax y axis error: " << y_axis.value << " at "
        << y_axis.index << "\nmax z axis error: " << z_axis.value << " at "
        << z_axis.index;
    return out.str();
}

void expect_vec_near(glm::dvec3 const& actual,
                     glm::dvec3 const& expected,
                     double            tolerance = kTransformTolerance) {
    EXPECT_NEAR(actual.x, expected.x, tolerance);
    EXPECT_NEAR(actual.y, expected.y, tolerance);
    EXPECT_NEAR(actual.z, expected.z, tolerance);
}

void expect_scalar_near_or_both_nan(double actual,
                                    double expected,
                                    double tolerance = kValueTolerance) {
    if (std::isnan(actual) && std::isnan(expected)) return;

    EXPECT_NEAR(actual, expected, tolerance);
}

void expect_sun_near(SD::RaySource const& actual,
                     SD::RaySource const& expected) {
    EXPECT_EQ(actual.get_shape(), expected.get_shape());
    EXPECT_EQ(actual.get_gen_type(), expected.get_gen_type());
    expect_vec_near(actual.get_position(), expected.get_position());

    auto& actual_mutable   = const_cast<SD::RaySource&>(actual);
    auto& expected_mutable = const_cast<SD::RaySource&>(expected);

    expect_scalar_near_or_both_nan(actual_mutable.get_sigma(),
                                   expected_mutable.get_sigma());
    expect_scalar_near_or_both_nan(actual_mutable.get_half_width(),
                                   expected_mutable.get_half_width());
    expect_scalar_near_or_both_nan(actual_mutable.get_circumsolar_ratio(),
                                   expected_mutable.get_circumsolar_ratio());

    std::vector<double> actual_angle;
    std::vector<double> actual_intensity;
    std::vector<double> expected_angle;
    std::vector<double> expected_intensity;

    actual_mutable.get_user_data(actual_angle, actual_intensity);
    expected_mutable.get_user_data(expected_angle, expected_intensity);

    ASSERT_EQ(actual_angle.size(), expected_angle.size());
    ASSERT_EQ(actual_intensity.size(), expected_intensity.size());

    for (size_t i = 0; i < actual_angle.size(); ++i) {
        EXPECT_NEAR(actual_angle[i], expected_angle[i], kValueTolerance);
    }

    for (size_t i = 0; i < actual_intensity.size(); ++i) {
        EXPECT_NEAR(
            actual_intensity[i], expected_intensity[i], kValueTolerance);
    }
}

void expect_simulation_parameters_equal(SD::SimulationData const& actual,
                                        SD::SimulationData const& expected) {
    auto const& actual_params   = actual.get_simulation_parameters();
    auto const& expected_params = expected.get_simulation_parameters();

    EXPECT_EQ(actual_params.number_of_rays, expected_params.number_of_rays);
    EXPECT_EQ(actual_params.max_number_of_rays,
              expected_params.max_number_of_rays);
    EXPECT_NEAR(
        actual_params.tolerance, expected_params.tolerance, kValueTolerance);
    EXPECT_NEAR(
        actual_params.latitude, expected_params.latitude, kValueTolerance);
    EXPECT_NEAR(
        actual_params.longitude, expected_params.longitude, kValueTolerance);
    EXPECT_EQ(actual_params.seed, expected_params.seed);
    EXPECT_EQ(actual_params.include_sun_shape_errors,
              expected_params.include_sun_shape_errors);
    EXPECT_EQ(actual_params.include_optical_errors,
              expected_params.include_optical_errors);
}

void expect_snapshots_near(ElementSnapshot const& actual,
                           ElementSnapshot const& expected,
                           size_t                 index) {
    SCOPED_TRACE(mismatch_diagnostic(actual, expected));

    {
        SCOPED_TRACE("single element snapshot " + std::to_string(index));

        expect_names_equal(actual.name, expected.name);
        EXPECT_EQ(actual.enabled, expected.enabled);
        EXPECT_EQ(actual.aperture_json, expected.aperture_json);
        EXPECT_EQ(actual.surface_json, expected.surface_json);
        EXPECT_EQ(actual.optics_json, expected.optics_json);
    }

    {
        SCOPED_TRACE("single element snapshot origin " + std::to_string(index));
        expect_vec_near(actual.origin, expected.origin);
    }

    {
        SCOPED_TRACE("single element snapshot axis " + std::to_string(index));

        expect_vec_near(actual.aim_axis, expected.aim_axis);
        expect_vec_near(actual.x_axis, expected.x_axis);
        expect_vec_near(actual.y_axis, expected.y_axis);
        expect_vec_near(actual.z_axis, expected.z_axis);
    }
}

std::filesystem::path power_tower_surround_path() {
    return std::filesystem::path(SOLTRACE_REPO_ROOT) /
           "gui/assets/examples/legacy_stinput/Power-tower-surround.stinput";
}

void configure_tiny_deterministic_run(SD::SimulationData& data) {
    data.set_seed(12345);
    data.set_number_of_rays(5);
    data.set_max_rays_traced(500);

    auto& params                    = data.get_simulation_parameters();
    params.include_sun_shape_errors = false;
    params.include_optical_errors   = false;
}

std::unique_ptr<SolTrace::Result::SimulationResult>
run_native_trace(SD::SimulationData& data, bool disable_stages = false) {
    SolTrace::NativeRunner::NativeRunner runner;
    runner.set_number_of_threads(1);
    if (disable_stages) { runner.disable_stages(); }

    EXPECT_EQ(runner.initialize(), SolTrace::Runner::RunnerStatus::SUCCESS);
    EXPECT_EQ(runner.setup_simulation(&data),
              SolTrace::Runner::RunnerStatus::SUCCESS);
    EXPECT_EQ(runner.run_simulation(), SolTrace::Runner::RunnerStatus::SUCCESS);

    auto result = std::make_unique<SolTrace::Result::SimulationResult>();
    EXPECT_EQ(runner.report_simulation(result.get(), 0),
              SolTrace::Runner::RunnerStatus::SUCCESS);

    return result;
}

std::vector<SolTrace::Result::ray_record_ptr>
collect_ray_records(SolTrace::Result::SimulationResult const& result) {
    std::vector<SolTrace::Result::ray_record_ptr> records;
    records.reserve(result.get_number_of_records());

    for (auto iter = result.get_ray_record_iterator(); !result.is_at_end(iter);
         ++iter) {
        records.push_back(*iter);
    }

    return records;
}

std::map<SolTrace::Result::ray_id, SolTrace::Result::ray_record_ptr>
collect_ray_records_by_id(SolTrace::Result::SimulationResult const& result) {
    std::map<SolTrace::Result::ray_id, SolTrace::Result::ray_record_ptr>
        records;

    for (auto iter = result.get_ray_record_iterator(); !result.is_at_end(iter);
         ++iter) {
        records.emplace((*iter)->id, *iter);
    }

    return records;
}

void expect_interaction_near(
    SolTrace::Result::InteractionRecord const& actual,
    SolTrace::Result::InteractionRecord const& expected,
    SolTrace::Result::ray_id                   ray_id,
    size_t                                     event_index) {
    SCOPED_TRACE("ray id " + std::to_string(ray_id) + ", event " +
                 std::to_string(event_index));

    EXPECT_EQ(actual.event, expected.event);
    expect_vec_near(actual.location, expected.location, 1.0e-6);
    expect_vec_near(actual.direction, expected.direction, 1.0e-9);
}

void expect_ray_record_near(SolTrace::Result::RayRecord const& actual,
                            SolTrace::Result::RayRecord const& expected,
                            SolTrace::Result::ray_id           ray_id) {
    SCOPED_TRACE("ray record id " + std::to_string(ray_id));

    EXPECT_EQ(actual.id, expected.id);
    ASSERT_EQ(actual.interactions.size(), expected.interactions.size());

    for (size_t i = 0; i < expected.interactions.size(); ++i) {
        expect_interaction_near(
            *actual.interactions[i], *expected.interactions[i], ray_id, i);
    }
}

std::string sun_box_summary(SolTrace::Result::SimulationResult& actual,
                            SolTrace::Result::SimulationResult& expected) {
    double actual_width    = 0.0;
    double actual_height   = 0.0;
    double expected_width  = 0.0;
    double expected_height = 0.0;

    actual.get_sun_dimensions(actual_width, actual_height);
    expected.get_sun_dimensions(expected_width, expected_height);

    std::ostringstream out;
    out << std::setprecision(12) << "actual sun box: width=" << actual_width
        << ", height=" << actual_height << ", area=" << actual.get_sun_A_box()
        << "\nexpected sun box: width=" << expected_width
        << ", height=" << expected_height
        << ", area=" << expected.get_sun_A_box();
    return out.str();
}

::testing::AssertionResult
export_succeeded(SolTrace::GUI::Support::Result<
                 std::shared_ptr<SolTrace::GUI::Data::DatabaseExport>,
                 QString> const& result)
{
    if (result) return ::testing::AssertionSuccess();

    return ::testing::AssertionFailure()
           << result.get_failure().toStdString();
}

void expect_sun_box_near(SolTrace::Result::SimulationResult& actual,
                         SolTrace::Result::SimulationResult& expected,
                         bool compare_sun_ray_count = true) {
    SCOPED_TRACE(sun_box_summary(actual, expected));

    if (compare_sun_ray_count) {
        EXPECT_EQ(actual.get_sun_ray_count(), expected.get_sun_ray_count());
    }

    double actual_width    = 0.0;
    double actual_height   = 0.0;
    double expected_width  = 0.0;
    double expected_height = 0.0;

    actual.get_sun_dimensions(actual_width, actual_height);
    expected.get_sun_dimensions(expected_width, expected_height);

    EXPECT_NEAR(actual_width, expected_width, 1.0e-7);
    EXPECT_NEAR(actual_height, expected_height, 1.0e-7);
    EXPECT_NEAR(actual.get_sun_A_box(), expected.get_sun_A_box(), 1.0e-4);
}

} // namespace

TEST(RaySourceResource, ClonePreservesGuiSourceType) {
    auto sun = SD::make_ray_source<SD::Sun>();
    sun->set_position(0.0, 0.0, 1.0);
    sun->set_shape(SD::SunShape::GAUSSIAN, 4.65, 4.65, 0.1);

    SolTrace::GUI::Data::RaySourceResource original {
        .source = sun,
        .type   = SolTrace::GUI::Data::RaySourceType::PointSource,
    };

    auto clone = original.clone();

    EXPECT_EQ(clone.type, SolTrace::GUI::Data::RaySourceType::PointSource);
    ASSERT_NE(clone.source, nullptr);
    EXPECT_NE(clone.source, original.source);
}

TEST(RaySourceResource, CloneWithoutSourcePreservesGuiSourceType) {
    SolTrace::GUI::Data::RaySourceResource original {
        .source = {},
        .type   = SolTrace::GUI::Data::RaySourceType::PointSource,
    };

    auto clone = original.clone();

    EXPECT_EQ(clone.type, SolTrace::GUI::Data::RaySourceType::PointSource);
    EXPECT_EQ(clone.source, nullptr);
}

TEST(DatabaseRoundTrip, PowerTowerSurroundExportsEquivalentGlobalSimData) {
    SD::SimulationData original;
    ASSERT_TRUE(
        original.import_from_file(power_tower_surround_path().string()));

    SolTrace::GUI::Data::Database database("round-trip");
    database.import(original);

    auto exported_result = database.export_to_simdata();
    ASSERT_TRUE(export_succeeded(exported_result));

    auto exported = exported_result.get_success();
    ASSERT_NE(exported, nullptr);
    ASSERT_NE(exported->data, nullptr);

    expect_simulation_parameters_equal(*exported->data, original);

    ASSERT_EQ(exported->data->get_number_of_ray_sources(),
              original.get_number_of_ray_sources());
    expect_sun_near(*exported->data->get_ray_source(),
                    *original.get_ray_source());

    auto actual_snapshots   = collect_single_element_snapshots(*exported->data);
    auto expected_snapshots = collect_single_element_snapshots(original);

    ASSERT_EQ(actual_snapshots.size(), expected_snapshots.size());

    SCOPED_TRACE(max_error_summary(actual_snapshots, expected_snapshots));

    for (size_t i = 0; i < expected_snapshots.size(); ++i) {
        expect_snapshots_near(actual_snapshots[i], expected_snapshots[i], i);
    }
}

TEST(DatabaseRoundTrip, ElementIdsSurviveImportExportAndStagesAreFlattened)
{
    SD::SimulationData original;
    auto               sun = SD::make_ray_source<SD::Sun>();
    sun->set_shape(SD::SunShape::PILLBOX, 4.65, 4.65, 0.0);
    original.add_ray_source(sun);

    auto geometry = original.add_geometry(
        SD::Geometry("facet",
                     SD::make_aperture<SD::Rectangle>(4.0, 4.0),
                     SD::make_surface<SD::Flat>()));

    SD::OpticalPropertySet optics;
    optics.set_ideal_reflection(SD::OpticalSide::Both);
    auto optics_ref = original.add_optical_property_set(optics);

    auto stage = original.create_element_with_id<SD::StageElement>(10, 1);
    stage->set_name("stage");
    stage->set_origin(5.0, 0.0, 0.0);

    auto assembly =
        stage->create_child_with_id<SD::CompositeElement>(41);
    assembly->set_name("assembly");

    auto facet = assembly->create_child<SD::SingleElement>();
    facet->set_name("facet");
    facet->set_geometry(geometry);
    facet->set_optical_property_set(optics_ref);

    auto standalone = original.create_element_with_id<SD::SingleElement>(80);
    standalone->set_name("standalone");
    standalone->set_geometry(geometry);
    standalone->set_optical_property_set(optics_ref);
    standalone.commit();
    stage.commit();

    SolTrace::GUI::Data::Database database("element-id-round-trip");
    database.import(original);

    auto& registry = database.as_registry();
    std::unordered_map<std::string, entt::entity> entities_by_name;
    for (auto [entity, element_component, identity] :
         registry
             .view<const SolTrace::GUI::Data::ElementComponent,
                   const SolTrace::GUI::Data::IdentityComponent>()
             .each())
    {
        (void)element_component;
        entities_by_name.emplace(identity.name.toStdString(), entity);
    }

    ASSERT_TRUE(entities_by_name.contains("assembly"));
    ASSERT_TRUE(entities_by_name.contains("facet"));
    ASSERT_TRUE(entities_by_name.contains("standalone"));
    EXPECT_EQ(registry
                  .get<SolTrace::GUI::Data::ElementComponent>(
                      entities_by_name.at("assembly"))
                  .id,
              41);
    EXPECT_EQ(registry
                  .get<SolTrace::GUI::Data::ElementComponent>(
                      entities_by_name.at("facet"))
                  .id,
              42);
    EXPECT_EQ(registry
                  .get<SolTrace::GUI::Data::ElementComponent>(
                      entities_by_name.at("standalone"))
                  .id,
              80);

    entt::entity material_group = entt::null;
    for (auto [entity, component] :
         registry.view<const SolTrace::GUI::Data::MaterialGroupComponent>()
             .each())
    {
        material_group = entity;
        break;
    }
    entt::entity geometry_group = entt::null;
    for (auto [entity, component] :
         registry.view<const SolTrace::GUI::Data::GeometryGroupComponent>()
             .each())
    {
        geometry_group = entity;
        break;
    }
    ASSERT_NE(material_group, entt::entity { entt::null });
    ASSERT_NE(geometry_group, entt::entity { entt::null });
    EXPECT_EQ(database.name_of(geometry_group), QStringLiteral("facet"));

    database.assign_material(entities_by_name.at("assembly"), material_group);
    database.assign_geometry(entities_by_name.at("assembly"), geometry_group);

    auto new_element = database.add_element("new facet");
    database.assign_material(new_element, material_group);
    database.assign_geometry(new_element, geometry_group);
    EXPECT_FALSE(
        registry.get<SolTrace::GUI::Data::ElementComponent>(new_element).id);

    auto exported_result = database.export_to_simdata();
    ASSERT_TRUE(export_succeeded(exported_result));
    auto exported = exported_result.get_success();
    ASSERT_NE(exported, nullptr);
    ASSERT_NE(exported->data, nullptr);

    EXPECT_EQ(exported->data->get_element(41)->get_id(), 41);
    EXPECT_EQ(exported->data->get_element(42)->get_id(), 42);
    EXPECT_EQ(exported->data->get_element(80)->get_id(), 80);
    EXPECT_EQ(exported->data->get_element(10), nullptr);
    EXPECT_FALSE(exported->data->get_element(41)->is_stage());
    EXPECT_NEAR(exported->data->get_element(41)->get_origin_ref().x,
                5.0,
                kTransformTolerance);

    const auto json_path =
        std::filesystem::temp_directory_path() /
        ("soltrace_gui_element_ids_" +
         std::to_string(
             std::chrono::steady_clock::now().time_since_epoch().count()) +
         ".json");
    struct RemoveJsonOnExit
    {
        std::filesystem::path path;
        ~RemoveJsonOnExit()
        {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
        }
    } remove_json { json_path };
    ASSERT_NO_THROW(exported->data->export_json_file(json_path.string()));
    SD::SimulationData reloaded;
    ASSERT_NO_THROW(reloaded.import_json_file(json_path.string()));
    EXPECT_NE(reloaded.get_element(41), nullptr);
    EXPECT_NE(reloaded.get_element(42), nullptr);
    EXPECT_NE(reloaded.get_element(80), nullptr);
    EXPECT_EQ(reloaded.get_element(10), nullptr);

    const auto new_id =
        registry.get<SolTrace::GUI::Data::ElementComponent>(new_element).id;
    ASSERT_TRUE(new_id.has_value());
    EXPECT_GT(*new_id, 80);
    ASSERT_NE(exported->data->get_element(*new_id), nullptr);
    ASSERT_NE(reloaded.get_element(*new_id), nullptr);
    EXPECT_EQ(reloaded.get_element(*new_id)->get_id(), *new_id);

    auto exported_assembly = std::dynamic_pointer_cast<SD::CompositeElement>(
        exported->data->get_element(41));
    ASSERT_NE(exported_assembly, nullptr);
    ASSERT_EQ(exported_assembly->get_number_of_elements(), 2);

    SD::element_id proxy_id = SD::RESOURCE_ID_UNASSIGNED;
    for (auto iter = exported_assembly->get_const_iterator();
         !exported_assembly->is_at_end(iter);
         ++iter)
    {
        if (iter->second->get_id() != 42) { proxy_id = iter->second->get_id(); }
    }
    ASSERT_NE(proxy_id, SD::RESOURCE_ID_UNASSIGNED);
    ASSERT_NE(reloaded.get_element(proxy_id), nullptr);

    auto proxy_map_entry = exported->element_map.find(proxy_id);
    ASSERT_NE(proxy_map_entry, exported->element_map.end());
    ASSERT_NE(exported->source_database, nullptr);
    const auto& proxy_owner = exported->source_database->as_registry()
                                  .get<SolTrace::GUI::Data::ElementComponent>(
                                      proxy_map_entry->second);
    ASSERT_TRUE(proxy_owner.id.has_value());
    EXPECT_EQ(*proxy_owner.id, 41);

    std::unique_ptr<SolTrace::GUI::Data::Database> database_clone(
        database.clone(QStringLiteral("element-id-snapshot")));
    ASSERT_NE(database_clone, nullptr);
    auto& cloned_registry          = database_clone->as_registry();
    bool  found_cloned_new_element = false;
    for (auto [entity, element_component, identity] :
         cloned_registry
             .view<const SolTrace::GUI::Data::ElementComponent,
                   const SolTrace::GUI::Data::IdentityComponent>()
             .each())
    {
        (void)element_component;
        if (identity.name != QStringLiteral("new facet")) continue;
        const auto& cloned_element =
            cloned_registry.get<SolTrace::GUI::Data::ElementComponent>(entity);
        ASSERT_TRUE(cloned_element.id.has_value());
        EXPECT_EQ(*cloned_element.id, *new_id);
        found_cloned_new_element = true;
        break;
    }
    EXPECT_TRUE(found_cloned_new_element);

    auto reexported_result = database.export_to_simdata();
    ASSERT_TRUE(export_succeeded(reexported_result));
    EXPECT_EQ(
        reexported_result.get_success()->data->get_element(*new_id)->get_id(),
        *new_id);

    auto duplicate_element = database.add_element("duplicate ID");
    registry.get<SolTrace::GUI::Data::ElementComponent>(duplicate_element).id =
        41;
    EXPECT_FALSE(export_succeeded(database.export_to_simdata()));
}

TEST(DatabaseRoundTrip, AddingElementToImportedStagedSceneStillTraces) {
    SD::SimulationData source;
    ASSERT_TRUE(
        source.import_from_file(power_tower_surround_path().string()));

    SolTrace::GUI::Data::Database database("staged-scene-with-new-element");
    database.import(source);

    auto& registry = database.as_registry();
    entt::entity material_group = entt::null;
    for (auto entity :
         registry.view<const SolTrace::GUI::Data::MaterialGroupComponent>()) {
        material_group = entity;
        break;
    }

    entt::entity geometry_group = entt::null;
    for (auto entity :
         registry.view<const SolTrace::GUI::Data::GeometryGroupComponent>()) {
        geometry_group = entity;
        break;
    }
    ASSERT_NE(material_group, entt::entity { entt::null });
    ASSERT_NE(geometry_group, entt::entity { entt::null });

    auto new_element = database.add_element("new element");
    database.assign_material(new_element, material_group);
    database.assign_geometry(new_element, geometry_group);
    registry.get<SolTrace::GUI::Data::TransformComponent>(new_element).position =
        glm::dvec3(1.0e6, 0.0, 0.0);

    auto exported_result = database.export_to_simdata();
    ASSERT_TRUE(export_succeeded(exported_result));
    auto exported = exported_result.get_success();
    ASSERT_NE(exported, nullptr);
    ASSERT_NE(exported->data, nullptr);

    bool found_stage = false;
    for (auto iter = exported->data->get_iterator();
         !exported->data->is_at_end(iter);
         ++iter) {
        found_stage = found_stage || iter->second->is_stage();
    }
    EXPECT_FALSE(found_stage);

    configure_tiny_deterministic_run(*exported->data);
    SolTrace::NativeRunner::NativeRunner runner;
    runner.set_number_of_threads(1);
    ASSERT_EQ(runner.initialize(), SolTrace::Runner::RunnerStatus::SUCCESS);
    ASSERT_EQ(runner.setup_simulation(exported->data.get()),
              SolTrace::Runner::RunnerStatus::SUCCESS);
    const auto trace_status = runner.run_simulation();
    EXPECT_TRUE(trace_status == SolTrace::Runner::RunnerStatus::SUCCESS ||
                trace_status == SolTrace::Runner::RunnerStatus::MAXRAYS)
        << SolTrace::Runner::status_string(trace_status);
}

TEST(DatabaseRoundTrip, LegacyImportNormalizesNumericElementNames) {
    SD::SimulationData original;
    ASSERT_TRUE(
        original.import_from_file(power_tower_surround_path().string()));

    SolTrace::GUI::Data::Database database("legacy-round-trip");
    database.import(original, true);

    auto exported_result = database.export_to_simdata();
    ASSERT_TRUE(export_succeeded(exported_result));

    auto exported = exported_result.get_success();
    ASSERT_NE(exported, nullptr);
    ASSERT_NE(exported->data, nullptr);

    auto actual_snapshots   = collect_single_element_snapshots(*exported->data);
    auto expected_snapshots = collect_single_element_snapshots(original);

    ASSERT_EQ(actual_snapshots.size(), expected_snapshots.size());

    bool saw_numeric_legacy_name = false;
    for (size_t i = 0; i < expected_snapshots.size(); ++i) {
        if (!is_legacy_numeric_name(expected_snapshots[i].name)) continue;

        saw_numeric_legacy_name = true;
        expect_legacy_names_compatible(actual_snapshots[i].name,
                                       expected_snapshots[i].name);
        break;
    }

    EXPECT_TRUE(saw_numeric_legacy_name);
}

namespace {

// Imports a top-level group "assembly" that holds the element "facet".
std::unordered_map<std::string, entt::entity>
import_assembly(SolTrace::GUI::Data::Database& database) {
    SD::SimulationData original;
    original.add_ray_source(SD::make_ray_source<SD::Sun>());

    auto geometry = original.add_geometry(
        SD::Geometry("facet",
                     SD::make_aperture<SD::Rectangle>(1.0, 1.0),
                     SD::make_surface<SD::Flat>()));
    SD::OpticalPropertySet optics;
    optics.set_ideal_reflection(SD::OpticalSide::Both);
    auto optics_ref = original.add_optical_property_set(optics);

    auto assembly = original.create_element<SD::CompositeElement>();
    assembly->set_name("assembly");
    auto facet = assembly->create_child<SD::SingleElement>();
    facet->set_name("facet");
    facet->set_geometry(geometry);
    facet->set_optical_property_set(optics_ref);
    assembly.commit();

    database.import(original);

    std::unordered_map<std::string, entt::entity> entities;
    for (auto [entity, element, identity] :
         database.as_registry()
             .view<const SolTrace::GUI::Data::ElementComponent,
                   const SolTrace::GUI::Data::IdentityComponent>()
             .each()) {
        (void)element;
        entities.emplace(identity.name.toStdString(), entity);
    }
    return entities;
}

// Fails the export and checks that no element ID was written back.
QString expect_export_fails(SolTrace::GUI::Data::Database& database) {
    auto unsaved = database.add_element("unsaved");

    auto result = database.export_to_simdata();
    EXPECT_FALSE(result);
    EXPECT_FALSE(database.as_registry()
                     .get<SolTrace::GUI::Data::ElementComponent>(unsaved)
                     .id.has_value());
    return result ? QString() : result.get_failure();
}

} // namespace

TEST(DatabaseExport, NestedGroupsAreAnError) {
    SolTrace::GUI::Data::Database database("nested-group");
    auto entities = import_assembly(database);
    ASSERT_TRUE(entities.contains("assembly"));
    ASSERT_TRUE(entities.contains("facet"));

    database.add_element("inner", entities.at("facet"));

    const auto error = expect_export_fails(database);
    EXPECT_TRUE(error.contains("Nested groups")) << error.toStdString();
    EXPECT_TRUE(error.contains("facet")) << error.toStdString();
    EXPECT_TRUE(error.contains("assembly")) << error.toStdString();
}

TEST(DatabaseExport, ChildThatIsNotAnElementIsAnError) {
    SolTrace::GUI::Data::Database database("broken-child");
    auto entities = import_assembly(database);
    ASSERT_TRUE(entities.contains("assembly"));

    auto& registry = database.as_registry();
    registry
        .get<SolTrace::GUI::Data::ChildrenComponent>(entities.at("assembly"))
        .children.push_back(database.create());

    const auto error = expect_export_fails(database);
    EXPECT_TRUE(error.contains("is not an element")) << error.toStdString();
    EXPECT_TRUE(error.contains("assembly")) << error.toStdString();
}

TEST(DatabaseRoundTrip, PowerTowerSurroundNativeTraceMatchesOriginalSimData) {
    SD::SimulationData original;
    ASSERT_TRUE(
        original.import_from_file(power_tower_surround_path().string()));
    configure_tiny_deterministic_run(original);

    SD::SimulationData source_for_database;
    ASSERT_TRUE(source_for_database.import_from_file(
        power_tower_surround_path().string()));

    SolTrace::GUI::Data::Database database("round-trip-trace");
    database.import(source_for_database);

    auto exported_result = database.export_to_simdata();
    ASSERT_TRUE(export_succeeded(exported_result));

    auto exported = exported_result.get_success();
    ASSERT_NE(exported, nullptr);
    ASSERT_NE(exported->data, nullptr);

    configure_tiny_deterministic_run(*exported->data);

    SD::SimulationData source_for_expected;
    ASSERT_TRUE(source_for_expected.import_from_file(
        power_tower_surround_path().string()));

    SolTrace::GUI::Data::Database expected_database("round-trip-trace-expected");
    expected_database.import(source_for_expected);

    auto expected_exported_result = expected_database.export_to_simdata();
    ASSERT_TRUE(export_succeeded(expected_exported_result));

    auto expected_exported = expected_exported_result.get_success();
    ASSERT_NE(expected_exported, nullptr);
    ASSERT_NE(expected_exported->data, nullptr);
    configure_tiny_deterministic_run(*expected_exported->data);

    auto staged_result   = run_native_trace(original);
    auto expected_result = run_native_trace(*expected_exported->data);
    auto actual_result   = run_native_trace(*exported->data);

    expect_sun_box_near(
        *actual_result, *staged_result, false /* compare_sun_ray_count */);
    expect_sun_box_near(*actual_result, *expected_result);

    auto expected_records = collect_ray_records_by_id(*expected_result);
    auto actual_records   = collect_ray_records_by_id(*actual_result);

    ASSERT_FALSE(expected_records.empty());
    ASSERT_EQ(actual_records.size(), expected_records.size());

    size_t compared = 0;
    for (auto const& [ray_id, expected_record] : expected_records) {
        auto actual_iter = actual_records.find(ray_id);
        ASSERT_NE(actual_iter, actual_records.end())
            << "missing actual ray id " << ray_id;

        expect_ray_record_near(*actual_iter->second, *expected_record, ray_id);

        compared++;
        if (compared >= 5) break;
    }
}
