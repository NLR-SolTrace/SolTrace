#include <gtest/gtest.h>

#include "across_builds.hpp"

// TEST(RunnerTests, RunnersInstalled)
// {
//     SETUP_TEST_CXT();

//     uint8_t installed;
//     code = st_get_installed_runners(&installed);
//     EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
//     EXPECT_EQ(installed, (1 << st_runner_type_t::ST_RUNNER_EMBREE) + (1 << st_runner_type_t::ST_RUNNER_OPTIX) + (1 << st_runner_type_t::ST_RUNNER_NATIVE));

//     CLEANUP_TEST_CXT();
// }

// TEST(RunnerTests, RunnersIsInstalled)
// {
//     SETUP_TEST_CXT();

//     bool installed;
//     code = st_is_runner_installed(st_runner_type_t::ST_RUNNER_NATIVE, &installed);
//     EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
//     EXPECT_EQ(installed, true);
    
//     code = st_is_runner_installed(st_runner_type_t::ST_RUNNER_EMBREE, &installed);
//     EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
//     EXPECT_EQ(installed, true);
    
//     code = st_is_runner_installed(st_runner_type_t::ST_RUNNER_OPTIX, &installed);
//     EXPECT_EQ(code, st_return_code::ST_RC_SUCCESS);
//     EXPECT_EQ(installed, true);

//     CLEANUP_TEST_CXT();
// }

TEST(RunnerTests, RunnersSetup)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();
        
        EXPECT_EQ(
            st_sim_setup(pcxt, (st_runner_type_t)t, nullptr),
            st_return_code::ST_RC_SUCCESS);
        
        CLEANUP_TEST_CXT();
    });
}

TEST(RunnerTests, RunnersRun)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();
    
        call_stapi_v2_sim_run_v2(pcxt, (st_runner_type_t)t);
    
        CLEANUP_TEST_CXT();
    });
}

TEST(RunnerTests, RunnersNotFound)
{
    SETUP_TEST_CXT();

    EXPECT_EQ(st_sim_run_v2(pcxt),
              st_return_code::ST_RC_RUNNER_NOT_FOUND);

    CLEANUP_TEST_CXT();
}

TEST(RunnerTests, RunnersReport)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();
    
        call_stapi_v2_sim_report(pcxt, (st_runner_type_t)t);
    
        CLEANUP_TEST_CXT();
    });
}

TEST(RunnerTests, RunMoveRun)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();

        test_move_element(pcxt, (st_runner_type_t)t);
    
        CLEANUP_TEST_CXT();
    });
}

TEST(RunnerTests, RunRerun)
{
    api_testing::over_runners([] (st_runner_type_t t)
    {
        SETUP_TEST_CXT();
        LOAD_TEST_JSON();
    
        if (t != st_runner_type_t::ST_RUNNER_OPTIX)
            st_sim_rays(pcxt, 1000, 10000);

        ASSERT_EQ(st_sim_setup(pcxt, st_runner_type_t::ST_RUNNER_NATIVE, nullptr),
                  st_return_code::ST_RC_SUCCESS);
        ASSERT_EQ(st_sim_run_v2(pcxt),
                  st_return_code::ST_RC_SUCCESS);
        ASSERT_EQ(st_sim_run_v2(pcxt),
                  st_return_code::ST_RC_SUCCESS);
    
        CLEANUP_TEST_CXT();
    });
}
