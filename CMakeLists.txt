cmake_minimum_required(VERSION 4.2)
project(stereo_face_tracking)

set(CMAKE_CXX_STANDARD 17)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
#add_compile_options(-Wall -Wextra -pedantic -Werror)

find_package(ng-log REQUIRED)
link_libraries(ng-log::ng-log)

add_subdirectory(face_tracking)
add_subdirectory(process)

add_executable(stereo_face_tracking main.cpp face_tracking/inspire_face/inspire_face_tracker.cpp)

find_package(StereoCameraIpc REQUIRED)
target_link_libraries(stereo_face_tracking PRIVATE StereoCameraIpc::FastDdsClient Process)
target_link_libraries(stereo_face_tracking
        PUBLIC /home/kyle/custom_libs/inspire_face/build/inspireface-linux-ubuntu/InspireFace/lib/libInspireFace.so)
target_include_directories(stereo_face_tracking
        PUBLIC /home/kyle/custom_libs/inspire_face/build/inspireface-linux-ubuntu/InspireFace/include)
