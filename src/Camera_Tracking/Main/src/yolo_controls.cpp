#include "yolo_controls.h"
#include "config.h"

#include <opencv2/highgui.hpp>
#include <opencv2/core.hpp>
#include <algorithm>
#include <mutex>

using namespace cv;
using namespace std;

static constexpr const char* YOLO_WINDOW = "YOLO Detection Controls";
static std::mutex gYoloControlsMutex;

static int gMaxBalls = YOLO_LIVE_MAX_BALLS;
static int gConfidencePercent = YOLO_LIVE_CONFIDENCE_PERCENT;
static int gBallRadius = YOLO_LIVE_BALL_RADIUS;
static int gMinDetectedRadius = YOLO_LIVE_MIN_DETECTED_RADIUS;
static int gMaxDetectedRadius = YOLO_LIVE_MAX_DETECTED_RADIUS;
static int gMergeDuplicates = YOLO_MERGE_DUPLICATES;
static int gMergeDistanceRadiusX10 = YOLO_LIVE_MERGE_DISTANCE_RADIUS_X10;
static int gAutoConfidence = YOLO_AUTO_ADJUST_CONFIDENCE;
static int gAutoConfidenceStart = YOLO_LIVE_AUTO_CONF_START_PERCENT;
static int gAutoConfidenceMin = YOLO_LIVE_AUTO_CONF_MIN_PERCENT;
static int gAutoConfidenceStep = YOLO_LIVE_AUTO_CONF_STEP_PERCENT;
static int gBoxRadiusFilter = YOLO_USE_BOX_RADIUS_FILTER;
static int gRunOnMotion = YOLO_RUN_ON_MOTION;
static int gRunWhenMissing = YOLO_RUN_WHEN_BALLS_MISSING;
static int gShowBoxes = DEFAULT_SHOW_YOLO_BOXES;
static int gShowConfidenceLabels = DISPLAY_YOLO_CONFIDENCE_LABELS;
static int gNmsPercent = YOLO_LIVE_NMS_PERCENT;
static int gLocalHoughConfirm = YOLO_LIVE_LOCAL_HOUGH_CONFIRM;
static int gAspectRatioPercent = YOLO_LIVE_ASPECT_RATIO_PERCENT;
static int gMotionThreshold = YOLO_LIVE_MOTION_THRESHOLD;
static int gCooldownFrames = YOLO_LIVE_COOLDOWN_FRAMES;
static int gTrackingDeadzonePx = TRACKING_POSITION_DEADZONE_PX;

static int clampInt(int value, int low, int high)
{
    return max(low, min(value, high));
}

void createYoloTrackbars()
{
#if DETECTION_MODE != 0 && YOLO_TUNING_WINDOW
    namedWindow(YOLO_WINDOW, WINDOW_NORMAL);
    resizeWindow(YOLO_WINDOW, YOLO_TUNING_WINDOW_WIDTH, YOLO_TUNING_WINDOW_HEIGHT);

    createTrackbar("MaxBalls", YOLO_WINDOW, nullptr, MAX_BALL_NUMBER);
    createTrackbar("Conf%", YOLO_WINDOW, nullptr, 100);
    createTrackbar("BallR", YOLO_WINDOW, nullptr, 120);
    createTrackbar("MinBoxR", YOLO_WINDOW, nullptr, 120);
    createTrackbar("MaxBoxR", YOLO_WINDOW, nullptr, 160);
    createTrackbar("BoxFilt", YOLO_WINDOW, nullptr, 1);
    createTrackbar("MergeON", YOLO_WINDOW, nullptr, 1);
    createTrackbar("MergeR x0.1", YOLO_WINDOW, nullptr, 50);
    createTrackbar("AutoConf", YOLO_WINDOW, nullptr, 1);
    createTrackbar("AutoStart", YOLO_WINDOW, nullptr, 100);
    createTrackbar("AutoMin", YOLO_WINDOW, nullptr, 100);
    createTrackbar("AutoStep", YOLO_WINDOW, nullptr, 50);
    createTrackbar("NMS%", YOLO_WINDOW, nullptr, 100);
    createTrackbar("LocalHough", YOLO_WINDOW, nullptr, 1);
    createTrackbar("Aspect%", YOLO_WINDOW, nullptr, 300);
    createTrackbar("MotionThr", YOLO_WINDOW, nullptr, 2000);
    createTrackbar("Cooldown", YOLO_WINDOW, nullptr, 30);
    createTrackbar("WigglePx", YOLO_WINDOW, nullptr, TRACKING_FAST_MOVE_DISTANCE_PX);
    createTrackbar("RunMotion", YOLO_WINDOW, nullptr, 1);
    createTrackbar("RunMissing", YOLO_WINDOW, nullptr, 1);
    createTrackbar("Boxes", YOLO_WINDOW, nullptr, 1);
    createTrackbar("ConfLbl", YOLO_WINDOW, nullptr, 1);

    setTrackbarPos("MaxBalls", YOLO_WINDOW, clampInt(gMaxBalls, 0, MAX_BALL_NUMBER));
    setTrackbarPos("Conf%", YOLO_WINDOW, clampInt(gConfidencePercent, 0, 100));
    setTrackbarPos("BallR", YOLO_WINDOW, clampInt(gBallRadius, 1, 120));
    setTrackbarPos("MinBoxR", YOLO_WINDOW, clampInt(gMinDetectedRadius, 0, 120));
    setTrackbarPos("MaxBoxR", YOLO_WINDOW, clampInt(gMaxDetectedRadius, 0, 160));
    setTrackbarPos("BoxFilt", YOLO_WINDOW, gBoxRadiusFilter ? 1 : 0);
    setTrackbarPos("MergeON", YOLO_WINDOW, gMergeDuplicates ? 1 : 0);
    setTrackbarPos("MergeR x0.1", YOLO_WINDOW, clampInt(gMergeDistanceRadiusX10, 0, 50));
    setTrackbarPos("AutoConf", YOLO_WINDOW, gAutoConfidence ? 1 : 0);
    setTrackbarPos("AutoStart", YOLO_WINDOW, clampInt(gAutoConfidenceStart, 0, 100));
    setTrackbarPos("AutoMin", YOLO_WINDOW, clampInt(gAutoConfidenceMin, 0, 100));
    setTrackbarPos("AutoStep", YOLO_WINDOW, clampInt(gAutoConfidenceStep, 1, 50));
    setTrackbarPos("NMS%", YOLO_WINDOW, clampInt(gNmsPercent, 0, 100));
    setTrackbarPos("LocalHough", YOLO_WINDOW, gLocalHoughConfirm ? 1 : 0);
    setTrackbarPos("Aspect%", YOLO_WINDOW, clampInt(gAspectRatioPercent, 100, 300));
    setTrackbarPos("MotionThr", YOLO_WINDOW, clampInt(gMotionThreshold, 0, 2000));
    setTrackbarPos("Cooldown", YOLO_WINDOW, clampInt(gCooldownFrames, 0, 30));
    setTrackbarPos("WigglePx", YOLO_WINDOW, clampInt(gTrackingDeadzonePx, 0, TRACKING_FAST_MOVE_DISTANCE_PX));
    setTrackbarPos("RunMotion", YOLO_WINDOW, gRunOnMotion ? 1 : 0);
    setTrackbarPos("RunMissing", YOLO_WINDOW, gRunWhenMissing ? 1 : 0);
    setTrackbarPos("Boxes", YOLO_WINDOW, gShowBoxes ? 1 : 0);
    setTrackbarPos("ConfLbl", YOLO_WINDOW, gShowConfidenceLabels ? 1 : 0);
#endif
}

void updateYoloTrackbars()
{
#if DETECTION_MODE != 0 && YOLO_TUNING_WINDOW
    if (getWindowProperty(YOLO_WINDOW, WND_PROP_VISIBLE) < 0)
        return;

    std::lock_guard<std::mutex> lock(gYoloControlsMutex);

    gMaxBalls = clampInt(getTrackbarPos("MaxBalls", YOLO_WINDOW), 0, MAX_BALL_NUMBER);
    gConfidencePercent = clampInt(getTrackbarPos("Conf%", YOLO_WINDOW), 0, 100);
    gBallRadius = max(1, getTrackbarPos("BallR", YOLO_WINDOW));
    gMinDetectedRadius = max(0, getTrackbarPos("MinBoxR", YOLO_WINDOW));
    gMaxDetectedRadius = max(gMinDetectedRadius, getTrackbarPos("MaxBoxR", YOLO_WINDOW));
    gBoxRadiusFilter = getTrackbarPos("BoxFilt", YOLO_WINDOW) ? 1 : 0;
    gMergeDuplicates = getTrackbarPos("MergeON", YOLO_WINDOW) ? 1 : 0;
    gMergeDistanceRadiusX10 = max(0, getTrackbarPos("MergeR x0.1", YOLO_WINDOW));
    gAutoConfidence = getTrackbarPos("AutoConf", YOLO_WINDOW) ? 1 : 0;
    gAutoConfidenceStart = clampInt(getTrackbarPos("AutoStart", YOLO_WINDOW), 0, 100);
    gAutoConfidenceMin = clampInt(getTrackbarPos("AutoMin", YOLO_WINDOW), 0, gAutoConfidenceStart);
    gAutoConfidenceStep = max(1, getTrackbarPos("AutoStep", YOLO_WINDOW));
    gNmsPercent = clampInt(getTrackbarPos("NMS%", YOLO_WINDOW), 0, 100);
    gLocalHoughConfirm = getTrackbarPos("LocalHough", YOLO_WINDOW) ? 1 : 0;
    gAspectRatioPercent = clampInt(getTrackbarPos("Aspect%", YOLO_WINDOW), 100, 300);
    gMotionThreshold = clampInt(getTrackbarPos("MotionThr", YOLO_WINDOW), 0, 2000);
    gCooldownFrames = clampInt(getTrackbarPos("Cooldown", YOLO_WINDOW), 0, 30);
    gTrackingDeadzonePx = clampInt(getTrackbarPos("WigglePx", YOLO_WINDOW), 0, TRACKING_FAST_MOVE_DISTANCE_PX);
    gRunOnMotion = getTrackbarPos("RunMotion", YOLO_WINDOW) ? 1 : 0;
    gRunWhenMissing = getTrackbarPos("RunMissing", YOLO_WINDOW) ? 1 : 0;
    gShowBoxes = getTrackbarPos("Boxes", YOLO_WINDOW) ? 1 : 0;
    gShowConfidenceLabels = getTrackbarPos("ConfLbl", YOLO_WINDOW) ? 1 : 0;

    setTrackbarPos("AutoMin", YOLO_WINDOW, gAutoConfidenceMin);
    setTrackbarPos("MaxBoxR", YOLO_WINDOW, gMaxDetectedRadius);
#endif
}

int getYoloMaxBalls() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return clampInt(gMaxBalls, 0, MAX_BALL_NUMBER); }
int getYoloConfidencePercent() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return clampInt(gConfidencePercent, 0, 100); }
int getYoloBallRadius() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return max(1, gBallRadius); }
int getYoloMinDetectedRadius() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return max(0, gMinDetectedRadius); }
int getYoloMaxDetectedRadius() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return max(max(0, gMinDetectedRadius), gMaxDetectedRadius); }
int getYoloMergeDistanceRadiusX10() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return max(0, gMergeDistanceRadiusX10); }
int getYoloMergeDistancePx()
{
    std::lock_guard<std::mutex> lock(gYoloControlsMutex);
    return cvRound((max(0, gMergeDistanceRadiusX10) / 10.0) * max(1, gBallRadius));
}
int getYoloAutoConfidenceStartPercent() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return clampInt(gAutoConfidenceStart, 0, 100); }
int getYoloAutoConfidenceMinPercent() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return clampInt(gAutoConfidenceMin, 0, clampInt(gAutoConfidenceStart, 0, 100)); }
int getYoloAutoConfidenceStepPercent() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return max(1, gAutoConfidenceStep); }
float getYoloNmsThreshold() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return clampInt(gNmsPercent, 0, 100) / 100.0f; }
int getYoloAspectRatioPercent() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return clampInt(gAspectRatioPercent, 100, 300); }
int getYoloMotionThreshold() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return clampInt(gMotionThreshold, 0, 2000); }
int getYoloCooldownFrames() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return clampInt(gCooldownFrames, 0, 30); }
int getYoloTrackingDeadzonePx() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return clampInt(gTrackingDeadzonePx, 0, TRACKING_FAST_MOVE_DISTANCE_PX); }

bool getYoloMergeDuplicatesEnabled() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return gMergeDuplicates != 0; }
bool getYoloAutoConfidenceEnabled() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return gAutoConfidence != 0; }
bool getYoloBoxRadiusFilterEnabled() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return gBoxRadiusFilter != 0; }
bool getYoloRunOnMotionEnabled() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return gRunOnMotion != 0; }
bool getYoloRunWhenBallsMissingEnabled() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return gRunWhenMissing != 0; }
bool getYoloLocalHoughConfirmEnabled() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return gLocalHoughConfirm != 0; }
bool isYoloBoxDebugVisible() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return gShowBoxes != 0; }
void setYoloBoxDebugVisible(bool value)
{
    int newValue = value ? 1 : 0;
    {
        std::lock_guard<std::mutex> lock(gYoloControlsMutex);
        gShowBoxes = newValue;
    }
#if DETECTION_MODE != 0 && YOLO_TUNING_WINDOW
    if (getWindowProperty(YOLO_WINDOW, WND_PROP_VISIBLE) >= 0)
        setTrackbarPos("Boxes", YOLO_WINDOW, newValue);
#endif
}

void toggleYoloBoxDebugVisible()
{
    setYoloBoxDebugVisible(!isYoloBoxDebugVisible());
}
bool getYoloConfidenceLabelsEnabled() { std::lock_guard<std::mutex> lock(gYoloControlsMutex); return gShowConfidenceLabels != 0; }

vector<TunedConfigValue> getYoloTunedValues()
{
    vector<TunedConfigValue> values;

#if DETECTION_MODE != 0 && YOLO_TUNING_WINDOW
    std::lock_guard<std::mutex> lock(gYoloControlsMutex);

    values.push_back({ "YOLO_LIVE_MAX_BALLS", to_string(gMaxBalls) });
    values.push_back({ "YOLO_LIVE_CONFIDENCE_PERCENT", to_string(gConfidencePercent) });
    values.push_back({ "YOLO_LIVE_BALL_RADIUS", to_string(gBallRadius) });
    values.push_back({ "YOLO_LIVE_MIN_DETECTED_RADIUS", to_string(gMinDetectedRadius) });
    values.push_back({ "YOLO_LIVE_MAX_DETECTED_RADIUS", to_string(gMaxDetectedRadius) });
    values.push_back({ "YOLO_USE_BOX_RADIUS_FILTER", to_string(gBoxRadiusFilter) });
    values.push_back({ "YOLO_MERGE_DUPLICATES", to_string(gMergeDuplicates) });
    values.push_back({ "YOLO_LIVE_MERGE_DISTANCE_RADIUS_X10", to_string(gMergeDistanceRadiusX10) });
    values.push_back({ "YOLO_AUTO_ADJUST_CONFIDENCE", to_string(gAutoConfidence) });
    values.push_back({ "YOLO_LIVE_AUTO_CONF_START_PERCENT", to_string(gAutoConfidenceStart) });
    values.push_back({ "YOLO_LIVE_AUTO_CONF_MIN_PERCENT", to_string(gAutoConfidenceMin) });
    values.push_back({ "YOLO_LIVE_AUTO_CONF_STEP_PERCENT", to_string(gAutoConfidenceStep) });
    values.push_back({ "YOLO_LIVE_NMS_PERCENT", to_string(gNmsPercent) });
    values.push_back({ "YOLO_LIVE_LOCAL_HOUGH_CONFIRM", to_string(gLocalHoughConfirm) });
    values.push_back({ "YOLO_LIVE_ASPECT_RATIO_PERCENT", to_string(gAspectRatioPercent) });
    values.push_back({ "YOLO_LIVE_MOTION_THRESHOLD", to_string(gMotionThreshold) });
    values.push_back({ "YOLO_LIVE_COOLDOWN_FRAMES", to_string(gCooldownFrames) });
    values.push_back({ "TRACKING_POSITION_DEADZONE_PX", to_string(gTrackingDeadzonePx) });
    values.push_back({ "YOLO_RUN_ON_MOTION", to_string(gRunOnMotion) });
    values.push_back({ "YOLO_RUN_WHEN_BALLS_MISSING", to_string(gRunWhenMissing) });
    values.push_back({ "DEFAULT_SHOW_YOLO_BOXES", to_string(gShowBoxes) });
    values.push_back({ "DISPLAY_YOLO_CONFIDENCE_LABELS", to_string(gShowConfidenceLabels) });
#endif

    return values;
}
