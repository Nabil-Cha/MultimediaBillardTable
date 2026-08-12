#pragma once

#include "config.h"
#include "tracking_info.h"

#include <opencv2/core.hpp>
#include <string>
#include <vector>

struct YoloDetection
{
    cv::Point center;
    cv::Rect box;
    float confidence = 0.0f;
    bool rejected = false;
    std::string rejectReason;
};

#if DETECTION_MODE != 0 && HAVE_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#include <memory>

class YoloDetector
{
public:
    YoloDetector();

    bool load(const std::string& modelPath);

    std::vector<YoloDetection> detect(
        const cv::Mat& frame,
        float confThreshold
    );

    double lastInferenceMs() const { return lastInferenceMs_; }
    bool usingCuda() const { return usingCuda_; }
    bool loaded() const { return session_ != nullptr; }

private:
    Ort::Env env_;
    Ort::SessionOptions sessionOptions_;
    Ort::MemoryInfo memoryInfo_;
    std::unique_ptr<Ort::Session> session_;

    std::vector<std::string> inputNameStorage_;
    std::vector<std::string> outputNameStorage_;
    std::vector<const char*> inputNames_;
    std::vector<const char*> outputNames_;

    double lastInferenceMs_ = 0.0;
    bool usingCuda_ = false;

    bool createSession(const std::string& modelPath, bool requestCuda);
    void cacheInputOutputNames();
};
#else
class YoloDetector
{
public:
    bool load(const std::string&) { return false; }
    std::vector<YoloDetection> detect(const cv::Mat&, float) { return {}; }
    double lastInferenceMs() const { return 0.0; }
    bool usingCuda() const { return false; }
    bool loaded() const { return false; }
};
#endif

std::vector<cv::Point> getYoloTablePolygon();
bool isYoloBoxDebugVisible();
void toggleYoloBoxDebugVisible();
std::vector<YoloDetection> getLastYoloAcceptedDetections();
std::vector<YoloDetection> getLastYoloRejectedDetections();
double getLastYoloInferenceMs();
bool getLastYoloUsingCuda();
int getLastYoloConfidencePercent();
void setLastYoloConfidencePercent(int confidencePercent);
std::string getLastYoloRunReason();
std::vector<YoloDetection> mergeYoloDetections(const std::vector<YoloDetection>& input, int mergeDistancePx);
