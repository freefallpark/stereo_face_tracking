//
// Created by kyle on 6/25/26.
//

#include "inspire_face_tracker.h"

#include <inspireface.h>
namespace {
constexpr std::string_view kPackPath = "/home/kyle/custom_libs/inspire_face/test_res/pack/Pikachu";
constexpr HOption kOptions = HF_ENABLE_FACE_RECOGNITION | HF_ENABLE_QUALITY;
constexpr HFDetectMode kDetectMode = HF_DETECT_MODE_ALWAYS_DETECT;
constexpr HInt32 kMaxFacesDetected = 10;
constexpr HInt32 kDetectPixelLevel = 160;
}  // namespace

namespace re::face_track {

StereoFaceTrackingBase::ReturnCode InspireFaceTracker::StartImpl() {
  HResult result = HFLaunchInspireFace(kPackPath.data());
  if (result != HSUCCEED) {
    HFLogPrint(HF_LOG_ERROR, "Load Resource Error: %d", result);
    return ReturnCode::kFailed;
  }

  result = HFCreateInspireFaceSessionOptional(
      kOptions, kDetectMode, kMaxFacesDetected, kDetectPixelLevel, -1, &session_);
  if (result != HSUCCEED || session_ == nullptr) {
    HFLogPrint(HF_LOG_ERROR, "Create Session Error: %d", result);
    return ReturnCode::kFailed;
  }


  return ReturnCode::kOk;
}
void InspireFaceTracker::StopImpl() {
  auto ret = HFReleaseInspireFaceSession(session_);
  if (ret != HSUCCEED) {
    HFLogPrint(HF_LOG_ERROR, "Release Session Error: %d", ret);
  }
  HFTerminateInspireFace();
}
}  // namespace re::face_track