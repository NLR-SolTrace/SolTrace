Project(ModelApiExamples)

include_directories(
    ../../../coretrace/simulation_data
    ../../../coretrace/simulation_results
    ../../../coretrace/simulation_runner
    ../../../coretrace/simulation_runner/native_runner
)

add_executable(ModelApiExamples
    data_api_examples.cpp
)

target_link_libraries(
    DataApiExamples
    native_runner
    GTest::gtest_main
)

add_test(NAME DataApiExamples COMMAND DataApiExamples)
