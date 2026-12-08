#####################################################################################################################
#
# CMake and System Settings
#
#####################################################################################################################

set(CMAKE_VERBOSE_MAKEFILE ON)

add_subdirectory(simulation_data)
add_subdirectory(simulation_results)
add_subdirectory(simulation_runner)
add_subdirectory(simdriver)

#####################################################################################################################
#
# Project Settings
#
#####################################################################################################################

Project(coretrace)

include_directories(.
	./simulation_data
	./simulation_results
	./simulation_runner
	./simulation_runner/native_runner
	./simulation_runner/optix_runner
	./simulation_runner/embree_runner
)

set(CORETRACE_SRC
	interpolate.cpp
	apertureplane.cpp
	determineelementintersectionnew.cpp
	dumpsys.cpp
	errors.cpp
	generateray.cpp
	input.cpp
	interaction.cpp
	intersect.cpp
	mathproc.cpp
	newzstartforcubicsplinesurf.cpp
	quadricsurfaceclosedform.cpp
	raytrace.cpp
	raytrace_refactored.cpp
	root432.cpp
	spencerandmurtysurfaceclosedform.cpp
	stapi.cpp
	suntoprimarystage.cpp
	surface.cpp
	surfacenormalerrors.cpp
	surfacezatxypair.cpp
	torusclosedform.cpp
	treemesh.cpp
	types.cpp
	vshot.cpp
	simdata_bridge.cpp
)

# Add header files for IDE visibility
set(CORETRACE_HEADERS
	hpvm.h
	interpolate.h
	mtrand.h
	procs.h
	stapi.h
	treemesh.h
	types.h
)

# Group header files for IDEs
source_group("Header Files" FILES ${CORETRACE_HEADERS})

#####################################################################################################################
#
# Compile Options per Platform
#
#####################################################################################################################

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /bigobj")
	add_compile_options(/MP /W0)
    add_compile_definitions( __64BIT__ __WINDOWS__ _WINDOWS _CRT_SECURE_NO_WARNINGS WIN32 _MBCS )
    foreach (flag_var CMAKE_C_FLAGS_DEBUG CMAKE_CXX_FLAGS_DEBUG)
		set(${flag_var} "${${flag_var}} /D_DEBUG" CACHE STRING "compile flags" FORCE)
	endforeach()
else(MSVC)
	if (APPLE)
		execute_process(
			COMMAND uname -m
			RESULT_VARIABLE result
			OUTPUT_VARIABLE OSX_NATIVE_ARCHITECTURE
			OUTPUT_STRIP_TRAILING_WHITESPACE
			)

		add_compile_options(-arch ${OSX_NATIVE_ARCHITECTURE} -fno-common)
  		add_definitions(-DWX_PRECOMP)
	else()
		add_definitions(-D__64BIT__)
	endif()
	SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wno-unknown-pragmas -Wno-sign-compare -Wno-unused-variable -Wno-uninitialized -Wno-int-to-pointer-cast ")
	if(CMAKE_BUILD_TYPE STREQUAL "Debug")
		add_compile_definitions(_DEBUG)
		if (NOT APPLE AND ENABLE_COVERAGE)
			# SET(CMAKE_CXX_FLAGS "-O0 -coverage -fkeep-inline-functions")
			SET(CMAKE_CXX_FLAGS "-O0 --coverage -fprofile-update=atomic")
		endif()
	else()
		SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG" )
	endif()
endif(MSVC)

#####################################################################################################################
#
# CMake Targets
#
#####################################################################################################################

if(SOLTRACE_BUILD_CORETRACE)
	add_library(coretrace_api STATIC ${CORETRACE_SRC} ${CORETRACE_HEADERS})
	set_target_properties(coretrace_api
		PROPERTIES
		DEBUG_POSTFIX "d"
		PREFIX ""
		)
	target_include_directories(coretrace_api
		PUBLIC
			$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
			$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/SolTrace/coretrace>
		PRIVATE
			${embree_INCLUDE_DIRS}
	)
	target_link_libraries(coretrace_api PRIVATE simdata native_runner optix_runner simresult embree_runner ${embree_LIBRARIES})

	if (NOT APPLE AND ENABLE_COVERAGE)
		target_link_options(coretrace_api INTERFACE --coverage)
	endif()

	if(MSVC)
		target_compile_definitions(coretrace_api PRIVATE STCORE_API_EXPORTS _STCOREDLL_)
	endif()
	add_custom_command(
		TARGET coretrace_api
		POST_BUILD
		COMMAND ${CMAKE_COMMAND}
		ARGS -E copy $<TARGET_FILE:coretrace_api> ${CMAKE_CURRENT_SOURCE_DIR}/../app/deploy/api
		)

	add_library(coretrace STATIC ${CORETRACE_SRC} ${CORETRACE_HEADERS})
	set_target_properties(coretrace
		PROPERTIES
		DEBUG_POSTFIX "d"
		PREFIX ""
		)
	target_include_directories(coretrace
		PUBLIC
			$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
			$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/SolTrace/coretrace>
		PRIVATE
			${embree_INCLUDE_DIRS}
	)
	target_link_libraries(coretrace PRIVATE simdata native_runner optix_runner simresult embree_runner ${embree_LIBRARIES})

	if (NOT APPLE AND ENABLE_COVERAGE)
		target_link_options(coretrace INTERFACE --coverage)
	endif()

#####################################################################################################################
#
# Link Libraries and Options
#
#####################################################################################################################

	if (MSVC)
		set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /SUBSYSTEM:WINDOWS")
	endif()

	add_subdirectory(strace)

	install(TARGETS coretrace coretrace_api
		EXPORT SolTraceTargets
		LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
		ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
		RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
		INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
	)

	install(FILES ${CORETRACE_HEADERS}
		DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/SolTrace/coretrace
	)

endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug"
       AND ENABLE_COVERAGE
       AND NOT APPLE
       AND NOT WIN32)
    # find required tools
    find_program(LCOV lcov REQUIRED)
    find_program(GENHTML genhtml REQUIRED)

	# add coverage target
	add_custom_target(coverage
		# gather data
		COMMAND ${LCOV} --directory . --capture --exclude '/usr/*' --output-file coverage.info
		# generate report
		COMMAND ${GENHTML} --demangle-cpp -o coverage coverage.info
		WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
endif()
