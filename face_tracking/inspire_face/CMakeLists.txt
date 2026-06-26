add_library(InspireFaceTracker inspire_face_tracker.cpp inspire_face_tracker.h  )
target_link_libraries(InspireFaceTracker PRIVATE StereoFaceTrackingBase)


# TODO(pkyle): Bring this library in, in a more portable way. this is obviously hacky, but i got some weird cmake issues
#              when trying to install the lib from source into the 'custom_libs/install' dir
target_link_libraries(InspireFaceTracker
        PUBLIC /home/kyle/custom_libs/inspire_face/build/inspireface-linux-ubuntu/InspireFace/lib/libInspireFace.so)
target_include_directories(InspireFaceTracker
        PUBLIC /home/kyle/custom_libs/inspire_face/build/inspireface-linux-ubuntu/InspireFace/include)
