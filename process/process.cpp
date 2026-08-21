//
// Created by kyle on 6/11/26.
//

#include "process.h"

#include <thread>
#include <chrono>

#include <ng-log/logging.h>

namespace re::face_track {
namespace {
cv::Mat FrameToMat(const stereo_camera::Frame& frame) {
  auto d = frame.pixel_data();
  auto mat = cv::Mat(frame.height(), frame.width(), CV_8UC1, d.data());
  return mat;
}
}  // namespace

Process::Process(const ClientInjector& client_injector,
                 const StereoFaceTrackingInjector& face_tracking_injector)
    : client_injector_(client_injector), face_tracking_injector_(face_tracking_injector) {
  if (client_injector) {
    client_ = client_injector(std::make_unique<ClientCallbackAdaptor>(*this));
  }
  if (face_tracking_injector) {
    face_tracking_ = face_tracking_injector(std::make_unique<StereoCallbackAdaptor>(*this));
  }
}
Process::ReturnCode Process::Run(const std::atomic<bool>& g_quit) const {
  if (!client_injector_) {
    LOG(ERROR) << "Client injector must not be null";
    return ReturnCode::kInitFailure;
  }
  if (!face_tracking_injector_) {
    LOG(ERROR) << "Face tracking injector must not be null";
    return ReturnCode::kInitFailure;
  }
  if (!client_) {
    LOG(ERROR) << "Client must not be null";
    return ReturnCode::kInitFailure;
  }
  if (!face_tracking_) {
    LOG(ERROR) << "Face tracking must not be null";
    return ReturnCode::kInitFailure;
  }

  // TODO(pkyle):initialize server before facetracking.
  if (face_tracking_->Start() != StereoFaceTrackingBase::ReturnCode::kOk) {
    return ReturnCode::kInitFailure;
  }
  if (client_->Init() != stereo_camera::Client::ReturnCode::kOk) {
    return ReturnCode::kInitFailure;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  while (!g_quit.load()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  face_tracking_->Stop();
  client_->Close();
  return ReturnCode::kOk;
}
Process::ClientCallbackAdaptor::ClientCallbackAdaptor(Process& process) : process_(process) {}
void Process::ClientCallbackAdaptor::OnNewStereoData(const stereo_camera::StereoData& stereo_data) {
  process_.NewStereoDataHandler(stereo_data);
}

Process::StereoCallbackAdaptor::StereoCallbackAdaptor(Process& process) : process_(process) {}
void Process::StereoCallbackAdaptor::OnNewStereoFaces(const std::vector<StereoFace> faces) {
  process_.NewStereoFacesHandler(faces);
}
void Process::NewStereoDataHandler(const stereo_camera::StereoData& stere_data) const {
  const auto l_img = FrameToMat(stere_data.left());
  const auto r_img = FrameToMat(stere_data.right());
  face_tracking_->LookForFaces(l_img, r_img);
}
void Process::NewStereoFacesHandler(const std::vector<StereoFace>&) const {
  // TODO(pkyle): publish new stereo faces
}

}  // namespace re::face_track