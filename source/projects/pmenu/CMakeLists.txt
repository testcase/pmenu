# Copyright 2026 Todd Ingalls. All rights reserved.
# Use of this source code is governed by the MIT License found in the LICENSE file.

cmake_minimum_required(VERSION 3.19)


# UI objects require Visual Studio 17 (2022) or greater on Windows.
set( MSVC_COMPILER_NAME "MSVC" )
if (${CMAKE_CXX_COMPILER_ID} STREQUAL ${MSVC_COMPILER_NAME})
	string (SUBSTRING ${CMAKE_CXX_COMPILER_VERSION} 0 4 MSVC_VERSION_SHORT)
	string (SUBSTRING ${CMAKE_CXX_COMPILER_VERSION} 0 2 MSVC_VERSION_MAJOR)
	string (SUBSTRING ${CMAKE_CXX_COMPILER_VERSION} 3 1 MSVC_VERSION_MINOR)

	if (${MSVC_VERSION_MAJOR} VERSION_LESS 19 OR ${MSVC_VERSION_MAJOR} MATCHES 19 AND ${MSVC_VERSION_MINOR} VERSION_LESS 1)
		message(STATUS "Visual Studio 17 or greater is required for UI objects.")
		message(STATUS "SKIPPING!")
		return ()
	endif ()
endif ()


set(C74_MIN_API_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../min-api)
include(${C74_MIN_API_DIR}/script/min-pretarget.cmake)


#############################################################
# MAX EXTERNAL
#############################################################

set( SOURCE_FILES
	${PROJECT_NAME}.cpp
)

add_library(
	${PROJECT_NAME}
	MODULE
	${SOURCE_FILES}
)

include_directories(SYSTEM
	"${C74_INCLUDES}"
)


#############################################################
# REFERENCE PAGE GENERATOR
#
# Regenerates docs/pmenu.maxref.xml at build time, outside of Max:
# stock doc_generate against the min-api mock kernel, then the
# pmenu enhancements (attribute defaults, enum lists, class
# discussion -- see source/tools/docgen/pmenu_docgen.hpp). Runs as
# a POST_BUILD step of the external registered AFTER min-posttarget's
# codesign step below (which rewrites the external -- the page must be
# written after it to stay newer, or stock doc_update in Max clobbers
# the enhancements).
#############################################################

if (NOT TARGET mock_kernel)
	# the mock kernel is a shared library, so its dll must sit next to
	# every executable that links it when it runs: this dir is shared
	# with the unit test executable below (whose location is fixed by
	# the min-api unittest script)
	set(C74_MOCK_TARGET_DIR "${CMAKE_SOURCE_DIR}/tests")
	add_subdirectory(${C74_MIN_API_DIR}/test/mock ${CMAKE_BINARY_DIR}/mock)
endif ()

add_executable(${PROJECT_NAME}_docgen
	${CMAKE_CURRENT_SOURCE_DIR}/../../tools/docgen/pmenu_docgen.cpp
	# Windows-only linker completion (see the file for why)
	${CMAKE_CURRENT_SOURCE_DIR}/../../tools/docgen/pmenu_docgen_win_stubs.cpp
)
# the docgen includes the object source via #include: track it for
# rebuilds without compiling it separately (a custom target with
# SOURCES makes CMake watch the file but never build it)
add_custom_target(${PROJECT_NAME}_docgen_src
	SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}.cpp
)
add_dependencies(${PROJECT_NAME}_docgen ${PROJECT_NAME}_docgen_src)
add_dependencies(${PROJECT_NAME} ${PROJECT_NAME}_docgen)

# next to the mock kernel dll (see above)
set_target_properties(${PROJECT_NAME}_docgen PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/tests"
	RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/tests"
	RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/tests")

target_include_directories(${PROJECT_NAME}_docgen SYSTEM PRIVATE
	"${C74_INCLUDES}"
	"${C74_MIN_API_DIR}/test"
	"${CMAKE_CURRENT_SOURCE_DIR}/../../tools/docgen"
)
target_link_libraries(${PROJECT_NAME}_docgen PRIVATE mock_kernel)
target_compile_definitions(${PROJECT_NAME}_docgen PRIVATE MIN_TEST)
set_property(TARGET ${PROJECT_NAME}_docgen PROPERTY CXX_STANDARD 17)
set_property(TARGET ${PROJECT_NAME}_docgen PROPERTY CXX_STANDARD_REQUIRED ON)

if (APPLE)
	# kernel symbols referenced by the compiled-in wrap code are
	# never called; resolve them weakly against the SDK's frameworks
	# like the min object unit tests do
	set_target_properties(${PROJECT_NAME}_docgen PROPERTIES
		LINK_FLAGS "-Wl,-F'${MAX_SDK_JIT_INCLUDES}', -weak_framework JitterAPI")
endif ()


include(${C74_MIN_API_DIR}/script/min-posttarget.cmake)

# run the reference page generator LAST in the post-build sequence: the
# codesign step (registered by min-posttarget above) rewrites the
# external, so the page must be written after it to stay newer

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
	COMMAND $<TARGET_FILE:${PROJECT_NAME}_docgen> "${CMAKE_SOURCE_DIR}/docs/pmenu.maxref.xml"
	COMMENT "generating enhanced reference page for pmenu"
)


#############################################################
# UNIT TEST
#
# Runs against the min-api mock kernel (headless construction of the
# object). See pmenu_test.cpp for the stubs the mock does not provide
# (the popup menu and dictionary inspection APIs).
#############################################################

include(${C74_MIN_API_DIR}/test/min-object-unittest.cmake)
