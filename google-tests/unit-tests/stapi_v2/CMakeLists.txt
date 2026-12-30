Project(STAPIUnitTests)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../../api/stapi_v2.cmake")

set(STAPI_V2_TEST_SRC
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../api/stapi_v2.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../api/stapi_abi.h"
    across_builds.cpp
    abi_tests.cpp
	data_tests.cpp
    json_io.cpp
    null_tests.cpp
	results_tests.cpp
	runner_tests.cpp
)

function(stapi_v2_make_test variant with_embree with_optix)
    set(lib stapi_v2_${variant})          # library made by stapi_v2_make_variant
    set(tgt stapi_v2_tests_${variant})    # test executable

    stapi_v2_make_variant(${variant} ${with_embree} ${with_optix})

    add_executable(${tgt} ${STAPI_V2_TEST_SRC})

    target_link_libraries(${tgt} PRIVATE
        ${lib}
        GTest::gtest_main
    )

    if(MSVC)
        add_custom_command(TARGET ${tgt} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_RUNTIME_DLLS:${tgt}> $<TARGET_FILE_DIR:${tgt}>
            COMMAND_EXPAND_LISTS
        )
    endif()

    if (ENABLE_COVERAGE AND CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_link_options(${tgt} PRIVATE --coverage)
        target_link_libraries(${tgt} PRIVATE gcov)
    endif()

    if(UNIX)
        target_link_libraries(${tgt} PRIVATE pthread)
    endif()

    add_test(NAME ${tgt} COMMAND ${tgt})
endfunction()

# build most complicated possible
if(SOLTRACE_BUILD_EMBREE_SUPPORT AND SOLTRACE_BUILD_OPTIX_SUPPORT)
    stapi_v2_make_test(all_runners ON ON)
    message(STATUS "[stapi_v2_tests] - Added tests for stapi_v2 with all runners")
elseif(SOLTRACE_BUILD_EMBREE_SUPPORT)
    stapi_v2_make_test(embree ON OFF)
    message(STATUS "[stapi_v2_tests] - Added tests for stapi_v2 with embree runner")
elseif(SOLTRACE_BUILD_OPTIX_SUPPORT)
    stapi_v2_make_test(optix OFF ON)
    message(STATUS "[stapi_v2_tests] - Added tests for stapi_v2 with optix runner")
endif()

# and native, to check ifdefs
stapi_v2_make_test(native OFF OFF)
message(STATUS "[stapi_v2_tests] - Added tests for stapi_v2 with native runner")
