#include <iostream>
#include <atomic>
#include <csignal>
#include <stereo_camera/ipc/fastdds/fastdds_client.h>

#include "face_tracking/face_tracking_interface.h"
#include "face_tracking/inspire_face/inspire_face_tracker.h"
#include "process/process.h"

namespace {
std::atomic<bool> g_quit{false};
void SignalHandler(int) {
  g_quit = true;
}

re::face_track::Process::ClientInjector FastDdsClientInjector() {
  auto injector = [](std::unique_ptr<re::stereo_camera::ClientCallbacks> cb) {
    return std::make_unique<re::stereo_camera::FastDdsClient>(std::move(cb));
  };
  return injector;
}
re::face_track::Process::StereoFaceTrackingInjector InspireFaceTrackingInjector() {
  auto injector = [](std::unique_ptr<re::face_track::StereoFaceTrackingCallbacks> cb)
      -> std::unique_ptr<re::face_track::StereoFaceTrackingBase> {
    return std::make_unique<re::face_track::InspireFaceTracker>(std::move(cb));
  };
  return injector;
}



}  // namespace

int main() {
  signal(SIGINT, SignalHandler);
  signal(SIGTERM, SignalHandler);

  if (!nglog::IsLoggingInitialized()) {
    nglog::InitializeLogging("stereo_face_tracking");
  }

  const re::face_track::Process process(FastDdsClientInjector(), InspireFaceTrackingInjector());
  switch (process.Run(g_quit)) {
    case re::face_track::Process::ReturnCode::kOk:
      return 0;
    case re::face_track::Process::ReturnCode::kInitFailure:
      return 1;
  }
  return 0;
}
