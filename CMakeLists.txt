cmake_minimum_required(VERSION 3.20)

project(cyaron_cpp VERSION 0.1.0 LANGUAGES CXX)

find_package(Threads REQUIRED)
add_library(cyaron INTERFACE)
add_library(cyaron::cyaron ALIAS cyaron)
target_include_directories(cyaron INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(cyaron INTERFACE cxx_std_20)
target_link_libraries(cyaron INTERFACE Threads::Threads)

option(CYARON_BUILD_TESTS "Build cyaron-cpp tests" ON)
if(CYARON_BUILD_TESTS)
    enable_testing()
    add_executable(cyaron_tests tests/test_main.cpp)
    target_link_libraries(cyaron_tests PRIVATE cyaron::cyaron)
    add_test(NAME cyaron_tests COMMAND cyaron_tests)
endif()

option(CYARON_BUILD_EXAMPLES "Build cyaron-cpp examples" OFF)
if(CYARON_BUILD_EXAMPLES)
    add_executable(generate_points examples/generate_points.cpp)
    target_link_libraries(generate_points PRIVATE cyaron::cyaron)
    add_executable(generate_graph examples/generate_graph.cpp)
    target_link_libraries(generate_graph PRIVATE cyaron::cyaron)
    add_executable(generate_dag examples/generate_dag.cpp)
    target_link_libraries(generate_dag PRIVATE cyaron::cyaron)
endif()
