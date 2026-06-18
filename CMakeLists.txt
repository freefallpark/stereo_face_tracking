cmake_minimum_required(VERSION 4.2)
project(stereo_face_tracking)

set(CMAKE_CXX_STANDARD 17)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
add_compile_options(-Wall -Wextra -pedantic -Werror)

find_package(ng-log REQUIRED)
link_libraries(ng-log::ng-log)

add_subdirectory(face_tracking)
add_subdirectory(process)

add_executable(stereo_face_tracking main.cpp)
target_link_libraries(stereo_face_tracking PRIVATE Process)
