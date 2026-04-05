cmake_minimum_required(VERSION 3.15)
project(perception_node)

set(SOURCES node_main.cpp)
add_executable(perception_node ${SOURCES})

if(MOSS_AVAILABLE)
    target_link_libraries(perception_node
        Threads::Threads
        mcom::mcom
        mshm::mshm
        mdds::mdds
        mruntime::mruntime
        mlog::mlog
        moss_drive_proto
        protobuf::libprotobuf
    )
else()
    target_link_libraries(perception_node
        Threads::Threads
        shared_data
    )
endif()

install(TARGETS perception_node RUNTIME DESTINATION bin)
