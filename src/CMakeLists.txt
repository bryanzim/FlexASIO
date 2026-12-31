# FlexASIO CMake superbuild.

cmake_minimum_required(VERSION 3.24)

# FLEXASIO_BUILD_ALL configures four inner builds (MSVC and Clang, x86 and x64).
# Each inner build includes this file again with FLEXASIO_BUILD_ALL left OFF.
option(FLEXASIO_BUILD_ALL "Build x86 and x64 FlexASIO with both MSVC and Clang" OFF)

if(FLEXASIO_BUILD_ALL)
    project(flexasio DESCRIPTION "FlexASIO Universal ASIO Driver Superbuild" LANGUAGES NONE)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/MatrixBuild.cmake")
    return()
endif()

project(flexasio DESCRIPTION "FlexASIO Universal ASIO Driver Superbuild")

if(NOT WIN32)
    message(FATAL_ERROR "FlexASIO builds on Windows.")
endif()

if(NOT MSVC)
    message(FATAL_ERROR
        "FlexASIO builds with MSVC or clang-cl (the Visual Studio ClangCL toolset). "
        "Configure with the Visual Studio generator, or pass -T ClangCL for Clang.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4 AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "FlexASIO builds for x86 and x64 only.")
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LatestStandards.cmake")

include(ExternalProject)
set(INTERNAL_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/install")
file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/LatestStandards.cmake" FLEXASIO_LATEST_STANDARDS)
set(CMAKE_ARGS
    "-DCMAKE_INSTALL_PREFIX=${INTERNAL_INSTALL_PREFIX}"
    "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
    "-UCMAKE_PROJECT_INCLUDE"
)
# Apply the latest C/C++ modes to third-party projects. Owned libraries already
# set their own language standard; clang-cl /WX treats a second /std:c++latest
# as an unused argument.
set(THIRD_PARTY_CMAKE_ARGS
    ${CMAKE_ARGS}
    "-DCMAKE_PROJECT_INCLUDE=${FLEXASIO_LATEST_STANDARDS}"
)

# External projects configure themselves and would otherwise rediscover cl.exe.
# Forward the compiler selected for this build so clang-cl (and any other
# explicit compiler) is used for the dependencies as well.
if(NOT CMAKE_GENERATOR MATCHES "Visual Studio")
    list(APPEND CMAKE_ARGS
        "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
        "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
    )
    if(CMAKE_RC_COMPILER)
        list(APPEND CMAKE_ARGS "-DCMAKE_RC_COMPILER=${CMAKE_RC_COMPILER}")
    endif()
    if(CMAKE_LINKER)
        list(APPEND CMAKE_ARGS "-DCMAKE_LINKER=${CMAKE_LINKER}")
    endif()
    set(THIRD_PARTY_CMAKE_ARGS
        ${CMAKE_ARGS}
        "-DCMAKE_PROJECT_INCLUDE=${FLEXASIO_LATEST_STANDARDS}"
    )
endif()

# The Visual Studio generator selects clang-cl through the ClangCL toolset
# rather than CMAKE_CXX_COMPILER. Pass that toolset through to each external project.
set(EXTERNAL_PROJECT_GENERATOR_ARGS "")
if(CMAKE_GENERATOR)
    list(APPEND EXTERNAL_PROJECT_GENERATOR_ARGS CMAKE_GENERATOR "${CMAKE_GENERATOR}")
endif()
if(CMAKE_GENERATOR_PLATFORM)
    list(APPEND EXTERNAL_PROJECT_GENERATOR_ARGS CMAKE_GENERATOR_PLATFORM "${CMAKE_GENERATOR_PLATFORM}")
endif()
if(CMAKE_GENERATOR_TOOLSET)
    list(APPEND EXTERNAL_PROJECT_GENERATOR_ARGS CMAKE_GENERATOR_TOOLSET "${CMAKE_GENERATOR_TOOLSET}")
endif()

include(check_git_submodule.cmake)

check_git_submodule(dechamps_CMakeUtils)

check_git_submodule(tinytoml)
ExternalProject_Add(
    tinytoml
    ${EXTERNAL_PROJECT_GENERATOR_ARGS}
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/tinytoml"
    INSTALL_DIR "${INTERNAL_INSTALL_PREFIX}"
    CONFIGURE_COMMAND ""
    BUILD_COMMAND "" BUILD_ALWAYS
    INSTALL_COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_LIST_DIR}/tinytoml/include" "${INTERNAL_INSTALL_PREFIX}/include"
    EXCLUDE_FROM_ALL
)

check_git_submodule(cxxopts)
ExternalProject_Add(
    cxxopts
    ${EXTERNAL_PROJECT_GENERATOR_ARGS}
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/cxxopts"
    INSTALL_DIR "${INTERNAL_INSTALL_PREFIX}"
    CMAKE_ARGS ${THIRD_PARTY_CMAKE_ARGS}
    BUILD_ALWAYS
    EXCLUDE_FROM_ALL
)

check_git_submodule(libsndfile)
ExternalProject_Add(
    libsndfile
    ${EXTERNAL_PROJECT_GENERATOR_ARGS}
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/libsndfile"
    INSTALL_DIR "${INTERNAL_INSTALL_PREFIX}"
    CMAKE_ARGS ${THIRD_PARTY_CMAKE_ARGS} -DBUILD_PROGRAMS=OFF -DBUILD_SHARED_LIBS=ON
    BUILD_ALWAYS USES_TERMINAL_BUILD TRUE
    EXCLUDE_FROM_ALL
)

check_git_submodule(portaudio)
ExternalProject_Add(
    portaudio
    ${EXTERNAL_PROJECT_GENERATOR_ARGS}
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/portaudio"
    INSTALL_DIR "${INTERNAL_INSTALL_PREFIX}"
    BUILD_ALWAYS TRUE USES_TERMINAL_BUILD TRUE
    CMAKE_ARGS ${THIRD_PARTY_CMAKE_ARGS}
        -DPA_ENABLE_DEBUG_OUTPUT=ON
        -DPA_BUILD_SHARED_LIBS=ON
        "-DCMAKE_PROJECT_PortAudio_INCLUDE=${CMAKE_CURRENT_LIST_DIR}/portaudio.cmake"
        # The CMAKE_INSTALL_INCLUDEDIR built-in was introduced in CMake 3.14.
        # Sadly current Visual Studio (16.11.3) ships with CMake 3.13, so we have to work around the missing built-in.
        -DCMAKE_INSTALL_INCLUDEDIR=include
    EXCLUDE_FROM_ALL
)

check_git_submodule(dechamps_cpputil)
ExternalProject_Add(
    dechamps_cpputil
    ${EXTERNAL_PROJECT_GENERATOR_ARGS}
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/dechamps_cpputil"
    BUILD_ALWAYS TRUE USES_TERMINAL_BUILD TRUE
    INSTALL_DIR "${INTERNAL_INSTALL_PREFIX}"
    CMAKE_ARGS ${CMAKE_ARGS}
    EXCLUDE_FROM_ALL
)

check_git_submodule(dechamps_cpplog)
ExternalProject_Add(
    dechamps_cpplog
    ${EXTERNAL_PROJECT_GENERATOR_ARGS}
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/dechamps_cpplog"
    BUILD_ALWAYS TRUE USES_TERMINAL_BUILD TRUE
    INSTALL_DIR "${INTERNAL_INSTALL_PREFIX}"
    CMAKE_ARGS ${CMAKE_ARGS}
    EXCLUDE_FROM_ALL
)

check_git_submodule(dechamps_ASIOUtil)
ExternalProject_Add(
    dechamps_ASIOUtil
    ${EXTERNAL_PROJECT_GENERATOR_ARGS}
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/dechamps_ASIOUtil"
    USES_TERMINAL_CONFIGURE TRUE
    BUILD_ALWAYS TRUE USES_TERMINAL_BUILD TRUE
    INSTALL_DIR "${INTERNAL_INSTALL_PREFIX}"
    CMAKE_ARGS ${CMAKE_ARGS}
    EXCLUDE_FROM_ALL
    DEPENDS dechamps_cpputil
)

check_git_submodule(ASIOTest)
ExternalProject_Add(
    ASIOTest
    ${EXTERNAL_PROJECT_GENERATOR_ARGS}
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/ASIOTest"
    BUILD_ALWAYS TRUE USES_TERMINAL_BUILD TRUE
    INSTALL_DIR "${INTERNAL_INSTALL_PREFIX}"
    CMAKE_ARGS ${CMAKE_ARGS}
    EXCLUDE_FROM_ALL
    DEPENDS cxxopts dechamps_cpputil dechamps_cpplog dechamps_ASIOUtil libsndfile
)

ExternalProject_Add(
    FlexASIO
    ${EXTERNAL_PROJECT_GENERATOR_ARGS}
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/flexasio"
    BUILD_ALWAYS TRUE USES_TERMINAL_BUILD TRUE
    INSTALL_DIR "${INTERNAL_INSTALL_PREFIX}"
    CMAKE_ARGS ${CMAKE_ARGS}
    DEPENDS tinytoml portaudio dechamps_cpputil dechamps_cpplog dechamps_ASIOUtil ASIOTest
)

install(DIRECTORY "${INTERNAL_INSTALL_PREFIX}/" DESTINATION "${CMAKE_INSTALL_PREFIX}")
install(SCRIPT dechamps_CMakeUtils/InstallPdbFiles.cmake)

# Work around https://developercommunity.visualstudio.com/content/problem/618088/cmake-msvc-toolset-version-is-incorrect-in-visual.html
# Note that for InstallRequiredSystemLibraries to work you might also need to work around https://developercommunity.visualstudio.com/content/problem/618084/cmake-installrequiredsystemlibraries-broken-in-lat.html
if (MSVC_VERSION EQUAL 1921 AND MSVC_TOOLSET_VERSION EQUAL 141)
    set(MSVC_TOOLSET_VERSION 142)
endif()
# Work around https://developercommunity.visualstudio.com/t/1616850
if (MSVC_VERSION EQUAL 1930 AND MSVC_TOOLSET_VERSION EQUAL 142)
    cmake_host_system_information(RESULT VS_DIR QUERY VS_17_DIR)
    file(GLOB MSVC_REDIST_LIBRARIES "${VS_DIR}/VC/Redist/MSVC/*/${MSVC_C_ARCHITECTURE_ID}/Microsoft.VC143.CRT/*.dll")
    list(APPEND CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS "${MSVC_REDIST_LIBRARIES}")
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_NO_WARNINGS TRUE)
endif()
include(InstallRequiredSystemLibraries)
