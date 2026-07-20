cmake_minimum_required(VERSION 3.5)
project(assist_main)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(assist_core REQUIRED)
find_package(assist_treeio REQUIRED)

add_executable(${PROJECT_NAME} ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} assist_core assist_treeio)

set_target_properties(${PROJECT_NAME} PROPERTIES LINK_FLAGS "-Wl,-rpath,../lib")

