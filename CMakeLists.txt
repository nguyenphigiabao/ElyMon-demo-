cmake_minimum_required(VERSION 3.16)

project(ELYMON
    VERSION 0.4.0
    DESCRIPTION "ELYMON - 2D top-down open-world survival RPG"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(ELYMON_FETCH_DEPS   "Download raylib / nlohmann_json when they are not installed" ON)
option(ELYMON_BUILD_TESTS  "Build the unit test executable" ON)
option(ELYMON_HIDE_CONSOLE "Hide the console window for Release builds on Windows" OFF)
option(ELYMON_DEV_TOOLS    "Enable testing shortcuts (F6 resources, F7/F8 levels)" OFF)
set(ELYMON_VERSION_SUFFIX "alpha" CACHE STRING "Release label shown after the version (empty for a final release)")

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
include(FetchContent)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
find_package(raylib QUIET)
if(NOT raylib_FOUND)
    if(NOT ELYMON_FETCH_DEPS)
        message(FATAL_ERROR "raylib was not found and ELYMON_FETCH_DEPS is OFF.")
    endif()
    message(STATUS "raylib not found on this system - downloading raylib 5.5")
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
    FetchContent_MakeAvailable(raylib)
endif()

find_package(nlohmann_json 3.2.0 QUIET)
if(NOT nlohmann_json_FOUND)
    if(NOT ELYMON_FETCH_DEPS)
        message(FATAL_ERROR "nlohmann_json was not found and ELYMON_FETCH_DEPS is OFF.")
    endif()
    message(STATUS "nlohmann_json not found on this system - downloading v3.11.3")
    FetchContent_Declare(nlohmann_json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)
    FetchContent_MakeAvailable(nlohmann_json)
endif()

# ---------------------------------------------------------------------------
# Engine library (everything except main.cpp) - shared by the game and tests
# ---------------------------------------------------------------------------
file(GLOB_RECURSE ELYMON_ENGINE_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
list(REMOVE_ITEM ELYMON_ENGINE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)

add_library(elymon_engine STATIC ${ELYMON_ENGINE_SOURCES})
target_include_directories(elymon_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(elymon_engine PUBLIC raylib nlohmann_json::nlohmann_json)
target_compile_definitions(elymon_engine PUBLIC
    ELYMON_VERSION_STRING="${PROJECT_VERSION}$<$<BOOL:${ELYMON_VERSION_SUFFIX}>:-${ELYMON_VERSION_SUFFIX}>")
if(ELYMON_DEV_TOOLS)
    target_compile_definitions(elymon_engine PUBLIC ELYMON_DEV_TOOLS=1)
endif()

if(MSVC)
    target_compile_options(elymon_engine PRIVATE /W4 /permissive-)
else()
    target_compile_options(elymon_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Game executable
# ---------------------------------------------------------------------------
add_executable(ELYMON src/main.cpp)
target_link_libraries(ELYMON PRIVATE elymon_engine)

if(MINGW)
    target_link_options(ELYMON PRIVATE -static-libgcc -static-libstdc++)
endif()
if(WIN32 AND ELYMON_HIDE_CONSOLE AND CMAKE_BUILD_TYPE STREQUAL "Release")
    if(MSVC)
        target_link_options(ELYMON PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    else()
        target_link_options(ELYMON PRIVATE -mwindows)
    endif()
endif()

# Copy runtime DLLs (for example a shared raylib from MSYS2) next to the executable.
if(WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.21)
    add_custom_command(TARGET ELYMON POST_BUILD
        COMMAND ${CMAKE_COMMAND}
            "-DDLLS=$<TARGET_RUNTIME_DLLS:ELYMON>"
            "-DDEST=$<TARGET_FILE_DIR:ELYMON>"
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/CopyRuntimeDlls.cmake
        VERBATIM)
endif()

# The game finds data/ and assets/ by searching upward from the executable,
# so running from build/ uses the live files in the project root (no stale copies).
install(TARGETS ELYMON RUNTIME DESTINATION .)
install(DIRECTORY data assets DESTINATION .)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(ELYMON_BUILD_TESTS)
    enable_testing()
    add_executable(elymon_tests tests/test_main.cpp)
    target_link_libraries(elymon_tests PRIVATE elymon_engine)
    if(MINGW)
        target_link_options(elymon_tests PRIVATE -static-libgcc -static-libstdc++)
    endif()
    add_test(NAME elymon_tests COMMAND elymon_tests
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif()
