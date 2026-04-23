cmake_minimum_required(VERSION 3.14)
project(moss_drive)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# =============================================================================
# MOSS Configuration
# =============================================================================

if(NOT DEFINED MOSS_ROOT)
    set(MOSS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../moss" CACHE PATH "MOSS project root")
endif()

message(STATUS "MOSS_ROOT: ${MOSS_ROOT}")

# =============================================================================
# Build Mode: Simulation vs MOSS
# =============================================================================

option(SIMULATION_MODE "Build simulation nodes without MOSS dependencies" OFF)
option(ENABLE_METRICS "Enable mperf metrics collection" ON)

if(SIMULATION_MODE)
    message(STATUS "Building in SIMULATION MODE (no MOSS dependencies)")
    set(MOSS_AVAILABLE FALSE)
    find_package(Threads REQUIRED)
    find_package(Protobuf REQUIRED)
else()
    message(STATUS "Building with MOSS dependencies")
    set(MOSS_AVAILABLE TRUE)

    set(CMAKE_PREFIX_PATH
        "${MOSS_ROOT}/build/mshm/lib/cmake/mshm"
        "${MOSS_ROOT}/build/mdds/lib/cmake/mdds"
        "${MOSS_ROOT}/build/mruntime/lib/cmake/mruntime"
        "${MOSS_ROOT}/build/mlog/lib/cmake/mlog"
        "${MOSS_ROOT}/build/mcom/lib/cmake/mcom"
        "${MOSS_ROOT}/build/mperf/lib/cmake/mperf"
        "${MOSS_ROOT}/build/mperf"
        CACHE PATH "Search paths for moss cmake configs"
    )

    # Add MOSS proto include path
    include_directories("${MOSS_ROOT}/moss/proto/include")

    # Add MOSS build include paths
    include_directories(
        "${MOSS_ROOT}/build/mperf/include"
    )

    # Define mock prometheus for mperf
    add_compile_definitions(MPERF_USE_MOCK_PROMETHEUS)

    find_package(Threads REQUIRED)
    find_package(Protobuf REQUIRED)
    find_package(mshm REQUIRED)
    find_package(mdds REQUIRED)
    find_package(mruntime REQUIRED)
    find_package(mlog REQUIRED)
    find_package(mcom REQUIRED)
    find_package(mperf REQUIRED)

    if(ENABLE_METRICS)
        find_package(mperf REQUIRED)
        message(STATUS "mperf metrics enabled")
    endif()
endif()

# =============================================================================
# Global Include Paths
# =============================================================================

include_directories(
    "${CMAKE_CURRENT_BINARY_DIR}/proto/generated"
)

# =============================================================================
# Build Proto Files
# =============================================================================

add_subdirectory(proto)

# =============================================================================
# Build Shared Data Library
# =============================================================================

add_library(shared_data STATIC
    src/shared_data.cpp
)
target_include_directories(shared_data PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# =============================================================================
# Build Individual Nodes
# =============================================================================

add_subdirectory(src/perception_node)
add_subdirectory(src/localization_node)
add_subdirectory(src/planning_node)
add_subdirectory(src/control_node)
add_subdirectory(src/safety_monitor_node)
add_subdirectory(src/visualization_node)

if(NOT SIMULATION_MODE AND ENABLE_METRICS)
    add_subdirectory(src/metrics_node)
endif()

# =============================================================================
# Install Targets
# =============================================================================

install(TARGETS
    perception_node
    localization_node
    planning_node
    control_node
    safety_monitor_node
    visualization_node
    RUNTIME DESTINATION bin
)

if(NOT SIMULATION_MODE AND ENABLE_METRICS)
    install(TARGETS metrics_node RUNTIME DESTINATION bin)
endif()
