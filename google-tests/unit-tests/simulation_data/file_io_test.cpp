#include <gtest/gtest.h>

#include <fstream>
#include <functional>

#include <aperture.hpp>
#include <surface.hpp>
#include <constants.hpp>
#include <json_helpers.hpp>
#include <json_schema.hpp>
#include <native_runner.hpp>
#include <simulation_data_export.hpp>
#include <simulation_result_export.hpp>

#include "common.hpp"

namespace SolTrace { namespace Data { /* forward declare in case of missing header resolution */ surface_ptr make_surface_from_json(const nlohmann::ordered_json&); } }

void get_default_element_base(nlohmann::ordered_json& jnode)
{
    jnode["active"] = true;
    jnode["virtual_flag"] = false;
    jnode["my_id"] = 1;
    jnode["my_name"] = "";
    jnode["stage"] = 0;
    jnode["origin"] = SolTrace::Data::to_array(glm::dvec3(0, 0, 0));
    jnode["aim"] = SolTrace::Data::to_array(glm::dvec3(0, 0, 0));
    jnode["zrot"] = 0;
}

void inline_geometries_for_legacy_schema(nlohmann::ordered_json& root)
{
    const auto geometries = root.at("geometries");
    std::function<void(nlohmann::ordered_json&)> process =
        [&](nlohmann::ordered_json& element) {
            if (element.contains("geom_id")) {
                const auto geometry =
                    geometries.at(std::to_string(
                        element.at("geom_id").get<geometry_id>()));
                element["aperture"] = geometry.at("aperture");
                element["surface"] = geometry.at("surface");
                element.erase("geom_id");
            }
            if (element.contains("elements") &&
                element["elements"].is_structured()) {
                for (auto& [key, child] : element["elements"].items()) {
                    process(child);
                }
            }
        };
    for (auto& [key, element] : root.at("elements").items()) {
        process(element);
    }
    root.erase("geometries");
    root["schema_version"] = "2026.07.15";
}

void get_default_single_element(nlohmann::ordered_json& jnode,
                                uint64_t opt_id,
                                geometry_id geom_id)
{
    get_default_element_base(jnode);
    jnode["is_single"] = true;
    jnode["aim"] = SolTrace::Data::to_array(glm::dvec3(0, 1, 0));
    jnode["opt_id"] = opt_id;
    jnode["geom_id"] = geom_id;
}

void get_default_optical_set(nlohmann::ordered_json& jnode)
{
    jnode["my_type"] = SolTrace::Data::InteractionTypeMap.at(SolTrace::Data::InteractionType::REFLECTION);
    jnode["my_name"] = "default";
    jnode["refraction_index_front"] = 1.1;
    jnode["refraction_index_back"]  = 1.1;

    nlohmann::ordered_json jside;
    jside["error_distribution_type"] = SolTrace::Data::DistributionTypeMap.at(SolTrace::Data::DistributionType::GAUSSIAN);
    jside["transmissivity"]          = 0.0;
    jside["reflectivity"]            = 1.0;
    jside["slope_error"]             = 0.0;
    jside["specularity_error"]       = 0.0;

    jnode["front"] = jside;
    jnode["back"]  = jside;
}

TEST(io_json, json_round_trip)
{
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path sample_path = project_root / "High Flux Solar Furnace.stinput";
    const fs::path output_path_1 = project_root / "json_test_1.json";
    const fs::path output_path_2 = project_root / "json_test_2.json";

    ASSERT_TRUE(fs::exists(sample_path)) << "Sample .stinput not found: " << sample_path.string();

    // Load original simulation from .stinput
    SimulationData sd_original;
    ASSERT_TRUE(sd_original.import_from_file(sample_path.string())) << "Failed to import stinput";

    // Export to JSON
    ASSERT_NO_THROW(sd_original.export_json_file(output_path_1.string())) << "Failed to export first JSON";

    // Import from first JSON
    SimulationData sd_round_trip;
    ASSERT_NO_THROW(sd_round_trip.import_json_file(output_path_1.string())) << "Failed to import JSON";

    // Re-export second JSON
    ASSERT_NO_THROW(sd_round_trip.export_json_file(output_path_2.string())) << "Failed to export second JSON";

    // Parse both JSON files
    std::ifstream ifs1(output_path_1);
    std::ifstream ifs2(output_path_2);
    ASSERT_TRUE(ifs1.is_open()) << "Cannot open first JSON file";
    ASSERT_TRUE(ifs2.is_open()) << "Cannot open second JSON file";

    json root1;
    json root2;
    try {
        root1 = json::parse(ifs1);
        root2 = json::parse(ifs2);
    }
    catch (const std::exception& e) {
        FAIL() << "JSON parse failure: " << e.what();
    }

    // Basic schema/version checks
    ASSERT_TRUE(root1.contains("schema_version"));
    ASSERT_TRUE(root2.contains("schema_version"));
    EXPECT_EQ(root1["schema_version"], root2["schema_version"]);

    // Simulation parameters
    ASSERT_TRUE(root1.contains("simulation_parameters"));
    ASSERT_TRUE(root2.contains("simulation_parameters"));
    EXPECT_EQ(root1["simulation_parameters"], root2["simulation_parameters"]);

    // Ray sources
    ASSERT_TRUE(root1.contains("ray_sources"));
    ASSERT_TRUE(root2.contains("ray_sources"));
    EXPECT_EQ(root1["ray_sources"], root2["ray_sources"]);

    // Elements
    ASSERT_TRUE(root1.contains("elements"));
    ASSERT_TRUE(root2.contains("elements"));
    EXPECT_EQ(root1["elements"], root2["elements"]);

    // Global sanity checks against SimulationData instances
    EXPECT_EQ(root1["number_of_elements"], root2["number_of_elements"]);
    EXPECT_EQ(sd_original.get_number_of_elements(), sd_round_trip.get_number_of_elements());
    EXPECT_EQ(sd_original.get_number_of_ray_sources(), sd_round_trip.get_number_of_ray_sources());

    // Full structural equality
    ASSERT_TRUE(root1 == root2);

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path_1, ec);
        fs::remove(output_path_2, ec);
    }
}

TEST(io_json, large_field_comparison)
{
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path sample_path = project_root / "Power-tower-surround_singlefacet_large_afternoon.stinput";
    const fs::path output_path = project_root / "number_elements_test.json";

    ASSERT_TRUE(fs::exists(sample_path)) << "Sample .stinput not found: " << sample_path.string();

    // Load original simulation from .stinput
    SimulationData sd_original;
    ASSERT_TRUE(sd_original.import_from_file(sample_path.string())) << "Failed to import stinput";

    // Export to JSON
    ASSERT_NO_THROW(sd_original.export_json_file(output_path.string())) << "Failed to export first JSON";

    // Import from first JSON
    SimulationData sd_round_trip;
    ASSERT_NO_THROW(sd_round_trip.import_json_file(output_path.string())) << "Failed to import JSON";

    // Compare number of elements
    int N_elements_original = sd_original.get_number_of_elements();
    int N_elements_round_trip = sd_round_trip.get_number_of_elements();
    ASSERT_TRUE(N_elements_original == N_elements_round_trip) << "Element number is not equal";

    // Compare number of sources
    int N_sources_original = sd_original.get_number_of_ray_sources();
    int N_sources_round_trip = sd_round_trip.get_number_of_ray_sources();
    ASSERT_TRUE(N_sources_original == N_sources_round_trip) << "Ray sources number is not equal";

    // Compare number of rays
    int N_rays_original = sd_original.get_number_of_rays();
    int N_rays_round_trip = sd_round_trip.get_number_of_rays();
    ASSERT_TRUE(N_rays_original == N_rays_round_trip) << "Ray number is not equal";

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, precision_comparison)
{
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path output_path = project_root / "precision_comparison_test.json";

    // Make simulation data
    SimulationData sd_original;
    SimulationParameters& simpar_original = sd_original.get_simulation_parameters();
    simpar_original.latitude = SolTrace::Data::PI / 2.;
    simpar_original.longitude = 1.5816981651658435135814384351384351385143845;
    simpar_original.tolerance = 1e-90;
    simpar_original.seed = static_cast<int>(15654681468168136541ull);

    // Add sun
    auto sun = make_ray_source<Sun>();
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    sun->set_shape(SolTrace::Data::SunShape::GAUSSIAN, 1.0, nan, nan, {}, {});
    sd_original.add_ray_source(sun);

    // Export to JSON
    ASSERT_NO_THROW(sd_original.export_json_file(output_path.string())) << "Failed to export first JSON";

    // Import from first JSON
    SimulationData sd_round_trip;
    ASSERT_NO_THROW(sd_round_trip.import_json_file(output_path.string())) << "Failed to import JSON";

    // Compare sim parameters
    SimulationParameters& simpar_round_trip = sd_round_trip.get_simulation_parameters();
    EXPECT_DOUBLE_EQ(simpar_original.latitude, simpar_round_trip.latitude);
    EXPECT_DOUBLE_EQ(simpar_original.longitude, simpar_round_trip.longitude);
    EXPECT_DOUBLE_EQ(simpar_original.tolerance, simpar_round_trip.tolerance);
    EXPECT_EQ(simpar_original.seed, simpar_round_trip.seed);

    // Compare sun nan parameters
    double half_width_original = sd_original.get_ray_source()->get_half_width();
    double half_width_round_trip = sd_round_trip.get_ray_source()->get_half_width();
    double csr_original = sd_original.get_ray_source()->get_circumsolar_ratio();
    double csr_round_trip = sd_round_trip.get_ray_source()->get_circumsolar_ratio();

    EXPECT_TRUE(std::isnan(half_width_original) && std::isnan(half_width_round_trip));
    EXPECT_TRUE(std::isnan(csr_original) && std::isnan(csr_round_trip));

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, empty_case)
{
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path output_path = project_root / "empty_case.json";

    // Make simulation data
    SimulationData sd_original;

    // Export
    ASSERT_NO_THROW(sd_original.export_json_file(output_path.string())) << "Failed to export first JSON";

    // Import from first JSON
    SimulationData sd_round_trip;
    ASSERT_NO_THROW(sd_round_trip.import_json_file(output_path.string())) << "Failed to import JSON";

    // Check number of elements
    EXPECT_TRUE(sd_round_trip.get_number_of_elements() == 0);
    EXPECT_TRUE(sd_round_trip.get_number_of_ray_sources() == 0);

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, invalid_sun_shape)
{
    namespace fs = std::filesystem;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path output_path = project_root / "invalid_sun_shape.json";

    // Make simulation data
    SimulationData sd;
    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_shape(SunShape::GAUSSIAN, 0.01, 0.0, 0.0);
    sd.add_ray_source(sun);

    // Export JSON
    sd.export_json_file(output_path.string());

    // Tamper JSON
    nlohmann::ordered_json root;
    {
        std::ifstream ifs(output_path);
        ifs >> root;
    }
    root["ray_sources"]["0"]["my_shape"] = "Ellipse"; // invalid
    {
        std::ofstream ofs(output_path, std::ios::trunc);
        ofs << root.dump(SolTrace::Data::kJsonIndentSpaces);
    }

    SimulationData sd2;
    EXPECT_THROW(sd2.import_json_file(output_path.string()), std::runtime_error);

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, invalid_source_type)
{
    namespace fs = std::filesystem;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path output_path = project_root / "invalid_source_type.json";

    SimulationData sd;
    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_shape(SunShape::GAUSSIAN, 0.01, 0.0, 0.0);
    sd.add_ray_source(sun);

    // Export JSON
    sd.export_json_file(output_path.string());

    // Tamper JSON
    nlohmann::ordered_json root;
    {
        std::ifstream ifs(output_path.string());
        ifs >> root;
    }
    root["ray_sources"]["0"]["source_type"] = "The Moon"; // invalid
    {
        std::ofstream ofs(output_path.string(), std::ios::trunc);
        ofs << root.dump(2);
    }

    SimulationData sd2;
    EXPECT_THROW(sd2.import_json_file(output_path.string()), std::runtime_error);

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, multi_ray_source)
{
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path output_path = project_root / "multi_ray_source.json";

    // Make simulation data
    SimulationData sd_original;

    // Add sun
    auto sun = make_ray_source<Sun>();
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    sun->set_shape(SolTrace::Data::SunShape::GAUSSIAN, 1.0, nan, nan, {}, {});
    sd_original.add_ray_source(sun);

    auto sun2 = make_ray_source<Sun>();
    sun2->set_shape(SolTrace::Data::SunShape::GAUSSIAN, 1.0, nan, nan, {}, {});
    sd_original.add_ray_source(sun2);

    // Export to JSON
    ASSERT_NO_THROW(sd_original.export_json_file(output_path.string())) << "Failed to export first JSON";

    // Import from first JSON
    SimulationData sd_round_trip;
    ASSERT_NO_THROW(sd_round_trip.import_json_file(output_path.string())) << "Failed to import JSON";

    // Check ray sources
    EXPECT_EQ(sd_original.get_number_of_ray_sources(), sd_round_trip.get_number_of_ray_sources());
    EXPECT_EQ(sd_round_trip.get_number_of_ray_sources(), 2);

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, performance_comparison)
{
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;
    using SolTrace::Runner::RunnerStatus;
    using SolTrace::NativeRunner::NativeRunner;
    using SolTrace::NativeRunner::TRayData;
    using SolTrace::NativeRunner::tstage_ptr;
    using SolTrace::NativeRunner::TSystem;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path sample_path = project_root / "High Flux Solar Furnace.stinput";
    const fs::path output_path_1 = project_root / "json_test_1.json";
    const fs::path output_path_2 = project_root / "json_test_2.json";

    ASSERT_TRUE(fs::exists(sample_path)) << "Sample .stinput not found: " << sample_path.string();

    // Load original simulation from .stinput
    SimulationData sd_original;
    ASSERT_TRUE(sd_original.import_from_file(sample_path.string())) << "Failed to import stinput";

    // Export to JSON
    ASSERT_NO_THROW(sd_original.export_json_file(output_path_1.string())) << "Failed to export first JSON";

    // Import from first JSON
    SimulationData sd_round_trip;
    ASSERT_NO_THROW(sd_round_trip.import_json_file(output_path_1.string())) << "Failed to import JSON";

    // Run original case
    NativeRunner runner;
    RunnerStatus sts;
    sts = runner.initialize();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS) << "runner.initialize() failed";
    sts = runner.setup_simulation(&sd_original);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS) << "runner.setup_simulation() failed";
    sts = runner.run_simulation();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS) << "runner.run_simulation() failed";
    SimulationResult result_original;
    sts = runner.report_simulation(&result_original, 0);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS) << "runner.report_simulation() failed";

    // Run round trip case
    NativeRunner runner_round_trip;
    sts = runner_round_trip.initialize();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS) << "runner_round_trip.initialize() failed";
    sts = runner_round_trip.setup_simulation(&sd_round_trip);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS) << "runner_round_trip.setup_simulation() failed";
    sts = runner_round_trip.run_simulation();
    ASSERT_EQ(sts, RunnerStatus::SUCCESS) << "runner_round_trip.run_simulation() failed";
    SimulationResult result_round_trip;
    sts = runner_round_trip.report_simulation(&result_round_trip, 0);
    ASSERT_EQ(sts, RunnerStatus::SUCCESS) << "runner_round_trip.report_simulation() failed";
    // Compare number of records
    ASSERT_EQ(result_original.get_number_of_records(), result_round_trip.get_number_of_records());

    // Loop through each result set and compare
    for (int i = 0; i < result_original.get_number_of_records(); ++i)
    {
        ray_record_ptr rr_o = result_original[i];
        ray_record_ptr rr_r = result_round_trip[i];

        ASSERT_EQ(rr_o->get_number_of_interactions(),
            rr_r->get_number_of_interactions());

        for (int_fast64_t k = 0; k < rr_o->get_number_of_interactions(); ++k)
        {
            // Event & element IDs
            ASSERT_EQ(rr_o->get_event(k), rr_r->get_event(k));
            ASSERT_EQ(rr_o->get_element(k), rr_r->get_element(k));

            // Positions
            glm::dvec3 pos_o; glm::dvec3 pos_r;
            rr_o->get_position(k, pos_o);
            rr_r->get_position(k, pos_r);
            EXPECT_DOUBLE_EQ(pos_o[0], pos_r[0]);
            EXPECT_DOUBLE_EQ(pos_o[1], pos_r[1]);
            EXPECT_DOUBLE_EQ(pos_o[2], pos_r[2]);

            // Directions
            glm::dvec3 dir_o; glm::dvec3 dir_r;
            rr_o->get_direction(k, dir_o);
            rr_r->get_direction(k, dir_r);
            EXPECT_DOUBLE_EQ(dir_o[0], dir_r[0]);
            EXPECT_DOUBLE_EQ(dir_o[1], dir_r[1]);
            EXPECT_DOUBLE_EQ(dir_o[2], dir_r[2]);
        }

    }

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path_1, ec);
        fs::remove(output_path_2, ec);
    }
}

TEST(io_json, missing_key)
{
    namespace fs = std::filesystem;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path output_path = project_root / "missing_key.json";

    // Make simulation data
    SimulationData sd;

    // Export JSON
    sd.export_json_file(output_path.string());

    // Tamper JSON
    nlohmann::ordered_json root;
    {
        std::ifstream ifs(output_path);
        ifs >> root;
    }
    root["simulation_parameters"].erase("include_sun_shape_errors");
    {
        std::ofstream ofs(output_path, std::ios::trunc);
        ofs << root.dump(SolTrace::Data::kJsonIndentSpaces);
    }

    SimulationData sd2;
    EXPECT_THROW(sd2.import_json_file(output_path.string()), nlohmann::json_abi_v3_11_3::detail::out_of_range);

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, apertures_read)
{
    using json = nlohmann::ordered_json;

    // ANNULUS
    json jannulus;
    jannulus["aperture_type"] = SolTrace::Data::ApertureTypeMap.at(ApertureType::ANNULUS);
    jannulus["inner_radius"] = 1;
    jannulus["outer_radius"] = 2;
    jannulus["arc_angle"] = 1;
    EXPECT_NO_THROW(Aperture::make_aperture_from_json(jannulus));
    auto ann_ptr = Aperture::make_aperture_from_json(jannulus);
    auto ann_cast = dynamic_cast<Annulus*>(ann_ptr.get());
    ASSERT_TRUE(ann_cast != nullptr);
    EXPECT_DOUBLE_EQ(1, ann_cast->inner_radius);
    EXPECT_DOUBLE_EQ(2, ann_cast->outer_radius);
    EXPECT_DOUBLE_EQ(1, ann_cast->arc_angle);

    // CIRCLE
    json jcircle;
    jcircle["aperture_type"] = SolTrace::Data::ApertureTypeMap.at(ApertureType::CIRCLE);
    jcircle["diameter"] = 1;
    EXPECT_NO_THROW(Aperture::make_aperture_from_json(jcircle));
    auto circ_ptr = Aperture::make_aperture_from_json(jcircle);
    auto circ_cast = dynamic_cast<Circle*>(circ_ptr.get());
    ASSERT_TRUE(circ_cast != nullptr);
    EXPECT_DOUBLE_EQ(1, circ_cast->diameter);

    // HEXAGON
    json jhexagon;
    jhexagon["aperture_type"] = SolTrace::Data::ApertureTypeMap.at(ApertureType::HEXAGON);
    jhexagon["circumscribe_diameter"] = 3;
    EXPECT_NO_THROW(Aperture::make_aperture_from_json(jhexagon));
    auto hex_ptr = Aperture::make_aperture_from_json(jhexagon);
    auto hex_cast = dynamic_cast<Hexagon*>(hex_ptr.get());
    ASSERT_TRUE(hex_cast != nullptr);
    EXPECT_DOUBLE_EQ(3, hex_cast->circumscribe_diameter);

    // RECTANGLE
    json jrectangle;
    jrectangle["aperture_type"] = SolTrace::Data::ApertureTypeMap.at(ApertureType::RECTANGLE);
    jrectangle["x_length"] = 4;
    jrectangle["y_length"] = 5;
    jrectangle["x_coord"] = -2;
    jrectangle["y_coord"] = -2.5;
    EXPECT_NO_THROW(Aperture::make_aperture_from_json(jrectangle));
    auto rect_ptr = Aperture::make_aperture_from_json(jrectangle);
    auto rect_cast = dynamic_cast<Rectangle*>(rect_ptr.get());
    ASSERT_TRUE(rect_cast != nullptr);
    EXPECT_DOUBLE_EQ(4, rect_cast->x_length());
    EXPECT_DOUBLE_EQ(5, rect_cast->y_length());
    EXPECT_DOUBLE_EQ(-2, rect_cast->x_coord());
    EXPECT_DOUBLE_EQ(-2.5, rect_cast->y_coord());

    // EQUILATERAL_TRIANGLE
    json jtriangle_eq;
    jtriangle_eq["aperture_type"] = SolTrace::Data::ApertureTypeMap.at(ApertureType::EQUILATERAL_TRIANGLE);
    jtriangle_eq["circumscribe_diameter"] = 6;
    EXPECT_NO_THROW(Aperture::make_aperture_from_json(jtriangle_eq));
    auto eq_ptr = Aperture::make_aperture_from_json(jtriangle_eq);
    auto eq_cast = dynamic_cast<EquilateralTriangle*>(eq_ptr.get());
    ASSERT_TRUE(eq_cast != nullptr);
    EXPECT_DOUBLE_EQ(6, eq_cast->circumscribe_diameter);

    // IRREGULAR_TRIANGLE
    json jtriangle_ir;
    jtriangle_ir["aperture_type"] = SolTrace::Data::ApertureTypeMap.at(ApertureType::IRREGULAR_TRIANGLE);
    jtriangle_ir["x1"] = 0; jtriangle_ir["y1"] = 0;
    jtriangle_ir["x2"] = 1; jtriangle_ir["y2"] = 0;
    jtriangle_ir["x3"] = 0; jtriangle_ir["y3"] = 1;
    EXPECT_NO_THROW(Aperture::make_aperture_from_json(jtriangle_ir));
    auto irtri_ptr = Aperture::make_aperture_from_json(jtriangle_ir);
    auto irtri_cast = dynamic_cast<IrregularTriangle*>(irtri_ptr.get());
    ASSERT_TRUE(irtri_cast != nullptr);
    EXPECT_DOUBLE_EQ(0, irtri_cast->x1);
    EXPECT_DOUBLE_EQ(0, irtri_cast->y1);
    EXPECT_DOUBLE_EQ(1, irtri_cast->x2);
    EXPECT_DOUBLE_EQ(0, irtri_cast->y2);
    EXPECT_DOUBLE_EQ(0, irtri_cast->x3);
    EXPECT_DOUBLE_EQ(1, irtri_cast->y3);

    // IRREGULAR_QUADRILATERAL
    json jquad_ir;
    jquad_ir["aperture_type"] = SolTrace::Data::ApertureTypeMap.at(ApertureType::IRREGULAR_QUADRILATERAL);
    jquad_ir["x1"] = 0; jquad_ir["y1"] = 0;
    jquad_ir["x2"] = 2; jquad_ir["y2"] = 0;
    jquad_ir["x3"] = 2; jquad_ir["y3"] = 1;
    jquad_ir["x4"] = 0; jquad_ir["y4"] = 1;
    EXPECT_NO_THROW(Aperture::make_aperture_from_json(jquad_ir));
    auto irquad_ptr = Aperture::make_aperture_from_json(jquad_ir);
    auto irquad_cast = dynamic_cast<IrregularQuadrilateral*>(irquad_ptr.get());
    ASSERT_TRUE(irquad_cast != nullptr);
    EXPECT_DOUBLE_EQ(0, irquad_cast->x1);
    EXPECT_DOUBLE_EQ(0, irquad_cast->y1);
    EXPECT_DOUBLE_EQ(2, irquad_cast->x2);
    EXPECT_DOUBLE_EQ(0, irquad_cast->y2);
    EXPECT_DOUBLE_EQ(2, irquad_cast->x3);
    EXPECT_DOUBLE_EQ(1, irquad_cast->y3);
    EXPECT_DOUBLE_EQ(0, irquad_cast->x4);
    EXPECT_DOUBLE_EQ(1, irquad_cast->y4);

    // No aperture type
    json jmissing;
    jmissing["radius"] = 0;
    EXPECT_THROW(Aperture::make_aperture_from_json(jmissing), std::invalid_argument);

    // Unknown aperture type
    json junknown;
    junknown["aperture_type"] = SolTrace::Data::ApertureTypeMap.at(ApertureType::APERTURE_UNKNOWN);
    EXPECT_THROW(Aperture::make_aperture_from_json(junknown), std::invalid_argument);

    int x = 0;
}

TEST(io_json, apertures_write)
{
    using json = nlohmann::ordered_json;

    // ANNULUS
    json jannulus;
    double ri = 1;
    double ro = 2;
    double arc = 1;
    auto annulus = make_aperture<Annulus>(ri, ro, arc);
    ASSERT_NO_THROW(annulus->write_json(jannulus));
    EXPECT_DOUBLE_EQ(ri, jannulus["inner_radius"]);
    EXPECT_DOUBLE_EQ(ro, jannulus["outer_radius"]);
    EXPECT_DOUBLE_EQ(arc, jannulus["arc_angle"]);
    EXPECT_TRUE(jannulus["aperture_type"] == SolTrace::Data::ApertureTypeMap.at(ApertureType::ANNULUS));

    // CIRCLE
    json jcircle;
    double cdiam = 1;
    auto circle = make_aperture<Circle>(cdiam);
    ASSERT_NO_THROW(circle->write_json(jcircle));
    EXPECT_DOUBLE_EQ(cdiam, jcircle["diameter"]);
    EXPECT_TRUE(jcircle["aperture_type"] == SolTrace::Data::ApertureTypeMap.at(ApertureType::CIRCLE));

    // HEXAGON
    json jhexagon;
    double hdiam = 3;
    auto hexagon = make_aperture<Hexagon>(hdiam);
    ASSERT_NO_THROW(hexagon->write_json(jhexagon));
    EXPECT_DOUBLE_EQ(hdiam, jhexagon["circumscribe_diameter"]);
    EXPECT_TRUE(jhexagon["aperture_type"] == SolTrace::Data::ApertureTypeMap.at(ApertureType::HEXAGON));

    // RECTANGLE
    json jrectangle;
    double xlen = 4;
    double ylen = 5;
    double xl = -2;
    double yl = -2.5;
    auto rectangle = make_aperture<Rectangle>(xlen, ylen, xl, yl);
    ASSERT_NO_THROW(rectangle->write_json(jrectangle));
    EXPECT_DOUBLE_EQ(xlen, jrectangle["x_length"]);
    EXPECT_DOUBLE_EQ(ylen, jrectangle["y_length"]);
    EXPECT_DOUBLE_EQ(xl, jrectangle["x_coord"]);
    EXPECT_DOUBLE_EQ(yl, jrectangle["y_coord"]);
    EXPECT_TRUE(jrectangle["aperture_type"] == SolTrace::Data::ApertureTypeMap.at(ApertureType::RECTANGLE));

    // EQUILATERAL_TRIANGLE
    json jtriangle_eq;
    double eqdiam = 6;
    auto triangle_eq = make_aperture<EquilateralTriangle>(eqdiam);
    ASSERT_NO_THROW(triangle_eq->write_json(jtriangle_eq));
    EXPECT_DOUBLE_EQ(eqdiam, jtriangle_eq["circumscribe_diameter"]);
    EXPECT_TRUE(jtriangle_eq["aperture_type"] == SolTrace::Data::ApertureTypeMap.at(ApertureType::EQUILATERAL_TRIANGLE));

    // IRREGULAR_TRIANGLE
    json jtriangle_ir;
    double t1x = 0; double t1y = 0;
    double t2x = 1; double t2y = 0;
    double t3x = 0; double t3y = 1;
    auto triangle_ir = make_aperture<IrregularTriangle>(t1x, t1y, t2x, t2y, t3x, t3y);
    ASSERT_NO_THROW(triangle_ir->write_json(jtriangle_ir));
    EXPECT_DOUBLE_EQ(t1x, jtriangle_ir["x1"]);
    EXPECT_DOUBLE_EQ(t1y, jtriangle_ir["y1"]);
    EXPECT_DOUBLE_EQ(t2x, jtriangle_ir["x2"]);
    EXPECT_DOUBLE_EQ(t2y, jtriangle_ir["y2"]);
    EXPECT_DOUBLE_EQ(t3x, jtriangle_ir["x3"]);
    EXPECT_DOUBLE_EQ(t3y, jtriangle_ir["y3"]);
    EXPECT_TRUE(jtriangle_ir["aperture_type"] == SolTrace::Data::ApertureTypeMap.at(ApertureType::IRREGULAR_TRIANGLE));

    // IRREGULAR_QUADRILATERAL
    json jquad_ir;
    double q1x = 0; double q1y = 0;
    double q2x = 2; double q2y = 0;
    double q3x = 2; double q3y = 1;
    double q4x = 0; double q4y = 1;
    auto quad_ir = make_aperture<IrregularQuadrilateral>(q1x, q1y, q2x, q2y, q3x, q3y, q4x, q4y);
    ASSERT_NO_THROW(quad_ir->write_json(jquad_ir));
    EXPECT_DOUBLE_EQ(q1x, jquad_ir["x1"]);
    EXPECT_DOUBLE_EQ(q1y, jquad_ir["y1"]);
    EXPECT_DOUBLE_EQ(q2x, jquad_ir["x2"]);
    EXPECT_DOUBLE_EQ(q2y, jquad_ir["y2"]);
    EXPECT_DOUBLE_EQ(q3x, jquad_ir["x3"]);
    EXPECT_DOUBLE_EQ(q3y, jquad_ir["y3"]);
    EXPECT_DOUBLE_EQ(q4x, jquad_ir["x4"]);
    EXPECT_DOUBLE_EQ(q4y, jquad_ir["y4"]);
    EXPECT_TRUE(jquad_ir["aperture_type"] == SolTrace::Data::ApertureTypeMap.at(ApertureType::IRREGULAR_QUADRILATERAL));
}

TEST(io_json, surface_read)
{
    using json = nlohmann::ordered_json;

    // CONE
    json jcone;
    jcone["surface_type"] = SolTrace::Data::SurfaceTypeMap.at(SolTrace::Data::CONE);
    jcone["half_angle"] = 1;
    EXPECT_NO_THROW(SolTrace::Data::make_surface_from_json(jcone));
    auto cone_ptr = SolTrace::Data::make_surface_from_json(jcone);
    auto cone_cast = dynamic_cast<SolTrace::Data::Cone*>(cone_ptr.get());
    ASSERT_TRUE(cone_cast != nullptr);
    EXPECT_DOUBLE_EQ(1, cone_cast->half_angle);

    // CYLINDER
    json jcyl;
    jcyl["surface_type"] = SolTrace::Data::SurfaceTypeMap.at(SolTrace::Data::CYLINDER);
    jcyl["radius"] = 2;
    EXPECT_NO_THROW(SolTrace::Data::make_surface_from_json(jcyl));
    auto cyl_ptr = SolTrace::Data::make_surface_from_json(jcyl);
    auto cyl_cast = dynamic_cast<SolTrace::Data::Cylinder*>(cyl_ptr.get());
    ASSERT_TRUE(cyl_cast != nullptr);
    EXPECT_DOUBLE_EQ(2, cyl_cast->radius);

    // FLAT
    json jflat;
    jflat["surface_type"] = SolTrace::Data::SurfaceTypeMap.at(SolTrace::Data::FLAT);
    EXPECT_NO_THROW(SolTrace::Data::make_surface_from_json(jflat));
    auto flat_ptr = SolTrace::Data::make_surface_from_json(jflat);
    auto flat_cast = dynamic_cast<SolTrace::Data::Flat*>(flat_ptr.get());
    ASSERT_TRUE(flat_cast != nullptr);

    // PARABOLA
    json jpara;
    jpara["surface_type"] = SolTrace::Data::SurfaceTypeMap.at(SolTrace::Data::PARABOLA);
    jpara["vertex_curv_x"] = 3;
    jpara["vertex_curv_y"] = 4;
    EXPECT_NO_THROW(SolTrace::Data::make_surface_from_json(jpara));
    auto para_ptr = SolTrace::Data::make_surface_from_json(jpara);
    auto para_cast = dynamic_cast<SolTrace::Data::Parabola*>(para_ptr.get());
    ASSERT_TRUE(para_cast != nullptr);
    EXPECT_DOUBLE_EQ(3, para_cast->vertex_curv_x);
    EXPECT_DOUBLE_EQ(4, para_cast->vertex_curv_y);

    // SPHERE
    json jsphere;
    jsphere["surface_type"] = SolTrace::Data::SurfaceTypeMap.at(SolTrace::Data::SPHERE);
    jsphere["vertex_curv"] = 5;
    EXPECT_NO_THROW(SolTrace::Data::make_surface_from_json(jsphere));
    auto sphere_ptr = SolTrace::Data::make_surface_from_json(jsphere);
    auto sphere_cast = dynamic_cast<SolTrace::Data::Sphere*>(sphere_ptr.get());
    ASSERT_TRUE(sphere_cast != nullptr);
    EXPECT_DOUBLE_EQ(5, sphere_cast->vertex_curv);

    // No surface type
    json jmissing;
    jmissing["radius"] = 0;
    EXPECT_THROW(SolTrace::Data::make_surface_from_json(jmissing), std::invalid_argument);

    // Unknown surface type
    json junknown;
    junknown["surface_type"] = SolTrace::Data::SurfaceTypeMap.at(SolTrace::Data::SURFACE_UNKNOWN);
    EXPECT_THROW(SolTrace::Data::make_surface_from_json(junknown), std::invalid_argument);

    int x = 0;
}

TEST(io_json, stage_read_fail)
{
    using json = nlohmann::ordered_json;
    json jstage;
    get_default_element_base(jstage);
    jstage["is_stage"] = false;
    jstage["elements"] = json::object(); // Empty node

    // Try to make stage
    SimulationData sd;
    EXPECT_THROW(new_stage(sd, jstage, nullptr, nullptr), std::invalid_argument);

}

TEST(io_json, version_control)
{
    namespace fs = std::filesystem;

    const fs::path project_root(PROJECT_DIR);
    const fs::path sample_path = project_root / "sample_ver_20251112.json";

    SimulationData sd;
    ASSERT_NO_THROW(sd.import_json_file(sample_path.string()))
        << "Failed to import JSON";

    // Verify the legacy file's elements survived the upgrade
    EXPECT_GT(sd.get_number_of_elements(), 0);

    // Round-trip: re-export and confirm it's tagged with current schema
    const fs::path output_path = project_root / "version_control_roundtrip.json";
    ASSERT_NO_THROW(sd.export_json_file(output_path.string()));

    nlohmann::ordered_json root;
    {
        std::ifstream ifs(output_path);
        ifs >> root;
    }
    EXPECT_EQ(root["schema_version"], SolTrace::Data::kSchemaVersion);
    ASSERT_TRUE(root.contains("optical_properties"));
    EXPECT_FALSE(root["optical_properties"].empty());

    std::error_code ec;
    fs::remove(output_path, ec);
}

TEST(io_json, upgrade_no_op_for_current_version)
{
    namespace fs = std::filesystem;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path output_path = project_root / "no_upgrade_needed.json";

    // Make simulation data already at the current schema version
    SimulationData sd_original;
    auto sun = SolTrace::Data::make_ray_source<Sun>();
    sun->set_shape(SunShape::GAUSSIAN, 0.01, 0.0, 0.0);
    sd_original.add_ray_source(sun);

    ASSERT_NO_THROW(sd_original.export_json_file(output_path.string()));

    // Loading a file already at the current version should not trigger
    // the upgrade path and should load without error.
    SimulationData sd_loaded;
    ASSERT_NO_THROW(sd_loaded.import_json_file(output_path.string()));

    EXPECT_EQ(sd_original.get_number_of_elements(),
              sd_loaded.get_number_of_elements());
    EXPECT_EQ(sd_original.get_number_of_ray_sources(),
              sd_loaded.get_number_of_ray_sources());

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, upgrade_parabola_focal_length_to_curvature)
{
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;

    const fs::path project_root(PROJECT_DIR);
    const fs::path output_path = project_root / "legacy_parabola.json";

    // Build a current-schema file with four elements, then rewrite it
    // into the 2026.07.15 format with focal-length parabolas.
    SimulationData sd;
    OpticalPropertySet optics(InteractionType::REFLECTION, "test_optics");
    optics.set_ideal_reflection(OpticalSide::Both);
    optics.set_errors(OpticalSide::Both, DistributionType::NONE, 0.0, 0.0);
    auto optics_ref = sd.add_optical_property_set(optics);
    for (int i = 0; i < 4; ++i) {
        auto el = sd.create_element<SingleElement>();
        el->set_geometry(sd.find_or_add_geometry(
            Geometry("Legacy parabola test",
                     SolTrace::Data::make_aperture<Circle>(2.0),
                     SolTrace::Data::make_surface<Parabola>(1.0, 1.0))));
        el->set_optical_property_set(optics_ref);
        el.commit();
    }
    ASSERT_NO_THROW(sd.export_json_file(output_path.string()));

    json root;
    {
        std::ifstream ifs(output_path);
        ifs >> root;
    }
    root["schema_version"] = "2026.07.15";

    const std::string para_type =
        SolTrace::Data::SurfaceTypeMap.at(SolTrace::Data::PARABOLA);
    auto legacy_surface = [&](json fx, json fy) {
        json js;
        js["surface_type"]   = para_type;
        js["focal_length_x"] = fx;
        js["focal_length_y"] = fy;
        return js;
    };

    std::vector<std::string> keys;
    for (auto& [key, jel] : root["elements"].items()) keys.push_back(key);
    ASSERT_EQ(keys.size(), 4u);
    inline_geometries_for_legacy_schema(root);
    root["elements"][keys[0]]["surface"] = legacy_surface(2.0, 4.0);     // finite
    root["elements"][keys[1]]["surface"] = legacy_surface(2.0, nullptr); // inf saved as null
    root["elements"][keys[2]]["surface"] = legacy_surface(2.0, 0.0);     // legacy 0 = flat
    root["elements"][keys[3]]["surface"] = legacy_surface(nullptr, 0.0); // flat both ways
    {
        std::ofstream ofs(output_path, std::ios::trunc);
        ofs << root.dump(SolTrace::Data::kJsonIndentSpaces);
    }

    SimulationData sd_loaded;
    std::string log;
    ASSERT_NO_THROW(SolTrace::Data::load_json_file(sd_loaded, output_path.string(), &log));
    EXPECT_NE(log.find("2026.07.15 -> 2026.11.11"), std::string::npos);

    // Re-export and inspect the upgraded surfaces
    ASSERT_NO_THROW(sd_loaded.export_json_file(output_path.string()));
    json upgraded;
    {
        std::ifstream ifs(output_path);
        ifs >> upgraded;
    }
    EXPECT_EQ(upgraded["schema_version"], SolTrace::Data::kSchemaVersion);

    std::vector<json> surfaces;
    for (auto& [key, jel] : upgraded["elements"].items()) {
        surfaces.push_back(upgraded["geometries"]
                               [std::to_string(jel["geom_id"].get<geometry_id>())]
                                   ["surface"]);
    }
    ASSERT_EQ(surfaces.size(), 4u);

    EXPECT_EQ(surfaces[0]["surface_type"], para_type);
    EXPECT_DOUBLE_EQ(surfaces[0]["vertex_curv_x"].get<double>(), 0.25);
    EXPECT_DOUBLE_EQ(surfaces[0]["vertex_curv_y"].get<double>(), 0.125);

    EXPECT_EQ(surfaces[1]["surface_type"], para_type);
    EXPECT_DOUBLE_EQ(surfaces[1]["vertex_curv_x"].get<double>(), 0.25);
    EXPECT_DOUBLE_EQ(surfaces[1]["vertex_curv_y"].get<double>(), 0.0);

    EXPECT_EQ(surfaces[2]["surface_type"], para_type);
    EXPECT_DOUBLE_EQ(surfaces[2]["vertex_curv_x"].get<double>(), 0.25);
    EXPECT_DOUBLE_EQ(surfaces[2]["vertex_curv_y"].get<double>(), 0.0);

    EXPECT_EQ(surfaces[3]["surface_type"],
              SolTrace::Data::SurfaceTypeMap.at(SolTrace::Data::FLAT));
    EXPECT_FALSE(surfaces[3].contains("focal_length_x"));

    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, upgrades_array_hierarchies_and_repairs_inexact_duplicate_composites)
{
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;

    SimulationData source;
    OpticalPropertySet optics(InteractionType::REFLECTION, "upgrade optics");
    optics.set_ideal_reflection(OpticalSide::Both);
    auto optics_ref = source.add_optical_property_set(optics);
    auto geometry = source.add_geometry(Geometry(
        "Upgrade geometry",
        make_aperture<Rectangle>(2.0, 3.0),
        make_surface<Flat>()));

    auto stage = source.create_element<StageElement>(0);
    auto composite = stage->create_child<CompositeElement>();
    auto child = composite->create_child<SingleElement>();
    child->set_geometry(geometry);
    child->set_optical_property_set(optics_ref);
    stage.commit();

    const fs::path path =
        fs::temp_directory_path() / "soltrace_array_geometry_upgrade.json";
    source.export_json_file(path.string());

    json root;
    {
        std::ifstream input(path);
        input >> root;
    }

    inline_geometries_for_legacy_schema(root);
    const json current_optics = root.at("optical_properties").at("0");
    auto legacy_side = [&](const char* side_name) {
        json side;
        side["my_type"] = current_optics.at("my_type");
        side["refraction_index_front"] =
            current_optics.at("refraction_index_front");
        side["refraction_index_back"] =
            current_optics.at("refraction_index_back");
        const auto& properties = current_optics.at(side_name);
        for (const char* field : {"error_distribution_type",
                                  "transmissivity",
                                  "reflectivity",
                                  "slope_error",
                                  "specularity_error"}) {
            side[field] = properties.at(field);
        }
        return side;
    };
    const json legacy_front = legacy_side("front");
    const json legacy_back = legacy_side("back");
    std::function<void(json&)> downgrade_optics = [&](json& element) {
        if (element.value("is_single", false)) {
            element["optics_front"] = legacy_front;
            element["optics_back"] = legacy_back;
            element.erase("opt_id");
        }
        if (element.contains("elements") &&
            element["elements"].is_structured()) {
            for (auto& [key, nested] : element["elements"].items()) {
                downgrade_optics(nested);
            }
        }
    };
    for (auto& [key, element] : root["elements"].items()) {
        downgrade_optics(element);
    }
    root.erase("optical_properties");

    json legacy_stage = root["elements"].begin().value();
    json legacy_composite =
        legacy_stage["elements"].begin().value();
    json legacy_child =
        legacy_composite["elements"].begin().value();
    legacy_composite["elements"] = json::array({legacy_child});
    legacy_stage["elements"] = json::array({legacy_composite});
    root["elements"] = json::array({legacy_stage, legacy_composite});
    root["schema_version"] = "2025.11.12";

    {
        std::ofstream output(path, std::ios::trunc);
        output << root.dump();
    }

    SimulationData loaded;
    std::string upgrade_log;
    ASSERT_NO_THROW(
        SolTrace::Data::load_json_file(loaded, path.string(), &upgrade_log));
    EXPECT_EQ(loaded.get_number_of_elements(), 1u);
    EXPECT_EQ(loaded.get_number_of_geometries(), 1u);
    EXPECT_NE(upgrade_log.find("removed 1 exact redundant"),
              std::string::npos);

    auto loaded_child = std::dynamic_pointer_cast<SingleElement>(
        loaded.get_element(child->get_id()));
    ASSERT_NE(loaded_child, nullptr);
    EXPECT_EQ(loaded_child->get_geometry_id(), geometry.id());

    // A copy that is not exact is a distinct element. It is kept, and its
    // repeated IDs (the composite and its child) are replaced.
    json mismatched = root;
    mismatched["elements"][1]["my_name"] = "Not an exact duplicate";
    {
        std::ofstream output(path, std::ios::trunc);
        output << mismatched.dump();
    }
    SimulationData repaired;
    std::string repair_log;
    ASSERT_NO_THROW(
        SolTrace::Data::load_json_file(repaired, path.string(), &repair_log));
    EXPECT_EQ(repaired.get_number_of_elements(), 2u);
    EXPECT_NE(repaired.get_element(composite->get_id()), nullptr);
    EXPECT_NE(repaired.get_element(child->get_id()), nullptr);
    EXPECT_NE(repair_log.find("cleared 0 invalid and 2 duplicate"),
              std::string::npos);
    EXPECT_EQ(repair_log.find("exact redundant"), std::string::npos);

    std::error_code ec;
    fs::remove(path, ec);
}

TEST(io_json, invalid_nested_geometry_does_not_truncate_export_destination)
{
    namespace fs = std::filesystem;
    SimulationData sd;
    OpticalPropertySet optics(InteractionType::REFLECTION, "test optics");
    auto optics_ref = sd.add_optical_property_set(optics);
    auto geometry = sd.add_geometry(Geometry(
        "Test geometry",
        make_aperture<Rectangle>(2.0, 2.0),
        make_surface<Flat>()));
    auto stage = sd.create_element<StageElement>(0);
    auto child = stage->create_child<SingleElement>();
    child->set_geometry(geometry);
    child->set_optical_property_set(optics_ref);
    stage.commit();
    child->disable();
    ASSERT_TRUE(sd.remove_geometry(geometry.id()));

    const fs::path path =
        fs::temp_directory_path() / "soltrace_invalid_geometry_export.json";
    {
        std::ofstream output(path, std::ios::trunc);
        output << "keep this file";
    }
    EXPECT_THROW(sd.export_json_file(path.string()), std::invalid_argument);
    std::ifstream input(path);
    std::string contents((std::istreambuf_iterator<char>(input)),
                         std::istreambuf_iterator<char>());
    EXPECT_EQ(contents, "keep this file");

    std::error_code ec;
    fs::remove(path, ec);
}

TEST(io_json, invalid_nested_optics_does_not_truncate_export_destination)
{
    namespace fs = std::filesystem;
    SimulationData sd;
    OpticalPropertySet optics(InteractionType::REFLECTION, "test optics");
    auto optics_ref = sd.add_optical_property_set(optics);
    auto geometry = sd.add_geometry(Geometry(
        "Test geometry",
        make_aperture<Rectangle>(2.0, 2.0),
        make_surface<Flat>()));
    auto stage = sd.create_element<StageElement>(0);
    auto child = stage->create_child<SingleElement>();
    child->set_geometry(geometry);
    child->set_optical_property_set(optics_ref);
    stage.commit();
    child->disable();
    ASSERT_TRUE(sd.remove_optical_property_set(optics_ref.id()));

    const fs::path path =
        fs::temp_directory_path() / "soltrace_invalid_optics_export.json";
    {
        std::ofstream output(path, std::ios::trunc);
        output << "keep this file";
    }
    EXPECT_THROW(sd.export_json_file(path.string()), std::invalid_argument);
    std::ifstream input(path);
    std::string contents((std::istreambuf_iterator<char>(input)),
                         std::istreambuf_iterator<char>());
    EXPECT_EQ(contents, "keep this file");

    std::error_code ec;
    fs::remove(path, ec);
}

TEST(io_json, upgrade_rejects_unknown_version)
{
    namespace fs = std::filesystem;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path output_path = project_root / "unknown_version.json";

    // Make simulation data
    SimulationData sd;
    sd.export_json_file(output_path.string());

    // Tamper with schema_version to something that is neither the
    // current version nor a version with a known upgrade path.
    nlohmann::ordered_json root;
    {
        std::ifstream ifs(output_path);
        ifs >> root;
    }
    root["schema_version"] = "1999.01.01";
    {
        std::ofstream ofs(output_path, std::ios::trunc);
        ofs << root.dump(SolTrace::Data::kJsonIndentSpaces);
    }

    SimulationData sd2;
    EXPECT_THROW(sd2.import_json_file(output_path.string()), std::runtime_error);

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, upgrade_fails_on_malformed_legacy_optics)
{
    namespace fs = std::filesystem;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path sample_path = project_root / "sample_ver_20251112.json";
    const fs::path output_path = project_root / "malformed_legacy_optics.json";

    nlohmann::ordered_json root;
    {
        std::ifstream ifs(sample_path);
        ifs >> root;
    }

    // Corrupt the first single element's optics_front by removing a
    // key required by the upgrade function.
    auto& jelements_top = root["elements"];
    ASSERT_FALSE(jelements_top.empty());
    auto& jfirst_top = jelements_top.begin().value();
    ASSERT_TRUE(jfirst_top.contains("elements"));
    auto& jfirst_single = jfirst_top["elements"].begin().value();
    ASSERT_TRUE(jfirst_single.contains("optics_front"));
    ASSERT_TRUE(jfirst_single["optics_front"].contains("transmissivity"));
    jfirst_single["optics_front"].erase("transmissivity");

    {
        std::ofstream ofs(output_path, std::ios::trunc);
        ofs << root.dump(SolTrace::Data::kJsonIndentSpaces);
    }

    SimulationData sd;
    EXPECT_THROW(sd.import_json_file(output_path.string()), std::runtime_error);

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, upgrade_fails_on_missing_elements_node)
{
    namespace fs = std::filesystem;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path sample_path = project_root / "sample_ver_20251112.json";
    const fs::path output_path = project_root / "missing_elements_node.json";

    nlohmann::ordered_json root;
    {
        std::ifstream ifs(sample_path);
        ifs >> root;
    }

    // Remove the top-level "elements" node entirely, which the
    // upgrade function requires in order to walk the element tree.
    root.erase("elements");

    {
        std::ofstream ofs(output_path, std::ios::trunc);
        ofs << root.dump(SolTrace::Data::kJsonIndentSpaces);
    }

    SimulationData sd;
    EXPECT_THROW(sd.import_json_file(output_path.string()), std::runtime_error);

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, upgrade_deduplicates_shared_optics)
{
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const fs::path sample_path = project_root / "sample_ver_20251112.json";
    const fs::path output_path = project_root / "upgrade_dedup_test.json";

    // Load legacy-format file and re-export to inspect the
    // consolidated "optical_properties" node.
    SimulationData sd;
    ASSERT_NO_THROW(sd.import_json_file(sample_path.string()));
    ASSERT_NO_THROW(sd.export_json_file(output_path.string()));

    json root;
    {
        std::ifstream ifs(output_path);
        ifs >> root;
    }

    ASSERT_TRUE(root.contains("optical_properties"));

    // The legacy sample file reuses a small number of optics sets
    // across many elements; verify the upgrade deduplicated them
    // into a shared node rather than duplicating one per element.
    // Note: root["elements"] only contains the top-level stage/composite
    // entries, so compare against the total single-element count instead.
    EXPECT_LT(root["optical_properties"].size(), sd.get_number_of_elements());
    EXPECT_GT(root["optical_properties"].size(), 0);

    // Every single element should now reference its optics via
    // "opt_id" and should no longer carry inline optics data.
    std::function<void(const json&)> check_element =
        [&](const json& jelement) {
            if (jelement.contains("elements") &&
                jelement["elements"].is_object()) {
                for (auto& [key, jchild] : jelement["elements"].items()) {
                    check_element(jchild);
                }
                return;
            }

            if (jelement.contains("is_single") &&
                jelement["is_single"] == true) {
                EXPECT_TRUE(jelement.contains("opt_id"));
                EXPECT_FALSE(jelement.contains("optics_front"));
                EXPECT_FALSE(jelement.contains("optics_back"));
            }
        };

    for (auto& [key, jelement] : root["elements"].items()) {
        check_element(jelement);
    }

    // Conditional cleanup: remove only if test passed so far.
    if (!::testing::Test::HasFailure()) {
        std::error_code ec;
        fs::remove(output_path, ec);
    }
}

TEST(io_json, element_groups)
{
    using json = nlohmann::ordered_json;
    
    // emulating SolTrace::Data::load_json_file
    SimulationData sd;

    // dummy optical set
    uint64_t opt_id_int = 0;
    SolTrace::Data::optics_id opt_id = static_cast<SolTrace::Data::optics_id>(opt_id_int);
    json j_optic;
    get_default_optical_set(j_optic);
    SolTrace::Data::OpticalPropertySet opt_set(j_optic);

    ASSERT_NO_THROW(sd.add_optical_property_set(opt_set));

    auto resolve_optics = [&sd](const optics_id id)
    {
        return sd.get_optical_property_set(id);
    };
    auto geometry = sd.add_geometry(Geometry(
        "Group test geometry",
        make_aperture<Rectangle>(4, 5, -2, -2.5),
        make_surface<Parabola>(0.5 / 3.0, 0.5 / 4.0)));
    auto resolve_geometry = [&sd](const geometry_id id)
    {
        return sd.get_geometry(id);
    };
    

    // test an element with no group
    json j_no_group;
    get_default_single_element(j_no_group, opt_id_int, geometry.id());
    auto e_no_group = new_element<SingleElement>(
        sd, j_no_group, resolve_optics, resolve_geometry);

    ASSERT_EQ(e_no_group->get_group(), -1);
    
    register_element(sd, e_no_group);
    ASSERT_EQ(sd.get_groups().size(), 0);

    // test 2 elements with a group 0
    json j_group_0_1;
    get_default_single_element(j_group_0_1, opt_id_int, geometry.id());
    j_group_0_1["group"] = 0;
    auto e_group_0_1 = new_element<SingleElement>(
        sd, j_group_0_1, resolve_optics, resolve_geometry);
    ASSERT_EQ(e_group_0_1->get_group(), 0);
    
    register_element(sd, e_group_0_1);
    ASSERT_EQ(sd.get_groups().size(), 1);
    
    json j_group_0_2;
    get_default_single_element(j_group_0_2, opt_id_int, geometry.id());
    j_group_0_2["group"] = 0;
    auto e_group_0_2 = new_element<SingleElement>(
        sd, j_group_0_2, resolve_optics, resolve_geometry);
    ASSERT_EQ(e_group_0_2->get_group(), 0);
    
    register_element(sd, e_group_0_2);
    ASSERT_EQ(sd.get_groups().size(), 1);
    
    // add group 1
    json j_group_1;
    get_default_single_element(j_group_1, opt_id_int, geometry.id());
    j_group_1["group"] = 1;
    auto e_group_1 = new_element<SingleElement>(
        sd, j_group_1, resolve_optics, resolve_geometry);
    ASSERT_EQ(e_group_1->get_group(), 1);
    
    register_element(sd, e_group_1);
    ASSERT_EQ(sd.get_groups().size(), 2);

    json j_group_0_3;
    get_default_single_element(j_group_0_3, opt_id_int, geometry.id());
    j_group_0_3["group"] = 0;
    auto e_group_0_3 = new_element<SingleElement>(
        sd, j_group_0_3, resolve_optics, resolve_geometry);
    ASSERT_EQ(e_group_0_3->get_group(), 0);
    
    register_element(sd, e_group_0_3);
    ASSERT_EQ(sd.get_groups().size(), 2);
    
    // check vector is the starting index of the groups
    std::vector<std::set<uint_fast64_t>> groups = sd.get_groups();
    ASSERT_EQ(groups[0].count(e_group_0_1->get_id()), 1);
    ASSERT_EQ(groups[0].count(e_group_0_2->get_id()), 1);
    ASSERT_EQ(groups[0].count(e_group_0_3->get_id()), 1);
    ASSERT_EQ(groups[1].count(e_group_1->get_id()), 1);
    
    // test that sd.clear() actually clears
    sd.clear();
    ASSERT_EQ(sd.get_groups().size(), 0);
}

TEST(io_json, element_groups_file) {
    namespace fs = std::filesystem;
    using json = nlohmann::ordered_json;

    // Build paths
    const fs::path project_root(PROJECT_DIR);
    const std::string input_str = project_root.string() + "/good_test.json";

    SimulationData sd;
    ASSERT_NO_THROW(sd.import_json_file(input_str));

    // Check groups
    EXPECT_EQ(sd.get_groups().size(), 3);
    std::vector<std::set<uint_fast64_t>> groups = sd.get_groups();

    SolTrace::Data::element_ptr ptr = nullptr;
    int32_t group = -1;
    for (auto iter = sd.get_iterator(); !sd.is_at_end(iter); ++iter)
    {
        ptr = iter->second;
        group = ptr->get_group();
        if (group > -1)
            ASSERT_EQ(groups[group].count(ptr->get_id()), 1);
    }
}
