//
// Created by kyle on 6/18/26.
//

#ifndef STEREO_FACE_TRACKING_FACE_TRACKING_INTERFACE_H
#define STEREO_FACE_TRACKING_FACE_TRACKING_INTERFACE_H

#include <cstdint>
#include <memory>
#include <vector>

#include <ng-log/logging.h>

#include <opencv2/core/core.hpp>

namespace re::face_track {
struct StereoFace {
  uint64_t id;
};

class StereoFaceTrackingCallbacks {
 public:
  virtual ~StereoFaceTrackingCallbacks() = default;
  virtual void OnNewStereoFaces(std::vector<StereoFace> faces) = 0;
};

class StereoFaceTrackingBase {
 public:
  enum class ReturnCode {
    kOk,
    kInitFailed,
    kFailed
  };

  explicit StereoFaceTrackingBase(std::unique_ptr<StereoFaceTrackingCallbacks> callbacks)
      : callbacks_(std::move(callbacks)) {}

  virtual ~StereoFaceTrackingBase() = default;

  ReturnCode Start() {
    if (!callbacks_) {
      return ReturnCode::kFailed;
    }
    return StartImpl();
  }

  // Pass by value and move is 'safe' since we don't want the owner of the images to be able to
  // modify them while the tracker is using them
  ReturnCode LookForFaces(cv::Mat l_img, cv::Mat r_img) {
    if (!callbacks_) { return ReturnCode::kFailed; }
    return LookForFacesImpl(std::move(l_img), std::move(r_img));
  }

  void Stop() {
    StopImpl();
  }

 protected:
  virtual ReturnCode StartImpl() = 0;
  virtual ReturnCode LookForFacesImpl(cv::Mat l_img, cv::Mat r_img) = 0;
  virtual void StopImpl() = 0;

  [[nodiscard]] bool TriggerOnNewStereoFaces(std::vector<StereoFace> faces) const {
    if (!callbacks_) {
      LOG(WARNING) << "No callbacks registered";
      return false;
    }
    callbacks_->OnNewStereoFaces(std::move(faces));
    return true;
  }

 private:
  std::unique_ptr<StereoFaceTrackingCallbacks> callbacks_;

};
}  // namespace re::face_track

#endif  //STEREO_FACE_TRACKING_FACE_TRACKING_INTERFACE_H
