cmake_minimum_required(VERSION 3.22)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

option(METEOSTATION_HOST_TESTS_ONLY
    "Configure only the host-side unit tests" OFF)

if(METEOSTATION_HOST_TESTS_ONLY)
    project(Weather_Station C)
else()
    project(Weather_Station C CXX ASM)
endif()

if(METEOSTATION_HOST_TESTS_ONLY)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
    return()
endif()

# Flags only for sources
set(WARN_C
    -Wall -Wextra -Wpedantic
    -Wshadow
    -Wconversion
    -Wdouble-promotion
    -Wpointer-arith
    -Wvla
    -Wwrite-strings
    -Wcast-qual
    -Wcast-align=strict
    -Wfloat-equal

    -Wformat=2
    -Wformat-signedness
    -Wformat-overflow=2
    -Wformat-truncation=2

    -Wduplicated-cond
    -Wduplicated-branches
    -Wlogical-op
    -Wnull-dereference
    -Wswitch-default
    -Wswitch-enum
    -Wjump-misses-init

    # declarations
    -Wstrict-prototypes
    -Wmissing-prototypes
    -Wmissing-declarations
    -Wold-style-definition
    -Wredundant-decls
    -Wnested-externs

    # preprocessor
    -Wundef
    -Wunused-macros
    -Wmissing-include-dirs
    -Wtrampolines
    -Walloca
)

add_executable(${PROJECT_NAME})

set(CUBEMX_DIR ${CMAKE_CURRENT_SOURCE_DIR}/vendor/CubeMX_Meteostation)
add_subdirectory(${CUBEMX_DIR}/cmake/stm32cubemx cubemx_build)

# Treat CubeMX/HAL/CMSIS include dirs as system so their headers do not
# produce warnings when included from project sources
get_target_property(_cubemx_inc stm32cubemx INTERFACE_INCLUDE_DIRECTORIES)
if(_cubemx_inc)
    set_target_properties(stm32cubemx PROPERTIES
        INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${_cubemx_inc}")
endif()

target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Debug>:USE_FULL_ASSERT>
)
target_compile_definitions(stm32cubemx INTERFACE
    $<$<CONFIG:Debug>:USE_FULL_ASSERT>
)

set(APP_SOURCES
    app/src/app.c
    app/src/diagnostics.c
    app/src/logger.c
    app/src/startup.c
    drivers/driver_uart.c
    platform/stm32/diagnostics_port.c
)

target_sources(${PROJECT_NAME} PRIVATE ${APP_SOURCES})

set_source_files_properties(${APP_SOURCES} PROPERTIES
    COMPILE_OPTIONS "${WARN_C}"
)

target_include_directories(${PROJECT_NAME} PRIVATE
    app/
    app/src/
    app/inc/
    drivers/
    platform/stm32/
    toolchain/
)

target_compile_options(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Debug>:-Og>
    $<$<CONFIG:Debug>:-g3>
    $<$<CONFIG:Release>:-Os>
)

# CubeMX generated. CPP is not used in project, but if CPP will be added - do not remove this list
# Explanation: "Remove wrong libob.a library dependency when using cpp files"
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# This part resolves the "linker script not found [...] No such file or directory [...]"
# Initially, CubeMX expects that root CMakeLists and .ld are in the same directory
# This redefines -T option for Linker Flags with actual path to .ld file
file(GLOB LINKER_SCRIPTS ${CUBEMX_DIR}/*_FLASH.ld)
list(LENGTH LINKER_SCRIPTS _ld_count)
if(NOT _ld_count EQUAL 1)
    message(FATAL_ERROR "Expected one *_FLASH.ld in ${CUBEMX_DIR}, but found: ${_ld_count}")
endif()
string(REGEX REPLACE "-T *\"[^\"]+\\.ld\"" "" CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS}")
target_link_options(${PROJECT_NAME} PRIVATE -T${LINKER_SCRIPTS})

# Making this field as PRIVATE will cause error
# /cmake/stm32cubemx/CMakeLists.txt uses the plain signature for target_link_libraries with same target
target_link_libraries(${PROJECT_NAME} stm32cubemx)