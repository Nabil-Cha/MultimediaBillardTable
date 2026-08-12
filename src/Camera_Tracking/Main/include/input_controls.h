#pragma once

#include <opencv2/core.hpp>
#include <array>

#include "config.h"
#include "tracking_info.h"

bool handleInput(
    int key,
    bool& showTemplate,
    bool& pauseTracking,
    bool& trackingEnabled,
    bool& showPocketMarkers,
    int& ballsInGame,
    cv::Point& rackFront,
    cv::Point& rackBackCenter,
    std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info
);
// H toggles a lightweight help window and prints the runtime controls in the terminal.
bool handleHelpKey(int key);
void renderHelpWindowIfVisible();
void printControlsHelp();

