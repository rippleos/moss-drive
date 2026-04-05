cmake_minimum_required(VERSION 3.14)
project(moss_drive)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# =============================================================================
# MOSS Configuration
# =============================================================================
# MOSS_ROOT: Root directory of MOSS project (contains all moss modules)
# =============================================================================

if(NOT DEFINED MOSS_ROOT)
    set(MOSS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../moss" CACHE PATH "MOSS project root")
endif()

message(STATUS "MOSS_ROOT: ${MOSS_ROOT}")

# =============================================================================
# Build Mode: Simulation vs MOSS
# =============================================================================

option(SIMULATION_MODE "Build simulation nodes without MOSS dependencies" OFF)

if(SIMULATION_MODE)
    message(STATUS "Building in SIMULATION MODE (no MOSS dependencies)")
    set(MOSS_AVAILABLE FALSE)
else()
    message(STATUS "Building with MOSS dependencies")
    set(MOSS_AVAILABLE TRUE)

    # CMAKE_PREFIX_PATH lets find_package locate each module's cmake config
    # Each module's cmake config lives in <module>/build/cmake/<module>Config.cmake
    set(CMAKE_PREFIX_PATH
        "${MOSS_ROOT}/mshm/build"
        "${MOSS_ROOT}/mdds/build"
        "${MOSS_ROOT}/mlog/build"
        "${MOSS_ROOT}/msafety/build"
        "${MOSS_ROOT}/mruntime/build"
        "${MOSS_ROOT}/msomeip/build"
        "${MOSS_ROOT}/mparam/build"
        "${MOSS_ROOT}/mcom/build"
        "${MOSS_ROOT}/mrouting/build"
        "${MOSS_ROOT}/mlaunch/build"
        "${MOSS_ROOT}/mvisual/build"
        "${MOSS_ROOT}/proto/build"
        "${MOSS_ROOT}"
        CACHE PATH "Search paths for moss cmake configs"
    )

    find_package(Threads REQUIRED)
    find_package(Protobuf REQUIRED)
    find_package(mshm REQUIRED)
    find_package(mdds REQUIRED)
    find_package(mruntime REQUIRED)
    find_package(mlog REQUIRED)
    find_package(mcom REQUIRED)
endif()

# =============================================================================
# Global Include Paths (for proto generation)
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
