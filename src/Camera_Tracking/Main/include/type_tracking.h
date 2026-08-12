#pragma once

#include <opencv2/core.hpp>
#include <array>
#include <string>
#include <vector>

#include "config.h"
#include "config_writer.h"
#include "tracking_info.h"

std::string ballTypeToString(BallType type);

void updateBallTypes(
    const cv::Mat& frame,
    std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    bool whiteDetectionPaused
);

void resolveWhiteBallByType(
    std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info
);

void createTypeTrackbars();

void updateTypeTrackbars();

void drawTypeTuningStatus(cv::Mat& frame);

void showTypeMaskPreview(const cv::Mat& frame);

// Current live values of the Type Tuning sliders (empty if not compiled in).
// Used by the "save tuning to config.h" keybinding.
std::vector<TunedConfigValue> getTypeTunedValues();

// Sets the BGR brightness floor a pixel must clear on all three channels to
// count as "white" (cue ball / stripe detection). Used by click-to-teach
// color calibration to derive this threshold from a sampled cue-ball patch
// instead of manual slider tuning.
void setWhiteBrightnessThreshold(int value);
