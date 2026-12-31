cmake_minimum_required(VERSION 3.24)
project(FlexASIO DESCRIPTION "FlexASIO Universal ASIO Driver")

if(NOT WIN32)
	message(FATAL_ERROR "FlexASIO builds on Windows.")
endif()

if(NOT MSVC)
	message(FATAL_ERROR
		"FlexASIO builds with MSVC or clang-cl (the Visual Studio ClangCL toolset). "
		"Configure with the Visual Studio generator, or pass -T ClangCL for Clang.")
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 4)
	set(FLEXASIO_PLATFORM x86)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
	set(FLEXASIO_PLATFORM x64)
else()
	message(FATAL_ERROR "FlexASIO builds for x86 and x64 only.")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/LatestStandards.cmake")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/CMakeModules")
find_package(tinytoml MODULE REQUIRED)
find_package(PortAudio CONFIG REQUIRED)
find_package(dechamps_cpplog CONFIG REQUIRED)
find_package(dechamps_cpputil CONFIG REQUIRED)
find_package(dechamps_ASIOUtil CONFIG REQUIRED)
find_package(ASIOTest CONFIG REQUIRED)
# clang-cl accepts the MSVC warning flags below except /analyze and
# /external:anglebrackets. /analyze is unknown, and /external:anglebrackets is
# unused, which /WX turns into an error.
set(FLEXASIO_COMPILE_OPTIONS
	/WX /W4 /external:W0 /permissive-
	# Suppress warnings about shadowing declarations.
	#
	# In most cases, this happens when a lambda is used to initialize some
	# variable, and the lambda declares a local variable with the same name as the
	# variable it's tasked with initializing. In such cases the shadowing is
	# actually desirable, because it prevents one from accidentally using the (not
	# yet initialized) outer variable instead of the (valid) local variable within
	# the lambda.
	/wd4458 /wd4456
)
if(NOT (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC"))
	list(APPEND FLEXASIO_COMPILE_OPTIONS /external:anglebrackets /analyze /analyze:external-)
endif()
add_compile_options(${FLEXASIO_COMPILE_OPTIONS})
add_definitions(
	-DBUILD_CONFIGURATION="$<CONFIG>"
	-DBUILD_PLATFORM="${FLEXASIO_PLATFORM}"
)

add_subdirectory(../dechamps_CMakeUtils/version version EXCLUDE_FROM_ALL)

add_subdirectory(FlexASIOUtil EXCLUDE_FROM_ALL)
add_subdirectory(FlexASIO)
add_subdirectory(FlexASIOTest)
add_subdirectory(PortAudioDevices)
