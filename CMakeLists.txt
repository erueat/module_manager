cmake_minimum_required(VERSION 3.0...3.28)
project(activity_front)

set(BIN_NAME "module_manager_demo")

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --std=c++11")
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
file(GLOB SRC_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

add_executable(${BIN_NAME} ${SRC_FILES})
target_link_libraries(${BIN_NAME})