//
// Created by kyle on 6/25/26.
//

#ifndef STEREO_FACE_TRACKING_INSPIRE_FACE_TRACKER_H
#define STEREO_FACE_TRACKING_INSPIRE_FACE_TRACKER_H

#include <intypedef.h>

#include "face_tracking/face_tracking_interface.h"

namespace re::face_track {

class InspireFaceTracker : public StereoFaceTrackingBase {
 public:
  explicit InspireFaceTracker(std::unique_ptr<StereoFaceTrackingCallbacks> callbacks)
      : StereoFaceTrackingBase(std::move(callbacks)) {}

  ~InspireFaceTracker() override = default;

 protected:
  ReturnCode StartImpl() override;
  ReturnCode LookForFacesImpl(cv::Mat l_img, cv::Mat r_img) override;
  void StopImpl() override;

 private:
  bool face_launch_succeeded{false};
  HFSession session_{nullptr};
  HFloat recommended_cosine_threshold_{0.0F};
};

} // namespace re::face_track


#endif  //STEREO_FACE_TRACKING_INSPIRE_FACE_TRACKER_H
