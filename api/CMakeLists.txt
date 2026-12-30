cmake_minimum_required(VERSION 3.19)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

project(stapi_v2)

include_directories(
    .
    ../coretrace/simulation_data
    ../coretrace/simulation_results
    ../coretrace/simulation_runner/native_runner
)

include(stapi_v2.cmake)

if(SOLTRACE_BUILD_EMBREE_SUPPORT AND SOLTRACE_BUILD_OPTIX_SUPPORT)
    stapi_v2_make_variant(dll ON ON)
elseif(SOLTRACE_BUILD_EMBREE_SUPPORT)
    stapi_v2_make_variant(dll ON OFF)
elseif(SOLTRACE_BUILD_OPTIX_SUPPORT)
    stapi_v2_make_variant(dll OFF ON)
else()
    stapi_v2_make_variant(dll OFF OFF)
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(GLUE_FACTORY_ARGS "${CMAKE_CURRENT_SOURCE_DIR}/glue_factory.py")
if(SOLTRACE_BUILD_OPTIX_SUPPORT)
    list(APPEND GLUE_FACTORY_ARGS -nv)
endif()

# Add header files for IDE visibility
set(STAPI_IDE_HEADERS
    stapi_v2.h
    stapi_abi.h
    exception_guard.hpp
    utils.hpp
    ../coretrace/simulation_runner/simulation_runner.hpp
)

# Group header files for IDEs
source_group("Header Files" FILES ${STAPI_IDE_HEADERS})

if(SOLTRACE_BUILD_OPTIX_SUPPORT)
    set(GLUE_STAMP "${CMAKE_CURRENT_BINARY_DIR}/glue_factory_nv.stamp")
else()
    set(GLUE_STAMP "${CMAKE_CURRENT_BINARY_DIR}/glue_factory.stamp")
endif()

add_custom_command(
    OUTPUT ${GLUE_STAMP}
    COMMAND
        ${Python3_EXECUTABLE}
        ${GLUE_FACTORY_ARGS}
    COMMAND ${CMAKE_COMMAND} -E touch ${GLUE_STAMP}
    DEPENDS
        stapi_v2_dll
        "${CMAKE_CURRENT_SOURCE_DIR}/stapi_v2.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/glue_factory.py"
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Running glue_factory.py ..."
    VERBATIM
)

add_custom_target(stapi_v2_glue ALL DEPENDS ${GLUE_STAMP})

if(NOT SOLTRACE_BUILD_OPTIX_SUPPORT)
    set(PYSOLTRACE_BIN ${CMAKE_CURRENT_SOURCE_DIR}/pysoltrace/pysoltrace/bin/)
    file(MAKE_DIRECTORY ${PYSOLTRACE_BIN})
    add_custom_command(
        TARGET stapi_v2_dll
        POST_BUILD
        COMMAND ${CMAKE_COMMAND}
        ARGS -E copy $<TARGET_FILE:stapi_v2_dll> ${PYSOLTRACE_BIN}
        COMMENT "Copying stapi_v2 to pysoltrace directory"
    )
endif()

if(SOLTRACE_BUILD_OPTIX_SUPPORT)
    set(NVSOLTRACE_BIN ${CMAKE_CURRENT_SOURCE_DIR}/nvsoltrace/nvsoltrace/bin/)
    file(MAKE_DIRECTORY ${NVSOLTRACE_BIN})
    file(MAKE_DIRECTORY ${NVSOLTRACE_BIN}ptx/)
    add_custom_command(
        TARGET stapi_v2_dll
        POST_BUILD
        COMMAND ${CMAKE_COMMAND}
        ARGS -E copy $<TARGET_FILE:stapi_v2_dll> ${NVSOLTRACE_BIN}
        COMMENT "Copying stapi_v2 to nvsoltrace directory"
    )
endif()

install(TARGETS stapi_v2_dll
    EXPORT SolTraceTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(FILES ${STAPI_HEADERS}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/SolTrace/stapi_v2
)
message(STATUS "[stapi_v2] - Installed.")
