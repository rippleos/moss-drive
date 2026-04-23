cmake_minimum_required(VERSION 3.15)
project(localization_node)

set(SOURCES node_main.cpp)
add_executable(localization_node ${SOURCES})

target_include_directories(localization_node PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)

if(MOSS_AVAILABLE)
    target_link_libraries(localization_node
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
    target_link_libraries(localization_node
        Threads::Threads
        shared_data
    )
endif()

install(TARGETS localization_node RUNTIME DESTINATION bin)
