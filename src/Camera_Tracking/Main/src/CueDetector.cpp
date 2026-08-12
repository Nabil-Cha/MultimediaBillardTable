#include "CueDetector.h"
#include "config.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>
#include <algorithm>
#include <cmath>
#include <string>

CueDetector::CueDetector() {}

namespace {
int clampTrackbarValue(int value, int low, int high) {
    return std::max(low, std::min(value, high));
}

void createTrackbarNoValuePointer(const std::string& name,
                                  const std::string& window,
                                  int initialValue,
                                  int maxValue) {
    cv::createTrackbar(name, window, nullptr, maxValue);
    cv::setTrackbarPos(name, window, clampTrackbarValue(initialValue, 0, maxValue));
}
} // namespace

CombinedCueState CueDetector::processFrame(cv::Mat& drawFrame, const cv::Mat& detectFrame,
                                          const std::vector<cv::Vec3f>& ballExclusions) {
    CombinedCueState state;

    if (detectFrame.empty() || drawFrame.empty()) {
        return state;
    }

    if (calibrationEnabled && !windowsInitialized) {
        setupCalibrationWindows();
    }

    if (calibrationEnabled && windowsInitialized) {
        readCalibrationTrackbars();
    }

    // Fullscreen tracking boundaries for cue stick
    int minX = 0;
    int maxX = detectFrame.cols;
    int minY = 0;
    int maxY = detectFrame.rows;

    // Convert BGR frame to HSV
    cv::Mat hsv;
    cv::cvtColor(detectFrame, hsv, cv::COLOR_BGR2HSV);

    // Apply color masking for Blue markers
    cv::Mat blueMask;
    cv::inRange(hsv, cv::Scalar(blueLowH, blueLowS, blueLowV),
                     cv::Scalar(blueHighH, blueHighS, blueHighV), blueMask);

    // Apply color masking for Red markers (handling wrap-around Hue: e.g. redLowH = 170, redHighH = 17)
    cv::Mat redMask;
    if (redLowH <= redHighH) {
        cv::inRange(hsv, cv::Scalar(redLowH, redLowS, redLowV),
                         cv::Scalar(redHighH, redHighS, redHighV), redMask);
    } else {
        cv::Mat mask1, mask2;
        cv::inRange(hsv, cv::Scalar(0, redLowS, redLowV),
                         cv::Scalar(redHighH, redHighS, redHighV), mask1);
        cv::inRange(hsv, cv::Scalar(redLowH, redLowS, redLowV),
                         cv::Scalar(180, redHighS, redHighV), mask2);
        cv::bitwise_or(mask1, mask2, redMask);
    }

    // Apply color masking for Green markers
    cv::Mat greenMask;
    cv::inRange(hsv, cv::Scalar(greenLowH, greenLowS, greenLowV),
                     cv::Scalar(greenHighH, greenHighS, greenHighV), greenMask);

    // Create a crop mask representing the active tracking zone
    cv::Mat cropMask = cv::Mat::zeros(detectFrame.size(), CV_8UC1);
    cv::rectangle(cropMask, cv::Point(minX, minY), cv::Point(maxX, maxY), cv::Scalar(255), -1);

    // Keep masks only within the active tracking zone
    cv::bitwise_and(blueMask, cropMask, blueMask);
    cv::bitwise_and(redMask, cropMask, redMask);
    cv::bitwise_and(greenMask, cropMask, greenMask);

    // Erase tracked ball regions from all masks so pool balls never interfere with tape detection.
    const int ballMaskMargin = 10;
    for (const auto& ball : ballExclusions) {
        int cx = static_cast<int>(ball[0]);
        int cy = static_cast<int>(ball[1]);
        int r  = static_cast<int>(ball[2]) + ballMaskMargin;
        cv::circle(blueMask, cv::Point(cx, cy), r, cv::Scalar(0), -1);
        cv::circle(redMask,  cv::Point(cx, cy), r, cv::Scalar(0), -1);
        cv::circle(greenMask, cv::Point(cx, cy), r, cv::Scalar(0), -1);
    }

    // Clean up masks using morphology
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::morphologyEx(blueMask, blueMask, cv::MORPH_OPEN, kernel);
    cv::morphologyEx(blueMask, blueMask, cv::MORPH_CLOSE, kernel);
    cv::morphologyEx(redMask, redMask, cv::MORPH_OPEN, kernel);
    cv::morphologyEx(redMask, redMask, cv::MORPH_CLOSE, kernel);
    cv::morphologyEx(greenMask, greenMask, cv::MORPH_OPEN, kernel);
    cv::morphologyEx(greenMask, greenMask, cv::MORPH_CLOSE, kernel);

    // 1. Collect ALL valid Blue contour centroids
    std::vector<cv::Point2f> blueCandidates;
    std::vector<std::vector<cv::Point>> blueContours;
    cv::findContours(blueMask, blueContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    for (size_t i = 0; i < blueContours.size(); ++i) {
        double area = cv::contourArea(blueContours[i]);
        if (area > 15.0 && area < 1200.0) {
            double perimeter = cv::arcLength(blueContours[i], true);
            if (perimeter > 0.0) {
                double circularity = (4.0 * CV_PI * area) / (perimeter * perimeter);
                if (circularity > 0.82) continue; // Reject round pool balls
            }
            cv::Moments m = cv::moments(blueContours[i]);
            if (m.m00 != 0) {
                blueCandidates.push_back(cv::Point2f(
                    static_cast<float>(m.m10 / m.m00),
                    static_cast<float>(m.m01 / m.m00)));
            }
        }
    }

    // 2. Collect ALL valid Red contour centroids
    std::vector<cv::Point2f> redCandidates;
    std::vector<std::vector<cv::Point>> redContours;
    cv::findContours(redMask, redContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    for (size_t i = 0; i < redContours.size(); ++i) {
        double area = cv::contourArea(redContours[i]);
        if (area > 15.0 && area < 1200.0) {
            double perimeter = cv::arcLength(redContours[i], true);
            if (perimeter > 0.0) {
                double circularity = (4.0 * CV_PI * area) / (perimeter * perimeter);
                if (circularity > 0.82) continue; // Reject round pool balls
            }
            cv::Moments m = cv::moments(redContours[i]);
            if (m.m00 != 0) {
                redCandidates.push_back(cv::Point2f(
                    static_cast<float>(m.m10 / m.m00),
                    static_cast<float>(m.m01 / m.m00)));
            }
        }
    }

    // 3. Collect ALL valid Green contour centroids
    std::vector<cv::Point2f> greenCandidates;
    std::vector<std::vector<cv::Point>> greenContours;
    cv::findContours(greenMask, greenContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    for (size_t i = 0; i < greenContours.size(); ++i) {
        double area = cv::contourArea(greenContours[i]);
        if (area > 15.0 && area < 1200.0) {
            double perimeter = cv::arcLength(greenContours[i], true);
            if (perimeter > 0.0) {
                double circularity = (4.0 * CV_PI * area) / (perimeter * perimeter);
                if (circularity > 0.82) continue; // Reject round pool balls
            }
            cv::Moments m = cv::moments(greenContours[i]);
            if (m.m00 != 0) {
                greenCandidates.push_back(cv::Point2f(
                    static_cast<float>(m.m10 / m.m00),
                    static_cast<float>(m.m01 / m.m00)));
            }
        }
    }

    // 4. Pair matching for Red-Blue Cue
    cv::Point2f redRawP1(0, 0), redRawP2(0, 0);
    bool redFoundPair = false;
    if (!blueCandidates.empty() && !redCandidates.empty()) {
        double bestDist = 1e18;
        int bestBlueIdx = -1;
        int bestRedIdx = -1;
        for (size_t i = 0; i < blueCandidates.size(); ++i) {
            for (size_t j = 0; j < redCandidates.size(); ++j) {
                double dist = cv::norm(blueCandidates[i] - redCandidates[j]);
                if (dist >= 10.0 && dist <= 150.0 && dist < bestDist) {
                    bestDist = dist;
                    bestBlueIdx = static_cast<int>(i);
                    bestRedIdx = static_cast<int>(j);
                }
            }
        }
        if (bestBlueIdx != -1) {
            cv::Point2f blueBlob = blueCandidates[bestBlueIdx];
            cv::Point2f redBlob = redCandidates[bestRedIdx];
            if (!swapAssignment) {
                redRawP1 = redBlob;
                redRawP2 = blueBlob;
            } else {
                redRawP1 = blueBlob;
                redRawP2 = redBlob;
            }
            redFoundPair = true;
        }
    }

    // 5. Pair matching for Green-Blue Cue
    cv::Point2f greenRawP1(0, 0), greenRawP2(0, 0);
    bool greenFoundPair = false;
    if (!blueCandidates.empty() && !greenCandidates.empty()) {
        double bestDist = 1e18;
        int bestBlueIdx = -1;
        int bestGreenIdx = -1;
        for (size_t i = 0; i < blueCandidates.size(); ++i) {
            for (size_t j = 0; j < greenCandidates.size(); ++j) {
                double dist = cv::norm(blueCandidates[i] - greenCandidates[j]);
                if (dist >= 10.0 && dist <= 150.0 && dist < bestDist) {
                    bestDist = dist;
                    bestBlueIdx = static_cast<int>(i);
                    bestGreenIdx = static_cast<int>(j);
                }
            }
        }
        if (bestBlueIdx != -1) {
            cv::Point2f blueBlob = blueCandidates[bestBlueIdx];
            cv::Point2f greenBlob = greenCandidates[bestGreenIdx];
            if (!swapAssignment) {
                greenRawP1 = greenBlob;
                greenRawP2 = blueBlob;
            } else {
                greenRawP1 = blueBlob;
                greenRawP2 = greenBlob;
            }
            greenFoundPair = true;
        }
    }

    // Show calibration windows if enabled
    if (calibrationEnabled) {
        cv::imshow("Blue Mask", blueMask);
        cv::imshow("Red Mask", redMask);
        cv::imshow("Green Mask", greenMask);

        // Removed cyan tracking zone rectangle and text to eliminate cue borders
    } else {
        try {
            cv::destroyWindow("Blue Mask");
            cv::destroyWindow("Red Mask");
            cv::destroyWindow("Green Mask");
        } catch (...) {}
    }

    // 6. Track/Smooth Red-Blue Cue
    bool redTrackGood = false;
    if (redFoundPair) {
        redConsecutiveLostFrames = 0;
        redTrackGood = true;

        float alpha = smoothingPercent / 100.0f;
        alpha = std::max(0.01f, std::min(alpha, 1.0f));

        if (redHasPrev) {
            state.redBlueCue.p1 = alpha * redRawP1 + (1.0f - alpha) * redPrevP1;
            state.redBlueCue.p2 = alpha * redRawP2 + (1.0f - alpha) * redPrevP2;
        } else {
            state.redBlueCue.p1 = redRawP1;
            state.redBlueCue.p2 = redRawP2;
            redHasPrev = true;
        }

        redPrevP1 = state.redBlueCue.p1;
        redPrevP2 = state.redBlueCue.p2;
    } else {
        redConsecutiveLostFrames++;
        if (redConsecutiveLostFrames < maxLostFramesLimit && redHasPrev) {
            state.redBlueCue.p1 = redPrevP1;
            state.redBlueCue.p2 = redPrevP2;
            redTrackGood = true;
        } else {
            redHasPrev = false;
            redTrackGood = false;
        }
    }

    if (redTrackGood) {
        state.redBlueCue.detected = true;
        if (!swapAssignment) {
            state.redBlueCue.rearTape = state.redBlueCue.p1;
            state.redBlueCue.blueTape = state.redBlueCue.p2;
        } else {
            state.redBlueCue.rearTape = state.redBlueCue.p2;
            state.redBlueCue.blueTape = state.redBlueCue.p1;
        }

        cv::Point2f dirVec = state.redBlueCue.p2 - state.redBlueCue.p1;
        double smoothedLength = cv::norm(dirVec);
        if (smoothedLength > 0.0) {
            state.redBlueCue.direction = dirVec / smoothedLength;
        } else {
            state.redBlueCue.direction = cv::Point2f(1, 0);
        }

        state.redBlueCue.angle = std::atan2(state.redBlueCue.direction.y, state.redBlueCue.direction.x) * 180.0 / CV_PI;
        state.redBlueCue.cueTip = state.redBlueCue.p2 + state.redBlueCue.direction * static_cast<float>(tipOffset);

        // Draw solid green line between markers
        cv::line(drawFrame, state.redBlueCue.p1, state.redBlueCue.p2, cv::Scalar(0, 255, 0), 3, cv::LINE_AA);

        // Highlight Rear tape (p1) — Red dot
        cv::circle(drawFrame, state.redBlueCue.p1, 8, cv::Scalar(0, 0, 255), -1, cv::LINE_AA);
        cv::circle(drawFrame, state.redBlueCue.p1, 10, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);

        // Highlight Front tape (p2) — Blue dot
        cv::circle(drawFrame, state.redBlueCue.p2, 8, cv::Scalar(255, 0, 0), -1, cv::LINE_AA);
        cv::circle(drawFrame, state.redBlueCue.p2, 10, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);

        // Highlight physical cueTip (Orange circle)
        cv::circle(drawFrame, state.redBlueCue.cueTip, 6, cv::Scalar(0, 165, 255), -1, cv::LINE_AA);
        cv::circle(drawFrame, state.redBlueCue.cueTip, 8, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);

        // Draw aiming line (Red dashed line)
        float dashLength = 15.0f;
        float gapLength = 10.0f;
        float totalTrajectory = 800.0f;
        for (float i = 0.0f; i < totalTrajectory; i += (dashLength + gapLength)) {
            cv::Point2f startSegment = state.redBlueCue.cueTip + state.redBlueCue.direction * i;
            cv::Point2f endSegment = state.redBlueCue.cueTip + state.redBlueCue.direction * (i + dashLength);
            cv::line(drawFrame, startSegment, endSegment, cv::Scalar(0, 0, 255), 2, cv::LINE_AA);
        }
    }

    // 7. Track/Smooth Green-Blue Cue
    bool greenTrackGood = false;
    if (greenFoundPair) {
        greenConsecutiveLostFrames = 0;
        greenTrackGood = true;

        float alpha = smoothingPercent / 100.0f;
        alpha = std::max(0.01f, std::min(alpha, 1.0f));

        if (greenHasPrev) {
            state.greenBlueCue.p1 = alpha * greenRawP1 + (1.0f - alpha) * greenPrevP1;
            state.greenBlueCue.p2 = alpha * greenRawP2 + (1.0f - alpha) * greenPrevP2;
        } else {
            state.greenBlueCue.p1 = greenRawP1;
            state.greenBlueCue.p2 = greenRawP2;
            greenHasPrev = true;
        }

        greenPrevP1 = state.greenBlueCue.p1;
        greenPrevP2 = state.greenBlueCue.p2;
    } else {
        greenConsecutiveLostFrames++;
        if (greenConsecutiveLostFrames < maxLostFramesLimit && greenHasPrev) {
            state.greenBlueCue.p1 = greenPrevP1;
            state.greenBlueCue.p2 = greenPrevP2;
            greenTrackGood = true;
        } else {
            greenHasPrev = false;
            greenTrackGood = false;
        }
    }

    if (greenTrackGood) {
        state.greenBlueCue.detected = true;
        if (!swapAssignment) {
            state.greenBlueCue.rearTape = state.greenBlueCue.p1;
            state.greenBlueCue.blueTape = state.greenBlueCue.p2;
        } else {
            state.greenBlueCue.rearTape = state.greenBlueCue.p2;
            state.greenBlueCue.blueTape = state.greenBlueCue.p1;
        }

        cv::Point2f dirVec = state.greenBlueCue.p2 - state.greenBlueCue.p1;
        double smoothedLength = cv::norm(dirVec);
        if (smoothedLength > 0.0) {
            state.greenBlueCue.direction = dirVec / smoothedLength;
        } else {
            state.greenBlueCue.direction = cv::Point2f(1, 0);
        }

        state.greenBlueCue.angle = std::atan2(state.greenBlueCue.direction.y, state.greenBlueCue.direction.x) * 180.0 / CV_PI;
        state.greenBlueCue.cueTip = state.greenBlueCue.p2 + state.greenBlueCue.direction * static_cast<float>(tipOffset);

        // Draw solid green line between markers
        cv::line(drawFrame, state.greenBlueCue.p1, state.greenBlueCue.p2, cv::Scalar(0, 255, 0), 3, cv::LINE_AA);

        // Highlight Rear tape (p1) — Green dot
        cv::circle(drawFrame, state.greenBlueCue.p1, 8, cv::Scalar(0, 255, 0), -1, cv::LINE_AA);
        cv::circle(drawFrame, state.greenBlueCue.p1, 10, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);

        // Highlight Front tape (p2) — Blue dot
        cv::circle(drawFrame, state.greenBlueCue.p2, 8, cv::Scalar(255, 0, 0), -1, cv::LINE_AA);
        cv::circle(drawFrame, state.greenBlueCue.p2, 10, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);

        // Highlight physical cueTip (Orange circle)
        cv::circle(drawFrame, state.greenBlueCue.cueTip, 6, cv::Scalar(0, 165, 255), -1, cv::LINE_AA);
        cv::circle(drawFrame, state.greenBlueCue.cueTip, 8, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);

        // Draw aiming line (Green dashed line)
        float dashLength = 15.0f;
        float gapLength = 10.0f;
        float totalTrajectory = 800.0f;
        for (float i = 0.0f; i < totalTrajectory; i += (dashLength + gapLength)) {
            cv::Point2f startSegment = state.greenBlueCue.cueTip + state.greenBlueCue.direction * i;
            cv::Point2f endSegment = state.greenBlueCue.cueTip + state.greenBlueCue.direction * (i + dashLength);
            cv::line(drawFrame, startSegment, endSegment, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
        }
    }

    // Removed duplicate HUD text drawing from CueDetector to prevent overlap

    return state;
}

void CueDetector::toggleCalibration(bool enable) {
    calibrationEnabled = enable;
    if (!enable && windowsInitialized) {
        try {
            cv::destroyWindow("1. Table & Cue Setup");
            cv::destroyWindow("2. Blue Marker Tuning");
            cv::destroyWindow("3. Red Marker Tuning");
            cv::destroyWindow("4. Green Marker Tuning");
            cv::destroyWindow("Blue Mask");
            cv::destroyWindow("Red Mask");
            cv::destroyWindow("Green Mask");
        } catch (...) {}
        windowsInitialized = false;
    }
}

void CueDetector::setupCalibrationWindows() {
    cv::namedWindow("1. Table & Cue Setup", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("2. Blue Marker Tuning", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("3. Red Marker Tuning", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("4. Green Marker Tuning", cv::WINDOW_AUTOSIZE);

    // Trackbars for crop margins, physical tip offset & responsiveness.
    // Use nullptr + explicit set/get to avoid OpenCV's deprecated unsafe value-pointer path.
    createTrackbarNoValuePointer("Felt Left %",      "1. Table & Cue Setup", feltLeft,          45);
    createTrackbarNoValuePointer("Felt Right %",     "1. Table & Cue Setup", feltRight,         45);
    createTrackbarNoValuePointer("Felt Top %",       "1. Table & Cue Setup", feltTop,           45);
    createTrackbarNoValuePointer("Felt Bottom %",    "1. Table & Cue Setup", feltBottom,        45);
    createTrackbarNoValuePointer("Tip Offset",       "1. Table & Cue Setup", tipOffset,        300);
    createTrackbarNoValuePointer("Responsiveness %", "1. Table & Cue Setup", smoothingPercent, 100);

    // Trackbars for Blue HSV Tuning
    createTrackbarNoValuePointer("Low Hue",         "2. Blue Marker Tuning", blueLowH,  180);
    createTrackbarNoValuePointer("High Hue",        "2. Blue Marker Tuning", blueHighH, 180);
    createTrackbarNoValuePointer("Low Saturation",  "2. Blue Marker Tuning", blueLowS,  255);
    createTrackbarNoValuePointer("High Saturation", "2. Blue Marker Tuning", blueHighS, 255);
    createTrackbarNoValuePointer("Low Value",       "2. Blue Marker Tuning", blueLowV,  255);
    createTrackbarNoValuePointer("High Value",      "2. Blue Marker Tuning", blueHighV, 255);

    // Trackbars for Red HSV Tuning
    createTrackbarNoValuePointer("Low Hue",         "3. Red Marker Tuning", redLowH,  180);
    createTrackbarNoValuePointer("High Hue",        "3. Red Marker Tuning", redHighH, 180);
    createTrackbarNoValuePointer("Low Saturation",  "3. Red Marker Tuning", redLowS,  255);
    createTrackbarNoValuePointer("High Saturation", "3. Red Marker Tuning", redHighS, 255);
    createTrackbarNoValuePointer("Low Value",       "3. Red Marker Tuning", redLowV,  255);
    createTrackbarNoValuePointer("High Value",      "3. Red Marker Tuning", redHighV, 255);

    // Trackbars for Green HSV Tuning
    createTrackbarNoValuePointer("Low Hue",         "4. Green Marker Tuning", greenLowH,  180);
    createTrackbarNoValuePointer("High Hue",        "4. Green Marker Tuning", greenHighH, 180);
    createTrackbarNoValuePointer("Low Saturation",  "4. Green Marker Tuning", greenLowS,  255);
    createTrackbarNoValuePointer("High Saturation", "4. Green Marker Tuning", greenHighS, 255);
    createTrackbarNoValuePointer("Low Value",       "4. Green Marker Tuning", greenLowV,  255);
    createTrackbarNoValuePointer("High Value",      "4. Green Marker Tuning", greenHighV, 255);

    windowsInitialized = true;
}

void CueDetector::readCalibrationTrackbars() {
    feltLeft = clampTrackbarValue(cv::getTrackbarPos("Felt Left %", "1. Table & Cue Setup"), 0, 45);
    feltRight = clampTrackbarValue(cv::getTrackbarPos("Felt Right %", "1. Table & Cue Setup"), 0, 45);
    feltTop = clampTrackbarValue(cv::getTrackbarPos("Felt Top %", "1. Table & Cue Setup"), 0, 45);
    feltBottom = clampTrackbarValue(cv::getTrackbarPos("Felt Bottom %", "1. Table & Cue Setup"), 0, 45);
    tipOffset = clampTrackbarValue(cv::getTrackbarPos("Tip Offset", "1. Table & Cue Setup"), 0, 300);
    smoothingPercent = clampTrackbarValue(cv::getTrackbarPos("Responsiveness %", "1. Table & Cue Setup"), 0, 100);

    blueLowH = clampTrackbarValue(cv::getTrackbarPos("Low Hue", "2. Blue Marker Tuning"), 0, 180);
    blueHighH = clampTrackbarValue(cv::getTrackbarPos("High Hue", "2. Blue Marker Tuning"), 0, 180);
    blueLowS = clampTrackbarValue(cv::getTrackbarPos("Low Saturation", "2. Blue Marker Tuning"), 0, 255);
    blueHighS = clampTrackbarValue(cv::getTrackbarPos("High Saturation", "2. Blue Marker Tuning"), 0, 255);
    blueLowV = clampTrackbarValue(cv::getTrackbarPos("Low Value", "2. Blue Marker Tuning"), 0, 255);
    blueHighV = clampTrackbarValue(cv::getTrackbarPos("High Value", "2. Blue Marker Tuning"), 0, 255);

    redLowH = clampTrackbarValue(cv::getTrackbarPos("Low Hue", "3. Red Marker Tuning"), 0, 180);
    redHighH = clampTrackbarValue(cv::getTrackbarPos("High Hue", "3. Red Marker Tuning"), 0, 180);
    redLowS = clampTrackbarValue(cv::getTrackbarPos("Low Saturation", "3. Red Marker Tuning"), 0, 255);
    redHighS = clampTrackbarValue(cv::getTrackbarPos("High Saturation", "3. Red Marker Tuning"), 0, 255);
    redLowV = clampTrackbarValue(cv::getTrackbarPos("Low Value", "3. Red Marker Tuning"), 0, 255);
    redHighV = clampTrackbarValue(cv::getTrackbarPos("High Value", "3. Red Marker Tuning"), 0, 255);

    greenLowH = clampTrackbarValue(cv::getTrackbarPos("Low Hue", "4. Green Marker Tuning"), 0, 180);
    greenHighH = clampTrackbarValue(cv::getTrackbarPos("High Hue", "4. Green Marker Tuning"), 0, 180);
    greenLowS = clampTrackbarValue(cv::getTrackbarPos("Low Saturation", "4. Green Marker Tuning"), 0, 255);
    greenHighS = clampTrackbarValue(cv::getTrackbarPos("High Saturation", "4. Green Marker Tuning"), 0, 255);
    greenLowV = clampTrackbarValue(cv::getTrackbarPos("Low Value", "4. Green Marker Tuning"), 0, 255);
    greenHighV = clampTrackbarValue(cv::getTrackbarPos("High Value", "4. Green Marker Tuning"), 0, 255);
}

void CueDetector::resetTracking() {
    redHasPrev = false;
    redConsecutiveLostFrames = 0;
    redPrevP1 = cv::Point2f();
    redPrevP2 = cv::Point2f();

    greenHasPrev = false;
    greenConsecutiveLostFrames = 0;
    greenPrevP1 = cv::Point2f();
    greenPrevP2 = cv::Point2f();
}

void CueDetector::toggleSwap() {
    swapAssignment = !swapAssignment;
    if (redHasPrev) {
        std::swap(redPrevP1, redPrevP2);
    }
    if (greenHasPrev) {
        std::swap(greenPrevP1, greenPrevP2);
    }
}
