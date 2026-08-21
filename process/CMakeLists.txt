add_library(Process process.cpp)
find_package(StereoCameraIpc REQUIRED)
target_link_libraries(Process PUBLIC StereoCameraIpc::Client StereoFaceTrackingBase)