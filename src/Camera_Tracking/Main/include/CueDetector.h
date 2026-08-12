#pragma once
#include <opencv2/core.hpp>
#include <deque>
#include <vector>

// Holds the tracked state of a single cue stick
struct CueState {
    bool detected = false;
    cv::Point2f p1;         // Rear marker centroid (Red/Green or Blue)
    cv::Point2f p2;         // Front marker centroid (Blue or Red/Green)
    cv::Point2f rearTape;   // Centroid of the rear tape (Red or Green)
    cv::Point2f blueTape;   // Centroid of the Blue tape
    cv::Point2f direction;  // Normalized aiming direction vector
    cv::Point2f cueTip;     // Calculated physical cue tip coordinates
    double angle = 0.0;     // Angle in degrees
};

// Holds both cue sticks' states
struct CombinedCueState {
    CueState redBlueCue;
    CueState greenBlueCue;
};

// Handles tracking the cue stick using HSV color markers
class CueDetector {
public:
    CueDetector();

    // Track cue sticks and draw visual overlays on frame.
    // ballExclusions: list of tracked ball positions as (cx, cy, radius) to mask out from color detection.
    CombinedCueState processFrame(cv::Mat& drawFrame, const cv::Mat& detectFrame,
                                  const std::vector<cv::Vec3f>& ballExclusions = {});

    // Toggle calibration sliders window
    void toggleCalibration(bool enable);
    bool isCalibrationEnabled() const { return calibrationEnabled; }

    // Swap p1/p2 assignment if the aim line is detected in reverse
    void toggleSwap();

    // Clear cached cue state after a global reset. Calibration values are kept.
    void resetTracking();

    int getTipOffset() const { return tipOffset; }

private:
    void setupCalibrationWindows();
    void readCalibrationTrackbars();

    // Red-Blue Cue EMA smoothing variables
    cv::Point2f redPrevP1;
    cv::Point2f redPrevP2;
    bool redHasPrev = false;
    int redConsecutiveLostFrames = 0;

    // Green-Blue Cue EMA smoothing variables
    cv::Point2f greenPrevP1;
    cv::Point2f greenPrevP2;
    bool greenHasPrev = false;
    int greenConsecutiveLostFrames = 0;

    const int maxLostFramesLimit = 4; // Frames to persist tracking when cue is blocked
    int smoothingPercent = 30; // 0-100% responsiveness (Higher = instant/no-lag, Lower = smoother)

    // Felt boundaries in percentages to crop out wood rails
    int feltLeft = 5;
    int feltRight = 5;
    int feltTop = 5;
    int feltBottom = 8;

    // Blue Marker (Neon Blue / Cyan) HSV Limits
    int blueLowH = 90, blueHighH = 130;
    int blueLowS = 99, blueHighS = 255;
    int blueLowV = 97, blueHighV = 255;

    // Red Marker HSV Limits (Hue wraps around: e.g. 159 to 6)
    int redLowH = 159, redHighH = 6;
    int redLowS = 108, redHighS = 255;
    int redLowV = 100, redHighV = 255;

    // Green Marker HSV Limits
    int greenLowH = 35, greenHighH = 93;
    int greenLowS = 97, greenHighS = 255;
    int greenLowV = 100, greenHighV = 255;

    // Physical distance in pixels from the front tape to the actual cue tip
    int tipOffset = 29;

    // Whether p1/p2 assignment is swapped (toggled via [S] key)
    bool swapAssignment = false;

    bool calibrationEnabled = false;
    bool windowsInitialized = false;
};
