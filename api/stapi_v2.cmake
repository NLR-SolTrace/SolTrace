set(_STAPI_API_DIR "${CMAKE_CURRENT_LIST_DIR}")
get_filename_component(_STAPI_CORE_DIR "${_STAPI_API_DIR}/../coretrace" ABSOLUTE)

set(_STAPI_SOURCES
    stapi_v2.cpp
    elements.cpp
    io.cpp
    optics.cpp
    parameters.cpp
    results.cpp
    runner.cpp
    sun.cpp
    stapi_abi.cpp)

set(STAPI_HEADERS
    stapi_v2.h
    stapi_abi.h)

list(TRANSFORM _STAPI_SOURCES PREPEND "${_STAPI_API_DIR}/")
list(TRANSFORM STAPI_HEADERS PREPEND "${_STAPI_API_DIR}/")

function(stapi_v2_make_variant variant with_embree with_optix)
    set(tgt stapi_v2_${variant})
    set(out "${CMAKE_BINARY_DIR}/stapi_variants/${variant}")

    add_library(${tgt} SHARED ${_STAPI_SOURCES})
    set_target_properties(${tgt} PROPERTIES
        OUTPUT_NAME stapi_v2
        PREFIX ""
        DEBUG_POSTFIX "d"
        POSITION_INDEPENDENT_CODE ON
        RUNTIME_OUTPUT_DIRECTORY "${out}"
        LIBRARY_OUTPUT_DIRECTORY "${out}"
        ARCHIVE_OUTPUT_DIRECTORY "${out}")

    target_include_directories(${tgt}
        PUBLIC  "$<BUILD_INTERFACE:${_STAPI_API_DIR}>"
                "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/SolTrace/stapi_v2>"
        PRIVATE "${_STAPI_CORE_DIR}/simulation_data"
                "${_STAPI_CORE_DIR}/simulation_results"
                "${_STAPI_CORE_DIR}/simulation_runner"
                "${_STAPI_CORE_DIR}/simulation_runner/native_runner")

    target_link_libraries(${tgt} PRIVATE simdata simresult native_runner)

    if(with_embree)
        target_include_directories(${tgt} PRIVATE
            "${_STAPI_CORE_DIR}/simulation_runner/embree_runner")
        target_compile_definitions(${tgt} PRIVATE STAPI_V2_EMBREE_SUPPORT)
        target_link_libraries(${tgt} PRIVATE embree_runner)
    endif()
    if(with_optix)
        target_include_directories(${tgt} PRIVATE
            "${_STAPI_CORE_DIR}/simulation_runner/optix_runner")
        target_compile_definitions(${tgt} PRIVATE STAPI_V2_OPTIX_SUPPORT)
        target_link_libraries(${tgt} PRIVATE optix_runner)
    endif()

    if(UNIX)
        target_link_libraries(${tgt} PRIVATE pthread)
    endif()
    if(MSVC)
        target_compile_definitions(${tgt} PRIVATE STAPI_V2_EXPORTS _STAPI_V2_DLL_)
    endif()
    if(NOT APPLE AND ENABLE_COVERAGE)
        target_link_options(${tgt} PRIVATE --coverage)
        target_link_libraries(${tgt} PRIVATE gcov)
    endif()
endfunction()