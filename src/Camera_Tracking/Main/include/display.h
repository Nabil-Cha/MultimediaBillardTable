#pragma once

#include <opencv2/core.hpp>
#include <array>
#include <string>

#include "config.h"
#include "tracking_info.h"

std::string getBallLabel(const BallInfo& ball);

void drawRackTemplate(
    cv::Mat& frame,
    cv::Point front,
    cv::Point backCenter
);

double calculateFPS();

void drawFPS(cv::Mat& frame, double fps);

void drawTrackedBalls(
    cv::Mat& frame,
    const std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info
);

void drawTrackedCount(
    cv::Mat& frame,
    const std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int ballsInGame
);

void drawMotionStatus(
    cv::Mat& frame,
    bool trackingEnabled,
    bool pauseTracking,
    int checkedBalls,
    bool anyFrameChanged
);

#if DETECTION_MODE != 0
void drawYoloDebugOverlay(cv::Mat& frame);
#endif
