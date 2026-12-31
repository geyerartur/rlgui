cmake_minimum_required(VERSION 3.21.0)

project(
    rlgui
    VERSION 0.1.0
    DESCRIPTION "Retained-mode GUI library for raylib"
    LANGUAGES C
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(RLGUI_AMALGAMATE_MODE "single" CACHE STRING "Amalgamation mode: single or dual")
set_property(CACHE RLGUI_AMALGAMATE_MODE PROPERTY STRINGS "single" "dual")

file(GLOB_RECURSE RLGUI_RAW_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
)

find_package(Python3 COMPONENTS Interpreter REQUIRED)
set(RLGUI_AMALGAMATE_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/tools/amalgamate.py")

if(RLGUI_AMALGAMATE_MODE STREQUAL "single")

    set(RLGUI_DIST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/dist/single")
    set(RLGUI_OUT_FILES "${RLGUI_DIST_DIR}/rlgui.h")

    add_custom_command(
        OUTPUT ${RLGUI_OUT_FILES}
        COMMAND ${Python3_EXECUTABLE} "${RLGUI_AMALGAMATE_SCRIPT}" --mode single
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        DEPENDS ${RLGUI_RAW_SOURCES} "${RLGUI_AMALGAMATE_SCRIPT}"
        COMMENT "[INFO] amalgamating rlgui into dist/single/rlgui.h..."
    )

    add_custom_target(rlgui_generate ALL DEPENDS ${RLGUI_OUT_FILES})

    add_library(rlgui INTERFACE)
    add_dependencies(rlgui rlgui_generate)
    target_include_directories(rlgui INTERFACE
        $<BUILD_INTERFACE:${RLGUI_DIST_DIR}>
        $<INSTALL_INTERFACE:include>
    )

elseif(RLGUI_AMALGAMATE_MODE STREQUAL "dual")
    set(RLGUI_DIST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/dist/dual")
    set(RLGUI_OUT_FILES "${RLGUI_DIST_DIR}/rlgui.h" "${RLGUI_DIST_DIR}/rlgui.c")

    add_custom_command(
        OUTPUT ${RLGUI_OUT_FILES}
        COMMAND ${Python3_EXECUTABLE} "${RLGUI_AMALGAMATE_SCRIPT}" --mode dual
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        DEPENDS ${RLGUI_RAW_SOURCES} "${RLGUI_AMALGAMATE_SCRIPT}"
        COMMENT "[INFO] amalgamating rlgui into dist/dual/rlgui.h and rlgui.c..."
    )

    add_custom_target(rlgui_generate ALL DEPENDS ${RLGUI_OUT_FILES})

    add_library(rlgui INTERFACE)
    add_dependencies(rlgui rlgui_generate)
    target_sources(rlgui INTERFACE
        $<BUILD_INTERFACE:${RLGUI_DIST_DIR}/rlgui.c>
    )
    target_include_directories(rlgui INTERFACE
        $<BUILD_INTERFACE:${RLGUI_DIST_DIR}>
        $<INSTALL_INTERFACE:include>
    )
else()
    message(FATAL_ERROR "[ERROR] Invalid RLGUI_AMALGAMATE_MODE: '${RLGUI_AMALGAMATE_MODE}'. Expected 'single' or 'dual'.")
endif()

add_library(rlgui::rlgui ALIAS rlgui)

if(NOT PROJECT_IS_TOP_LEVEL)
    return()
endif()

set(GIT_SHA "Unknown" CACHE STRING "SHA this build was generated from")
string(SUBSTRING "${GIT_SHA}" 0 8 GIT_SHORT_SHA)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(test)
endif()

option(RLGUI_BUILD_EXAMPLES "Build rlgui examples" OFF)
if(RLGUI_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
