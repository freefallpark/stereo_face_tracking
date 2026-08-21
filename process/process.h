//
// Created by kyle on 6/11/26.
//

#ifndef STEREO_FACE_TRACKING_PROCESS_H
#define STEREO_FACE_TRACKING_PROCESS_H

#include <atomic>

#include <stereo_camera/ipc/client_base.h>

#include "face_tracking/face_tracking_interface.h"

namespace re::face_track {

class Process {
 public:
  enum class ReturnCode {
    kOk = 0,
    kInitFailure,
  };
  using ClientInjector = std::function<std::unique_ptr<stereo_camera::Client>(
      std::unique_ptr<stereo_camera::ClientCallbacks>)>;
  using StereoFaceTrackingInjector = std::function<std::unique_ptr<StereoFaceTrackingBase>(
      std::unique_ptr<StereoFaceTrackingCallbacks>)>;

  Process(const ClientInjector& client_injector,
          const StereoFaceTrackingInjector& face_tracking_injector);

  [[nodiscard]] ReturnCode Run(const std::atomic<bool>& g_quit) const;

 private:
  class ClientCallbackAdaptor : public stereo_camera::ClientCallbacks {
   public:
    explicit ClientCallbackAdaptor(Process& process);
    void OnNewStereoData(const stereo_camera::StereoData& stereo_data) override;

   private:
    Process& process_;
  };
  class StereoCallbackAdaptor : public StereoFaceTrackingCallbacks {
   public:
    explicit StereoCallbackAdaptor(Process& process);
    void OnNewStereoFaces(std::vector<StereoFace> faces) override;

   private:
    Process& process_;
  };

  void NewStereoDataHandler(const stereo_camera::StereoData& stere_data) const;
  void NewStereoFacesHandler(const std::vector<StereoFace>& faces) const ;


  const ClientInjector client_injector_;
  //TODO(pkyle): initialized the server before the face tracking
  std::unique_ptr<stereo_camera::Client> client_{nullptr};
  const StereoFaceTrackingInjector face_tracking_injector_;
  std::unique_ptr<StereoFaceTrackingBase> face_tracking_{nullptr};

};

}  // namespace re::face_track

#endif // STEREO_FACE_TRACKING_PROCESS_H
