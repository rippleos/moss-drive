cmake_minimum_required(VERSION 3.15)
project(control_node)

set(SOURCES node_main.cpp)
add_executable(control_node ${SOURCES})

target_include_directories(control_node PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)

if(MOSS_AVAILABLE)
    target_link_libraries(control_node
        Threads::Threads
        mcom::mcom
        mshm::mshm
        mdds::mdds
        mruntime::mruntime
        mlog::mlog
        mperf::mperf
        moss_drive_proto
        protobuf::libprotobuf
    )
else()
    target_link_libraries(control_node
        Threads::Threads
        shared_data
    )
endif()

install(TARGETS control_node RUNTIME DESTINATION bin)
