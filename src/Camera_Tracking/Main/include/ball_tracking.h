#pragma once

#include <opencv2/core.hpp>
#include <array>
#include <vector>

#include "config.h"
#include "config_writer.h"
#include "tracking_info.h"

bool frameChanged(
    const cv::Mat& prev,
    const cv::Mat& current,
    cv::Point center,
    int radius,
    int threshold_int = 200
);

void updateTrackedBalls(
    const cv::Mat& prevFrame,
    const cv::Mat& trackingFrame,
    std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int threshold,
    int& checkedBalls,
    bool& anyFrameChanged
);

int countTracked(const std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info);
bool hasOcclusionPendingBalls(const std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info);

void resetTracked(std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info);

void updateBetweenDetections(
    std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info
);

bool isInsideTrackedBall(
    const std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    cv::Point center
);

void fillRack(
    std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    cv::Point front,
    cv::Point backCenter
);

void invalidatePendingYoloDetections();
void requestYoloDetectionNow();

void createOcclusionTrackbars();
void updateOcclusionTrackbars();
void showOcclusionMaskPreview(
    const cv::Mat& frame,
    const std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info
);
bool isOcclusionProtectionEnabled();
void initializeOcclusionNoiseBackground(const cv::Mat& detectorFrame);
void handleOcclusionCalibrationKey(int key, const cv::Mat& detectorFrame);

// Current live values of the Occlusion Controls sliders (empty if not
// compiled in). Used by the "save tuning to config.h" keybinding.
std::vector<TunedConfigValue> getOcclusionTunedValues();

bool detectBalls(
    const cv::Mat& trackingFrame,
    std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int ballsInGame,
    int minDist,
    int edge,
    int accum,
    int minRadius,
    int maxRadius,
    int beta,
    int alpha,
    int motionThreshold,
    cv::Mat* detectorInfoFrame = nullptr
);
