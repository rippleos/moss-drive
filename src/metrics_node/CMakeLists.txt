cmake_minimum_required(VERSION 3.14)

add_executable(metrics_node
    node_main.cpp
)

target_link_libraries(metrics_node PRIVATE
    shared_data
    mperf
    mlog
    Threads::Threads
)

target_include_directories(metrics_node PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
)

install(TARGETS metrics_node RUNTIME DESTINATION bin)
