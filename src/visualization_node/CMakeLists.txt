cmake_minimum_required(VERSION 3.15)
project(visualization_node)

set(SOURCES node_main.cpp)
add_executable(visualization_node ${SOURCES})

if(MOSS_AVAILABLE)
    target_link_libraries(visualization_node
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
    target_link_libraries(visualization_node
        Threads::Threads
        shared_data
    )
endif()

install(TARGETS visualization_node RUNTIME DESTINATION bin)
