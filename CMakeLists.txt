# SPDX-FileCopyrightText: 2026 Pascal Klose
# SPDX-License-Identifier: LGPL-3.0-or-later

cmake_minimum_required(VERSION 3.25)

project(istar-acdata VERSION 0.1.0 LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    # At least as strict as the applications that add the library, so a warning shows up here first. An application
    # brings its own flags; these are not forced on it.
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Wall -Wextra -Wpedantic)
    endif()
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Core)

# Istar::ByteReader: https://github.com/Istarlabs/istar-common. An application that uses it as well has added it
# already.
if(NOT TARGET Istar::Core)
    add_subdirectory(external/istar-common)
endif()

add_library(istar-acdata STATIC
    src/acdata/broadcasting.cpp
    src/acdata/broadcasting.h
    src/acdata/cars.cpp
    src/acdata/cars.h
    src/acdata/evo.h
    src/acdata/names.cpp
    src/acdata/names.h
    src/acdata/pages.h
    src/acdata/parser.cpp
    src/acdata/parser.h
    src/acdata/remotetelemetry.cpp
    src/acdata/remotetelemetry.h
)
add_library(IstarAcData::AcData ALIAS istar-acdata)

# std::expected
target_compile_features(istar-acdata PUBLIC cxx_std_23)
target_include_directories(istar-acdata PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(istar-acdata PUBLIC Qt6::Core PRIVATE Istar::Core)
# Linked into a shared library or a position-independent executable as well.
set_target_properties(istar-acdata PROPERTIES POSITION_INDEPENDENT_CODE ON)

# The tests come with the library on its own, not when an application adds it with add_subdirectory().
option(ISTAR_ACDATA_TESTS "Build the tests of istar-acdata" ${PROJECT_IS_TOP_LEVEL})

if(ISTAR_ACDATA_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
