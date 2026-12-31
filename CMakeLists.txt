cmake_minimum_required(VERSION 3.21 FATAL_ERROR)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(Versus VERSION 1.2.0 LANGUAGES C CXX)

if(WIN32)
    set(GEODE_DONT_INSTALL_MODS OFF CACHE BOOL
        "Install Versus after a local Windows build"
    )
endif()

if(MSVC)
    set(GEODE_DISABLE_PRECOMPILED_HEADERS ON CACHE BOOL "" FORCE)
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
list(FILTER SOURCES EXCLUDE REGEX "/src/compat/(gd[0-9]+|eclipse)/")
add_library(${PROJECT_NAME} SHARED ${SOURCES})
if(APPLE)
    target_link_libraries(${PROJECT_NAME} "-framework CoreText" "-framework CoreGraphics"
        "-framework CoreFoundation")
endif()
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /Z7 /FS /MP)
    target_link_options(${PROJECT_NAME} PRIVATE
        "/MAP:${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/tipp7.versus.map")
endif()
if(WIN32)
    target_link_options(${PROJECT_NAME} PRIVATE "LINKER:/Brepro")
endif()

set(GEODE_SDK_PATH "$ENV{GEODE_SDK}")
if(NOT GEODE_SDK_PATH)
    message(FATAL_ERROR
        "Unable to find the Geode SDK. Set GEODE_SDK to the SDK directory."
    )
endif()
file(TO_CMAKE_PATH "${GEODE_SDK_PATH}" GEODE_SDK_PATH)
if(NOT EXISTS "${GEODE_SDK_PATH}/CMakeLists.txt")
    message(FATAL_ERROR
        "GEODE_SDK does not point to a valid Geode SDK: ${GEODE_SDK_PATH}"
    )
endif()
message(STATUS "Found Geode: ${GEODE_SDK_PATH}")

add_subdirectory("${GEODE_SDK_PATH}" "${CMAKE_CURRENT_BINARY_DIR}/geode")

if(GEODE_GD_VERSION STREQUAL "2.2081")
    set(VERSUS_COMPAT gd2081)
elseif(GEODE_GD_VERSION STREQUAL "2.2091")
    set(VERSUS_COMPAT gd2091)
else()
    message(FATAL_ERROR
        "Versus builds for GD 2.2081 (Geode 5) and GD 2.2091 (Geode 6); this Geode SDK is for GD ${GEODE_GD_VERSION}"
    )
endif()
file(GLOB VERSUS_COMPAT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/compat/${VERSUS_COMPAT}/*.cpp")
target_sources(${PROJECT_NAME} PRIVATE ${VERSUS_COMPAT_SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/compat/${VERSUS_COMPAT}")
message(STATUS "Versus: GD ${GEODE_GD_VERSION} (src/compat/${VERSUS_COMPAT})")

if(NOT GEODE_DISABLE_CLI_CALLS)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/mod.json" VERSUS_MOD_JSON)
    string(JSON VERSUS_MOD_GD ERROR_VARIABLE VERSUS_MOD_GD_ERROR GET "${VERSUS_MOD_JSON}" gd win)
    if(NOT VERSUS_MOD_GD STREQUAL GEODE_GD_VERSION)
        message(FATAL_ERROR
            "mod.json is for GD ${VERSUS_MOD_GD}, but this Geode SDK is for GD ${GEODE_GD_VERSION}. "
            "Switch mod.json first: python tools/geode_package.py modjson ${GEODE_GD_VERSION}"
        )
    endif()
endif()

setup_geode_mod(${PROJECT_NAME})

option(VERSUS_ARGON "Link Argon for the account verification test (GD 2.2081)" ON)
if(VERSUS_COMPAT STREQUAL "gd2091")
    target_compile_definitions(${PROJECT_NAME} PRIVATE VERSUS_ARGON=1)
else()
    if(VERSUS_ARGON)
        set(FETCHCONTENT_FULLY_DISCONNECTED OFF)
        CPMAddPackage("gh:GlobedGD/argon@1.5.1")
        unset(FETCHCONTENT_FULLY_DISCONNECTED)
    endif()
    if(VERSUS_ARGON AND TARGET argon)
        target_link_libraries(${PROJECT_NAME} argon)
        target_compile_definitions(${PROJECT_NAME} PRIVATE VERSUS_ARGON=1)
    else()
        if(VERSUS_ARGON)
            message(WARNING "Argon could not be fetched: building without the Argon test button")
        endif()
        target_compile_definitions(${PROJECT_NAME} PRIVATE VERSUS_ARGON=0)
    endif()
endif()

option(VERSUS_USE_ECLIPSE_API "Read Eclipse's settings when its package is for this Geode version" ON)
option(VERSUS_REQUIRE_ECLIPSE_API "Stop when this build can't read Eclipse's settings" OFF)
set(VERSUS_ECLIPSE_SOURCE Unreadable.cpp)
set(VERSUS_ECLIPSE_DEP "${CMAKE_CURRENT_BINARY_DIR}/geode-deps/eclipse.eclipse-menu")
if(VERSUS_USE_ECLIPSE_API AND EXISTS "${VERSUS_ECLIPSE_DEP}/mod.json")
    file(READ "${VERSUS_ECLIPSE_DEP}/mod.json" VERSUS_ECLIPSE_JSON)
    string(JSON VERSUS_ECLIPSE_GEODE ERROR_VARIABLE VERSUS_ECLIPSE_ERROR GET "${VERSUS_ECLIPSE_JSON}" geode)
    string(REGEX MATCH "^v?([0-9]+)" VERSUS_ECLIPSE_MATCH "${VERSUS_ECLIPSE_GEODE}")
    set(VERSUS_ECLIPSE_MAJOR "${CMAKE_MATCH_1}")
    string(REGEX MATCH "^([0-9]+)" VERSUS_GEODE_MATCH "${GEODE_VERSION}")
    set(VERSUS_GEODE_MAJOR "${CMAKE_MATCH_1}")
    set(VERSUS_ECLIPSE_HEADER "")
    if(NOT VERSUS_ECLIPSE_ERROR AND VERSUS_ECLIPSE_MAJOR STREQUAL VERSUS_GEODE_MAJOR)
        if(EXISTS "${VERSUS_ECLIPSE_DEP}/config.hpp")
            set(VERSUS_ECLIPSE_HEADER "eclipse.eclipse-menu/config.hpp")
        elseif(EXISTS "${VERSUS_ECLIPSE_DEP}/include/config.hpp")
            set(VERSUS_ECLIPSE_HEADER "eclipse.eclipse-menu/include/config.hpp")
        endif()
    endif()
    if(VERSUS_ECLIPSE_HEADER)
        set(VERSUS_ECLIPSE_SOURCE Readable.cpp)
        file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/versus-eclipse/VersusEclipseConfig.hpp"
            CONTENT "#pragma once\n#include <${VERSUS_ECLIPSE_HEADER}>\n")
        target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/versus-eclipse")
    endif()
    message(STATUS "Versus: Eclipse package for Geode ${VERSUS_ECLIPSE_GEODE} -> src/compat/eclipse/${VERSUS_ECLIPSE_SOURCE}")
else()
    message(STATUS "Versus: no Eclipse package or VERSUS_USE_ECLIPSE_API=OFF -> src/compat/eclipse/${VERSUS_ECLIPSE_SOURCE}")
endif()
if(VERSUS_REQUIRE_ECLIPSE_API AND NOT VERSUS_ECLIPSE_SOURCE STREQUAL "Readable.cpp")
    message(FATAL_ERROR
        "Versus: this build can't read Eclipse's settings (geode-deps/eclipse.eclipse-menu is missing or not for "
        "Geode ${GEODE_VERSION})."
    )
endif()
target_sources(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/compat/eclipse/${VERSUS_ECLIPSE_SOURCE}")
