cmake_minimum_required(VERSION 3.15)
project(moss_drive_proto)

find_package(Protobuf REQUIRED)

# Workaround: find protobuf executable
find_program(PROTOBUF_PROTOC protoc)
if(NOT PROTOBUF_PROTOC)
    message(FATAL_ERROR "protoc not found")
endif()

# Proto files
set(PROTO_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/header.proto
    ${CMAKE_CURRENT_SOURCE_DIR}/moss_drive.proto
)

# Create generated directory
set(GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GENERATED_DIR})

# Generate C++ sources using protoc directly
message(STATUS "Protobuf_PROTOC = ${Protobuf_PROTOC}")
message(STATUS "GENERATED_DIR = ${GENERATED_DIR}")
message(STATUS "CMAKE_CURRENT_SOURCE_DIR = ${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "MOSS_ROOT = ${MOSS_ROOT}")

foreach(PROTO ${PROTO_FILES})
    get_filename_component(PROTO_NAME ${PROTO} NAME_WE)
    message(STATUS "Generating ${PROTO_NAME} from ${PROTO}")
    execute_process(
        COMMAND ${PROTOBUF_PROTOC} --cpp_out=${GENERATED_DIR} -I${CMAKE_CURRENT_SOURCE_DIR} -I${MOSS_ROOT}/proto/include ${PROTO}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE OUT
        RESULT_VARIABLE RET
    )
    message(STATUS "OUT = ${OUT}")
    message(STATUS "RET = ${RET}")
    if(NOT RET EQUAL 0)
        message(FATAL_ERROR "Failed to generate ${PROTO}")
    endif()
endforeach()

# Create library with generated sources
add_library(${PROJECT_NAME} STATIC
    ${GENERATED_DIR}/header.pb.cc
    ${GENERATED_DIR}/moss_drive.pb.cc
)
target_include_directories(${PROJECT_NAME} PUBLIC
    ${GENERATED_DIR}
    ${MOSS_ROOT}/proto/include
)
target_link_libraries(${PROJECT_NAME} PUBLIC
    protobuf::libprotobuf
)
set_target_properties(${PROJECT_NAME} PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
