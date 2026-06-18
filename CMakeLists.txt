cmake_minimum_required(VERSION 4.2)
project(stereo_face_tracking)

set(CMAKE_CXX_STANDARD 17)
add_subdirectory(process)
add_subdirectory(face_tracking)

add_executable(stereo_face_tracking main.cpp)
target_link_libraries(stereo_face_tracking PRIVATE Process)
