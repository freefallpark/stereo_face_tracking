//
// Created by kyle on 6/25/26.
//

#include "inspire_face_tracker.h"

#include <chrono>
#include <utility>
#include <vector>

#include <herror.h>
#include <inspireface.h>
#include <opencv2/highgui/highgui.hpp>

namespace {
constexpr std::string_view kPackPath = "/home/kyle/custom_libs/inspire_face/test_res/pack/Pikachu";
constexpr HOption kOptions = HF_ENABLE_FACE_RECOGNITION | HF_ENABLE_QUALITY;
constexpr HFDetectMode kDetectMode = HF_DETECT_MODE_ALWAYS_DETECT;
constexpr HInt32 kMaxFacesDetected = 10;
constexpr HInt32 kDetectPixelLevel = 160;

// RAII wrapper around an HFImageStream built directly from a cv::Mat.
//
// InspireFace's HFImageStream does NOT copy the pixel buffer -- it references the Mat's
// data, so the Mat must outlive the stream. We hold our own (continuous) copy of the Mat
// here to guarantee that, and to satisfy InspireFace's assumption of tightly-packed rows
// (HFImageData has no stride field).
class ScopedImageStream {
 public:
  explicit ScopedImageStream(const cv::Mat& mat) {
    // A cropped ROI (e.g. mat(rect)) is not row-contiguous; clone only when needed.
    mat_ = mat.isContinuous() ? mat : mat.clone();

    HFImageData data{};
    data.data = mat_.data;
    data.width = mat_.cols;
    data.height = mat_.rows;
    data.format = HF_STREAM_BGR;  // cv::Mat from imread / VideoCapture is BGR.
    data.rotation = HF_CAMERA_ROTATION_0;
    result_ = HFCreateImageStream(&data, &stream_);
  }

  ~ScopedImageStream() {
    if (stream_ != nullptr) {
      HFReleaseImageStream(stream_);
    }
  }

  ScopedImageStream(const ScopedImageStream&) = delete;
  ScopedImageStream& operator=(const ScopedImageStream&) = delete;

  [[nodiscard]] bool ok() const { return result_ == HSUCCEED && stream_ != nullptr; }
  [[nodiscard]] HFImageStream get() const { return stream_; }

 private:
  cv::Mat mat_;  // Owns the buffer the stream references.
  HFImageStream stream_{nullptr};
  HResult result_{HSUCCEED};
};

// RAII wrapper around a recognition feature buffer allocated by HFCreateFaceFeature.
class ScopedFaceFeature {
 public:
  ScopedFaceFeature() { result_ = HFCreateFaceFeature(&feature_); }

  ~ScopedFaceFeature() {
    if (feature_.data != nullptr) {
      HFReleaseFaceFeature(&feature_);
    }
  }

  ScopedFaceFeature(ScopedFaceFeature&& other) noexcept
      : feature_(other.feature_), result_(other.result_) {
    other.feature_ = HFFaceFeature{};
  }
  ScopedFaceFeature& operator=(ScopedFaceFeature&&) = delete;
  ScopedFaceFeature(const ScopedFaceFeature&) = delete;
  ScopedFaceFeature& operator=(const ScopedFaceFeature&) = delete;

  [[nodiscard]] bool ok() const { return result_ == HSUCCEED && feature_.data != nullptr; }
  [[nodiscard]] HFFaceFeature get() const { return feature_; }

 private:
  HFFaceFeature feature_{};
  HResult result_{HSUCCEED};
};

// Extract a recognition feature for every detected face. Returns one feature per face,
// index-aligned with `faces`. Returns an empty vector on any extraction failure.
std::vector<ScopedFaceFeature> ExtractFeatures(
    HFSession session, HFImageStream stream, const HFMultipleFaceData& faces) {
  std::vector<ScopedFaceFeature> features;
  features.reserve(faces.detectedNum);
  for (HInt32 i = 0; i < faces.detectedNum; ++i) {
    ScopedFaceFeature feature;
    if (!feature.ok()) {
      HFLogPrint(HF_LOG_ERROR, "Create Face Feature Error");
      return {};
    }
    const HResult ret = HFFaceFeatureExtractTo(session, stream, faces.tokens[i], feature.get());
    if (ret != HSUCCEED) {
      HFLogPrint(HF_LOG_ERROR, "Extract Features Error: %d", ret);
      return {};
    }
    features.push_back(std::move(feature));
  }
  return features;
}
}  // namespace

namespace re::face_track {

StereoFaceTrackingBase::ReturnCode InspireFaceTracker::StartImpl() {
  HResult result = HFLaunchInspireFace(kPackPath.data());
  if (result != HSUCCEED) {
    HFLogPrint(HF_LOG_ERROR, "Load Resource Error: %d", result);
    return ReturnCode::kFailed;
  }
  face_launch_succeeded = true;

  result = HFCreateInspireFaceSessionOptional(
      kOptions, kDetectMode, kMaxFacesDetected, kDetectPixelLevel, -1, &session_);
  if (result != HSUCCEED || session_ == nullptr) {
    HFLogPrint(HF_LOG_ERROR, "Create Session Error: %d", result);
    return ReturnCode::kFailed;
  }

  result = HFGetRecommendedCosineThreshold(&recommended_cosine_threshold_);
  if (result != HSUCCEED) {
    HFLogPrint(HF_LOG_ERROR, "Recommended Threshold Error: %d", result);
    return ReturnCode::kFailed;
  }

  return ReturnCode::kOk;
}

StereoFaceTrackingBase::ReturnCode InspireFaceTracker::LookForFacesImpl(
    cv::Mat l_img, cv::Mat r_img) {
  using Clock = std::chrono::steady_clock;
  const auto t_start = Clock::now();

  // Build image streams straight from the cv::Mats (no file / bitmap round-trip).
  const ScopedImageStream l_stream(l_img);
  const ScopedImageStream r_stream(r_img);
  if (!l_stream.ok() || !r_stream.ok()) {
    HFLogPrint(HF_LOG_ERROR, "Create Image Stream Error");
    return ReturnCode::kFailed;
  }

  // 1. Detect faces in both images.
  HFMultipleFaceData l_faces = {0};
  HFMultipleFaceData r_faces = {0};

  // TODO(pkyle): getting a SIGSEGV fault when executing HFExecuteFaceTrack?
  if (HFExecuteFaceTrack(session_, l_stream.get(), &l_faces) != HSUCCEED ||
      HFExecuteFaceTrack(session_, r_stream.get(), &r_faces) != HSUCCEED) {
    HFLogPrint(HF_LOG_ERROR, "Execute FaceTrack Error");
    return ReturnCode::kFailed;
  }
  const auto t_detect = Clock::now();

  // 2. Extract a recognition feature for every detected face on each side.
  const std::vector<ScopedFaceFeature> l_features =
      ExtractFeatures(session_, l_stream.get(), l_faces);
  const std::vector<ScopedFaceFeature> r_features =
      ExtractFeatures(session_, r_stream.get(), r_faces);
  if (l_features.size() != static_cast<size_t>(l_faces.detectedNum) ||
      r_features.size() != static_cast<size_t>(r_faces.detectedNum)) {
    return ReturnCode::kFailed;  // ExtractFeatures already logged the cause.
  }
  const auto t_extract = Clock::now();

  // // 3. Greedily correlate left<->right faces by recognition similarity.
  // //    NOTE: this is a placeholder. Recognition features distinguish *different people*,
  // //    not the *same face across two stereo views* -- for a stereo rig the robust, cheap
  // //    approach is geometric (epipolar row + disparity on the bounding boxes). This exists
  // //    only to confirm the find/extract/compare round-trip works end to end.
  // std::vector<StereoFace> stereo_faces;
  // std::vector<bool> r_matched(r_features.size(), false);
  // for (const auto & l_feature : l_features) {
  //   HFloat best_similarity = recommended_cosine_threshold_;
  //   int best_ri = -1;
  //   for (size_t ri = 0; ri < r_features.size(); ++ri) {
  //     if (r_matched[ri]) {
  //       continue;
  //     }
  //     HFloat similarity = 0.0F;
  //     const HResult ret =
  //         HFFaceComparison(l_feature.get(), r_features[ri].get(), &similarity);
  //     if (ret != HSUCCEED) {
  //       HFLogPrint(HF_LOG_ERROR, "Comparison Error: %d", ret);
  //       return ReturnCode::kFailed;
  //     }
  //     if (similarity >= best_similarity) {
  //       best_similarity = similarity;
  //       best_ri = static_cast<int>(ri);
  //     }
  //   }
  //   if (best_ri >= 0) {
  //     r_matched[best_ri] = true;
  //     stereo_faces.push_back(StereoFace{static_cast<uint64_t>(stereo_faces.size())});
  //   }
  // }
  // const auto t_end = Clock::now();
  //
  // // Timing instrumentation -- lets you answer the 30 FPS (~33 ms/frame) question on your
  // // own hardware instead of guessing. Detection + extraction dominate the cost.
  // const auto ms = [](auto a, auto b) {
  //   return std::chrono::duration_cast<std::chrono::microseconds>(b - a).count() / 1000.0;
  // };
  // HFLogPrint(HF_LOG_INFO,
  //            "LookForFaces: L=%d R=%d matched=%zu | detect=%.2fms extract=%.2fms "
  //            "compare=%.2fms total=%.2fms",
  //            l_faces.detectedNum, r_faces.detectedNum, stereo_faces.size(),
  //            ms(t_start, t_detect), ms(t_detect, t_extract), ms(t_extract, t_end),
  //            ms(t_start, t_end));
  //
  // // Ignoring return because it only indicates false if callbacks are not registered, additionally
  // // at time of writing it logs a warning.
  // (void)TriggerOnNewStereoFaces(std::move(stereo_faces));
  return ReturnCode::kOk;
}

void InspireFaceTracker::StopImpl() {
  if (session_ != nullptr) {
    auto ret = HFReleaseInspireFaceSession(session_);
    if (ret != HSUCCEED) {
      HFLogPrint(HF_LOG_ERROR, "Release Session Error: %d", ret);
    }
  }
  if (face_launch_succeeded) {
    HFTerminateInspireFace();
  }
}
}  // namespace re::face_track