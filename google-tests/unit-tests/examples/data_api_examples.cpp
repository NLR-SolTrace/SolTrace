#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <string>

#include <native_runner.hpp>
#include <simulation_data_export.hpp>
#include <simulation_result.hpp>

namespace
{
using namespace SolTrace::Data;
using SolTrace::NativeRunner::NativeRunner;
using SolTrace::Result::SimulationResult;
using SolTrace::Runner::RunnerStatus;

std::filesystem::path temporary_json_file(const std::string& name)
{
    const auto nonce =
        std::chrono::steady_clock::now().time_since_epoch().count();
    return std::filesystem::temp_directory_path() /
           ("soltrace_model_api_" + name + "_" + std::to_string(nonce) +
            ".json");
}

} // namespace

// Keep the full construction-to-result path executable as the API evolves.
TEST(ModelApiExamples, BuildModelAndTraceIt)
{
    SimulationData model;
    auto&          parameters     = model.get_simulation_parameters();
    parameters.number_of_rays     = 16;
    parameters.max_number_of_rays = 160;
    parameters.seed               = 7;

    auto sun = make_ray_source<Sun>();
    sun->set_position(0.0, 0.0, 100.0);
    sun->set_shape(SunShape::PILLBOX, -1.0, 1.0, 0.0);
    model.add_ray_source(sun);

    OpticalPropertySet mirror_optics(InteractionType::REFLECTION,
                                     "Trace example mirror");
    mirror_optics.set_ideal_one_sided_reflector(OpticalSide::Front);
    const auto optics = model.add_optical_property_set(mirror_optics);
    const auto geometry =
        model.find_or_add_geometry(Geometry("Trace example mirror",
                                            make_aperture<Rectangle>(4.0, 4.0),
                                            make_surface<Flat>()));
    auto stage  = model.create_element<StageElement>(0);
    auto mirror = stage->create_child<SingleElement>();
    mirror->set_geometry(geometry);
    mirror->set_optical_property_set(optics);
    mirror->set_reference_frame_geometry(
        glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 0.0, 100.0), 0.0);
    const element_id mirror_id = mirror->get_id();
    stage.commit();

    NativeRunner runner;
    ASSERT_EQ(runner.initialize(), RunnerStatus::SUCCESS);
    ASSERT_EQ(runner.setup_simulation(&model), RunnerStatus::SUCCESS);
    ASSERT_EQ(runner.run_simulation(), RunnerStatus::SUCCESS);

    SimulationResult result;
    ASSERT_EQ(runner.report_simulation(&result, 0), RunnerStatus::SUCCESS);
    EXPECT_GT(result.get_number_of_records(), 0u);
    EXPECT_NE(result.get_element_record(mirror_id), nullptr);
}

// Committing a root registers its nested children and their creation-time IDs.
TEST(ModelApiExamples, CommitStageWithCompositeChildren)
{
    SimulationData     model;
    OpticalPropertySet mirror_optics(InteractionType::REFLECTION,
                                     "Assembly mirror");
    mirror_optics.set_ideal_one_sided_reflector(OpticalSide::Front);
    const auto optics = model.add_optical_property_set(mirror_optics);
    const auto geometry =
        model.find_or_add_geometry(Geometry("Assembly mirror",
                                            make_aperture<Rectangle>(4.0, 4.0),
                                            make_surface<Flat>()));

    auto stage    = model.create_element<StageElement>(0);
    auto assembly = stage->create_child<CompositeElement>();
    auto first    = assembly->create_child<SingleElement>();
    auto second   = assembly->create_child<SingleElement>();
    first->set_geometry(geometry);
    first->set_optical_property_set(optics);
    second->set_geometry(geometry);
    second->set_optical_property_set(optics);
    const auto assembly_id = assembly->get_id();
    const auto first_id    = first->get_id();
    const auto second_id   = second->get_id();

    stage.commit();

    EXPECT_NE(model.get_element(assembly_id), nullptr);
    EXPECT_NE(model.get_element(first_id), nullptr);
    EXPECT_NE(model.get_element(second_id), nullptr);
    EXPECT_EQ(model.get_number_of_elements(), 2u);
}

// A CST template can generate and register its facets inside a model stage.
TEST(ModelApiExamples, BuildHeliostatTemplateInStage)
{
    SimulationData     model;
    OpticalPropertySet mirror_optics(InteractionType::REFLECTION,
                                     "Heliostat facets");
    mirror_optics.set_ideal_one_sided_reflector(OpticalSide::Front);
    const auto optics    = model.add_optical_property_set(mirror_optics);
    auto       stage     = model.create_element<StageElement>(0);
    auto       heliostat = stage->create_child<Heliostat>();
    heliostat->set_optics(optics);
    heliostat->set_aperture_size(4.0, 4.0);
    heliostat->set_focal_length(0.0);
    heliostat->set_number_panels(2, 2);
    heliostat->set_gaps(0.0, 0.0);
    heliostat->set_canting(Heliostat::NONE, 0.0, 0.0);
    heliostat->set_target_position(glm::dvec3(0.0, 0.0, 10.0));
    heliostat->create_geometry();
    const auto heliostat_id = heliostat->get_id();

    stage.commit();

    EXPECT_NE(model.get_element(heliostat_id), nullptr);
    EXPECT_EQ(heliostat->get_number_of_elements(), 4u);
    EXPECT_DOUBLE_EQ(heliostat->get_area(), 16.0);
}

// Resource sharing keeps the registered model small; pruning removes only
// resources no registered element references.
TEST(ModelApiExamples, ShareAndPruneResources)
{
    SimulationData     model;
    OpticalPropertySet shared_mirror_optics(InteractionType::REFLECTION,
                                            "Shared mirror");
    shared_mirror_optics.set_ideal_one_sided_reflector(OpticalSide::Front);
    const auto shared_optics =
        model.add_optical_property_set(shared_mirror_optics);
    OpticalPropertySet unused_mirror_optics(InteractionType::REFLECTION,
                                            "Unused mirror");
    unused_mirror_optics.set_ideal_one_sided_reflector(OpticalSide::Front);
    const auto unused_optics =
        model.add_optical_property_set(unused_mirror_optics);
    const auto shared_geometry =
        model.find_or_add_geometry(Geometry("Shared mirror",
                                            make_aperture<Rectangle>(4.0, 4.0),
                                            make_surface<Flat>()));
    const auto unused_geometry =
        model.add_geometry(Geometry("Unused geometry",
                                    make_aperture<Rectangle>(1.0, 1.0),
                                    make_surface<Flat>()));

    auto stage  = model.create_element<StageElement>(0);
    auto first  = stage->create_child<SingleElement>();
    auto second = stage->create_child<SingleElement>();
    first->set_geometry(shared_geometry);
    first->set_optical_property_set(shared_optics);
    second->set_geometry(shared_geometry);
    second->set_optical_property_set(shared_optics);
    stage.commit();

    EXPECT_EQ(model.get_number_of_optical_property_sets(), 2u);
    EXPECT_EQ(model.get_number_of_geometries(), 2u);
    EXPECT_EQ(model.prune_unused_resources(), 2u);
    EXPECT_TRUE(shared_optics.valid());
    EXPECT_TRUE(shared_geometry.valid());
    EXPECT_FALSE(unused_optics.valid());
    EXPECT_FALSE(unused_geometry.valid());
}

// Element IDs are issued at creation and remain stable across file round trips.
TEST(ModelApiExamples, JsonRoundTripPreservesElementIds)
{
    SimulationData     model;
    OpticalPropertySet mirror_optics(InteractionType::REFLECTION,
                                     "JSON mirror");
    mirror_optics.set_ideal_one_sided_reflector(OpticalSide::Front);
    const auto optics = model.add_optical_property_set(mirror_optics);
    const auto geometry =
        model.find_or_add_geometry(Geometry("JSON mirror",
                                            make_aperture<Rectangle>(4.0, 4.0),
                                            make_surface<Flat>()));
    auto first = model.create_element<SingleElement>();
    first->set_geometry(geometry);
    first->set_optical_property_set(optics);
    const auto first_id = first.id();
    first.commit();

    auto second = model.create_element<SingleElement>();
    second->set_geometry(geometry);
    second->set_optical_property_set(optics);
    const auto second_id = second.id();
    second.commit();

    const auto file = temporary_json_file("ids");
    model.export_json_file(file.string());
    SimulationData loaded;
    loaded.import_json_file(file.string());
    std::filesystem::remove(file);

    ASSERT_NE(loaded.get_element(first_id), nullptr);
    ASSERT_NE(loaded.get_element(second_id), nullptr);
    EXPECT_EQ(loaded.get_element(first_id)->get_id(), first_id);
    EXPECT_EQ(loaded.get_element(second_id)->get_id(), second_id);
}

// A failed commit leaves its handle fixable, while references from another
// model are rejected before they can become part of this model.
TEST(ModelApiExamples, FixCommitFailureAndRejectForeignReference)
{
    SimulationData model;
    SimulationData other_model;
    const auto     geometry =
        model.find_or_add_geometry(Geometry("Retry mirror",
                                            make_aperture<Rectangle>(4.0, 4.0),
                                            make_surface<Flat>()));
    OpticalPropertySet local_mirror_optics(InteractionType::REFLECTION,
                                           "Retry mirror");
    local_mirror_optics.set_ideal_one_sided_reflector(OpticalSide::Front);
    const auto optics = model.add_optical_property_set(local_mirror_optics);
    OpticalPropertySet other_mirror_optics(InteractionType::REFLECTION,
                                           "Foreign mirror");
    other_mirror_optics.set_ideal_one_sided_reflector(OpticalSide::Front);
    const auto foreign_optics =
        other_model.add_optical_property_set(other_mirror_optics);
    auto pending = model.create_element<SingleElement>();
    pending->set_geometry(geometry);

    EXPECT_THROW(pending.commit(), std::invalid_argument);
    EXPECT_EQ(model.get_element(pending.id()), nullptr);
    EXPECT_THROW(pending->set_optical_property_set(foreign_optics),
                 std::invalid_argument);

    pending->set_optical_property_set(optics);
    EXPECT_EQ(pending.commit(), pending.id());
    EXPECT_NE(model.get_element(pending.id()), nullptr);
}

// Lookup by persisted ID gives a stable way to find and remove an element.
TEST(ModelApiExamples, FindLoadedElementsByIdAndRemoveOne)
{
    SimulationData     model;
    OpticalPropertySet mirror_optics(InteractionType::REFLECTION,
                                     "Removal example");
    mirror_optics.set_ideal_one_sided_reflector(OpticalSide::Front);
    const auto optics = model.add_optical_property_set(mirror_optics);
    const auto geometry =
        model.find_or_add_geometry(Geometry("Removal example",
                                            make_aperture<Rectangle>(4.0, 4.0),
                                            make_surface<Flat>()));
    auto first = model.create_element<SingleElement>();
    first->set_geometry(geometry);
    first->set_optical_property_set(optics);
    const auto first_id = first.id();
    first.commit();

    auto second = model.create_element<SingleElement>();
    second->set_geometry(geometry);
    second->set_optical_property_set(optics);
    const auto second_id = second.id();
    second.commit();

    const auto file = temporary_json_file("remove");
    model.export_json_file(file.string());
    SimulationData loaded;
    loaded.import_json_file(file.string());
    std::filesystem::remove(file);

    ASSERT_NE(loaded.get_element(first_id), nullptr);
    ASSERT_NE(loaded.get_element(second_id), nullptr);
    EXPECT_EQ(loaded.remove_element(second_id), 1u);
    EXPECT_EQ(loaded.get_element(second_id), nullptr);
    EXPECT_NE(loaded.get_element(first_id), nullptr);
}
