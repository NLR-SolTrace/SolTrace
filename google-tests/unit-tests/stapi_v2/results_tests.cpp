#include <gtest/gtest.h>

#include "across_builds.hpp"

TEST(ResultsTests, ResultsWriteCSV)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_write_results_csv(pcxt, (st_runner_type_t)t, "temp_char.csv");
        
        CLEANUP_TEST_CXT();
    });
}

TEST(ResultsTests, ResultsWriteGroupJSON)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_write_group_results_json(pcxt, (st_runner_type_t)t, "temp_char.csv");
        
        CLEANUP_TEST_CXT();
    });
}

TEST(ResultsTests, ResultsLocations)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_locations(pcxt, (st_runner_type_t)t);
        
        CLEANUP_TEST_CXT();
    });
}

TEST(ResultsTests, ResultsCosines)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_cosines(pcxt, (st_runner_type_t)t);
        
        CLEANUP_TEST_CXT();
    });
}

TEST(ResultsTests, ResultsElementMap)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_elementmap(pcxt, (st_runner_type_t)t);
        
        CLEANUP_TEST_CXT();
    });
}

TEST(ResultsTests, ResultsStageMap)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_stagemap(pcxt, (st_runner_type_t)t);
        
        CLEANUP_TEST_CXT();
    });
}

TEST(ResultsTests, ResultsRayNumbers)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_raynumbers(pcxt, (st_runner_type_t)t);
        
        CLEANUP_TEST_CXT();
    });
}

TEST(ResultsTests, ResultsSunStats)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_sun_stats(pcxt, (st_runner_type_t)t);
        
        CLEANUP_TEST_CXT();
    });
}

TEST(ResultsTests, ResultsGetResultsData)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_get_results_data(pcxt, (st_runner_type_t)t);
        
        CLEANUP_TEST_CXT();
    });
}

TEST(ResultsTests, ResultsGetGroupedResultsData)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        call_stapi_v2_get_grouped_results_data(pcxt, (st_runner_type_t)t);
        
        CLEANUP_TEST_CXT();
    });
}