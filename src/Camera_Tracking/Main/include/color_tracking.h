#pragma once

#include <opencv2/core.hpp>
#include <array>
#include <string>
#include <vector>

#include "config.h"
#include "config_writer.h"
#include "tracking_info.h"

std::string ballColorToString(BallColor color);

void updateBallColors(
    const cv::Mat& frame,
    std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info
);

void resetPocketedColorInventory();

void registerPocketedColor(BallColor color);

void createColorTrackbars();

void updateColorTrackbars();

void drawColorTuningStatus(cv::Mat& frame);

void showHSVMaskPreview(const cv::Mat& frame);

void updateColorFilterTrackbars();

void applyColorFilter(
    const cv::Mat& inputFrame,
    cv::Mat& colorFrame
);

// Current live values of the Nearest Color Tuning and Color Filter Tuning
// sliders (empty for windows not compiled in). Used by the "save tuning to
// config.h" keybinding.
std::vector<TunedConfigValue> getColorTunedValues();

// Click-to-teach color calibration: while enabled and a color slot (0..6,
// Yellow..Maroon) is selected, a click on the main "Ball Detection" window
// samples the HSV around the click point and writes it directly into that
// color's prototype - the same H/S/V values the Nearest Color Tuning sliders
// already edit, so it is immediately live and savable with the existing
// config-save keybinding. Disabled by default so a click during normal play
// never accidentally changes calibration.
void setColorCalibrationEnabled(bool enabled);
bool isColorCalibrationEnabled();
void selectColorCalibrationSlot(int index); // 0..6 = Yellow..Maroon, 7 = Black, 8 = White, -1 = none selected
int getColorCalibrationSlot();

// A click only needs to land near a tracked ball - not on any exact pixel of
// it - since the actual tracked ball's own center/radius is used to sample
// its whole visible disk (the same way real-time classification samples it),
// not a small fixed patch at the raw click point. Clicks that land near no
// tracked ball are ignored.
void processColorCalibrationClick(
    const cv::Mat& frame,
    const std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info
);

void drawColorCalibrationStatus(cv::Mat& frame); // On-screen status text while calibration mode is enabled
