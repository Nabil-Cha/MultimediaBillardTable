#include "ball_tracking.h"
#include "yolo_detector.h"
#include "table_mask.h"
#include "yolo_controls.h"
#include "pocket_detection.h"
#include "window_loadout.h"

#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <limits>
#include <future>
#include <chrono>
#include <atomic>

using namespace cv;
using namespace std;

bool frameChanged(
    const Mat& prev,
    const Mat& current,
    Point center,
    int radius,
    int threshold_int
)
{
    double threshold = static_cast<double>(threshold_int) / 100.0;

    if (prev.empty() || current.empty())
        return true;

#if USE_ROI_FRAME_CHANGE
    int x = max(0, center.x - radius);
    int y = max(0, center.y - radius);
    int w = min(current.cols - x, radius * 2);
    int h = min(current.rows - y, radius * 2);

    if (w <= 0 || h <= 0)
        return true;

    Rect roiRect(x, y, w, h);

    Mat prevROI = prev(roiRect);
    Mat currentROI = current(roiRect);

    Mat diff;
    absdiff(prevROI, currentROI, diff);

    Mat mask = Mat::zeros(h, w, CV_8UC1);

    Point localCenter(
        center.x - x,
        center.y - y
    );

    circle(mask, localCenter, radius, Scalar(255), -1);

    Mat maskedDiff;
    bitwise_and(diff, diff, maskedDiff, mask);

    Scalar sumDiff = sum(maskedDiff);
    double totalDiff = sumDiff[0] + sumDiff[1] + sumDiff[2];

    double circleArea = countNonZero(mask);

    if (circleArea <= 0.0)
        return true;

    double avgDiff = totalDiff / (circleArea * current.channels());

    return avgDiff > threshold;
#else
    Mat diff;
    absdiff(prev, current, diff);

    Mat mask = Mat::zeros(current.size(), CV_8UC1);
    circle(mask, center, radius, Scalar(255), -1);

    Mat maskedDiff;
    bitwise_and(diff, diff, maskedDiff, mask);

    Scalar sumDiff = sum(maskedDiff);
    double totalDiff = sumDiff[0] + sumDiff[1] + sumDiff[2];

    double circleArea = countNonZero(mask);
    double avgDiff = totalDiff / (circleArea * current.channels());

    return avgDiff > threshold;
#endif
}

void updateTrackedBalls(
    const Mat& prevFrame,
    const Mat& trackingFrame,
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int threshold,
    int& checkedBalls,
    bool& anyFrameChanged
)
{
    if (prevFrame.empty())
        return;

    for (BallInfo& ball : Ball_info)
    {
        if (!ball.tracked)
            continue;

        checkedBalls++;

        bool changed = frameChanged(
            prevFrame,
            trackingFrame,
#if USE_DOWNSCALED_HOUGH && DETECTION_MODE == 0
            Point(cvRound(ball.x * HOUGH_DOWNSCALE), cvRound(ball.y * HOUGH_DOWNSCALE)),
            cvRound(ball.r * HOUGH_DOWNSCALE),
#else
            Point(ball.x, ball.y),
            ball.r,
#endif
            threshold
        );

        ball.roiChanged = changed;

        if (changed)
        {
            anyFrameChanged = true;

#if ENHANCED_VISUALS
            ball.locked = false;
#endif
        }
        else
        {
#if ENHANCED_VISUALS
#if TRACKING_FLASH_UNCONFIRMED_BALLS
            ball.locked = ball.seenFrames >= TRACKING_CONFIRM_FRAMES;
#else
            ball.locked = true;
#endif
#endif
        }
    }
}

int countTracked(const array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
    return static_cast<int>(count_if(Ball_info.begin(), Ball_info.end(),
        [](const BallInfo& ball)
        {
#if OCCLUSION_PROTECTION
            // Covered/orange balls are preserved on screen, but they are not
            // currently detected balls. Do not let them satisfy the internal
            // max/missing count; YOLO should still search for them after the
            // mask clears.
            return ball.tracked && !ball.occlusionHeld;
#else
            return ball.tracked;
#endif
        }));
}

bool hasOcclusionPendingBalls(const array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
#if OCCLUSION_PROTECTION
    if (!isOcclusionProtectionEnabled())
        return false;

    return any_of(Ball_info.begin(), Ball_info.end(),
        [](const BallInfo& ball)
        {
            return ball.tracked && ball.occlusionHeld;
        });
#else
    (void)Ball_info;
    return false;
#endif
}

void resetTracked(array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
    for (BallInfo& ball : Ball_info)
    {
        ball.x = 0;
        ball.y = 0;
        ball.r = 0;
        ball.prevX = 0;
        ball.prevY = 0;
        ball.hasPreviousPosition = false;
        ball.lastDetectionX = 0;
        ball.lastDetectionY = 0;
        ball.hasDetectionPosition = false;
        ball.velocityX = 0.0f;
        ball.velocityY = 0.0f;
        ball.framesSinceDetection = 0;
        ball.predictionFrames = 0;
        ball.seenFrames = 0;
        ball.lostFrames = 0;
        ball.pendingCenterX = 0;
        ball.pendingCenterY = 0;
        ball.pendingCenterFrames = 0;
        ball.yoloConfidence = 0.0f;
        ball.roiChanged = true;
        ball.roiChangedSinceLastDetection = true;
        ball.occlusionHeld = false;
        ball.occlusionFrames = 0;
        ball.occlusionRecoveryFrames = 0;
        ball.occlusionRecoveryStartSec = -1.0;
        ball.tracked = false;
        ball.needsInfoUpdate = false;

#if COLOR_DETECTION
        clearBallColor(ball);
#endif

#if TYPE_DETECTION
        ball.type = BallType::Unknown;
        ball.whitePercent = 0.0;
        ball.cueWhitePercent = 0.0;
#endif

#if ENHANCED_VISUALS
        ball.locked = false;
#endif
    }
}


static bool predictionCanRun()
{
#if TRACKING_BETWEEN_DETECTIONS_MODE != 1
    return false;
#else
#if DETECTION_MODE == 1
    return YOLO_ASYNC_DETECTION || DETECT_EVERY_N_FRAMES > 1;
#else
    return DETECT_EVERY_N_FRAMES > 1;
#endif
#endif
}

void updateBetweenDetections(array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
    bool canPredict = predictionCanRun();
    double damping = TRACKING_PREDICTION_DAMPING_X100 / 100.0;
    int minMoveSq = TRACKING_PREDICTION_MIN_MOVE_PX * TRACKING_PREDICTION_MIN_MOVE_PX;

    for (BallInfo& ball : Ball_info)
    {
        if (!ball.tracked)
            continue;

        ball.framesSinceDetection++;

        if (!canPredict)
            continue;

        if (ball.seenFrames < TRACKING_CONFIRM_FRAMES || ball.lostFrames > 0)
            continue;

        if (!ball.hasDetectionPosition || ball.predictionFrames >= TRACKING_PREDICTION_MAX_FRAMES)
            continue;

        double speedSq = static_cast<double>(ball.velocityX * ball.velocityX + ball.velocityY * ball.velocityY);
        if (speedSq < minMoveSq)
            continue;

        double stepLength = sqrt(speedSq);
        double scale = 1.0;
        if (stepLength > TRACKING_PREDICTION_MAX_STEP_PX)
            scale = TRACKING_PREDICTION_MAX_STEP_PX / stepLength;

        Point predicted(
            cvRound(ball.x + ball.velocityX * scale),
            cvRound(ball.y + ball.velocityY * scale)
        );

        if (!isBallInsideTableMask(predicted, ball.r))
        {
            ball.velocityX = 0.0f;
            ball.velocityY = 0.0f;
            continue;
        }

        ball.prevX = ball.x;
        ball.prevY = ball.y;
        ball.hasPreviousPosition = true;
        ball.x = predicted.x;
        ball.y = predicted.y;
        ball.predictionFrames++;
        ball.velocityX = static_cast<float>(ball.velocityX * damping);
        ball.velocityY = static_cast<float>(ball.velocityY * damping);
    }
}

bool isInsideTrackedBall(const array<BallInfo, MAX_BALL_NUMBER>& Ball_info, Point center)
{
    for (const BallInfo& ball : Ball_info)
    {
        if (!ball.tracked)
            continue;

        int dx = center.x - ball.x;
        int dy = center.y - ball.y;

        double distance = sqrt(dx * dx + dy * dy);

        if (distance < ball.r * MARGIN_IS_INSIDE_TRACKED_BALL)
        {
            return true;
        }
    }

    return false;
}

void fillRack(array<BallInfo, MAX_BALL_NUMBER>& Ball_info, Point front, Point backCenter)
{
    resetTracked(Ball_info);

    double dx = backCenter.x - front.x;
    double dy = backCenter.y - front.y;

    double length = sqrt(dx * dx + dy * dy);

    if (length <= 0)
        return;

    double dirX = dx / length;
    double dirY = dy / length;

    double perpX = -dirY;
    double perpY = dirX;

    double rowSpacing = length / 4.0;
    double radius = rowSpacing / sqrt(3.0);
    double colSpacing = radius * 2.0;

    int index = 0;

    for (int row = 0; row < 5; row++)
    {
        double rowCenterX = front.x + dirX * rowSpacing * row;
        double rowCenterY = front.y + dirY * rowSpacing * row;

        for (int col = 0; col <= row; col++)
        {
            double offset = (col - row / 2.0) * colSpacing;

            Ball_info[index].x = cvRound(rowCenterX + perpX * offset);
            Ball_info[index].y = cvRound(rowCenterY + perpY * offset);
            Ball_info[index].r = cvRound(radius);
            Ball_info[index].prevX = Ball_info[index].x;
            Ball_info[index].prevY = Ball_info[index].y;
            Ball_info[index].hasPreviousPosition = true;
            Ball_info[index].lastDetectionX = Ball_info[index].x;
            Ball_info[index].lastDetectionY = Ball_info[index].y;
            Ball_info[index].hasDetectionPosition = true;
            Ball_info[index].velocityX = 0.0f;
            Ball_info[index].velocityY = 0.0f;
            Ball_info[index].framesSinceDetection = 0;
            Ball_info[index].predictionFrames = 0;
            Ball_info[index].seenFrames = TRACKING_CONFIRM_FRAMES;
            Ball_info[index].lostFrames = 0;
            Ball_info[index].pendingCenterX = 0;
            Ball_info[index].pendingCenterY = 0;
            Ball_info[index].pendingCenterFrames = 0;
            Ball_info[index].yoloConfidence = 0.0f;
            Ball_info[index].roiChanged = true;
            Ball_info[index].roiChangedSinceLastDetection = true;
            Ball_info[index].occlusionHeld = false;
            Ball_info[index].occlusionFrames = 0;
            Ball_info[index].occlusionRecoveryFrames = 0;
            Ball_info[index].occlusionRecoveryStartSec = -1.0;
            Ball_info[index].tracked = true;
            Ball_info[index].needsInfoUpdate = true;

#if COLOR_DETECTION
            clearBallColor(Ball_info[index]);
#endif

#if TYPE_DETECTION
            Ball_info[index].type = BallType::Unknown;
            Ball_info[index].whitePercent = 0.0;
            Ball_info[index].cueWhitePercent = 0.0;
#endif

#if ENHANCED_VISUALS
            Ball_info[index].locked = true;
#endif

            index++;
        }
    }

#if TRACKING_CONSOLE_OUTPUT
    cout << "Rack filled with 15 balls." << endl;
#endif
}

static int findFreeBallSlot(const array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
    for (int i = 0; i < MAX_BALL_NUMBER; i++)
    {
        if (!Ball_info[i].tracked)
            return i;
    }

    return -1;
}

static Mat gLastDetectorRoiFrame;

#if OCCLUSION_PROTECTION
static int gOcclusionProtection = OCCLUSION_PROTECTION;
static double gOcclusionRecoveryGraceSeconds = OCCLUSION_RECOVERY_GRACE_SECONDS;
static int gOcclusionMinSeenFrames = OCCLUSION_MIN_SEEN_FRAMES;
static int gOcclusionNoiseMaskMode = OCCLUSION_NOISE_MASK_MODE;
static int gOcclusionEdgeDiffThreshold = OCCLUSION_EDGE_DIFF_THRESHOLD;
static int gOcclusionEdgeDiffMinArea = OCCLUSION_EDGE_DIFF_MIN_AREA;
static int gOcclusionEdgeFrameBorderPx = OCCLUSION_EDGE_FRAME_BORDER_PX;
static int gOcclusionEdgeDiffDilatePx = OCCLUSION_EDGE_DIFF_DILATE_PX;
static int gOcclusionMaskPreview = OCCLUSION_MASK_PREVIEW;
static Mat gEdgeConnectedMotionMask;
static Mat gStickyOcclusionMask;
static int gStickyOcclusionMaskFrames = 0;
static Mat gOcclusionBackgroundFrame;
static bool gOcclusionBackgroundReady = false;
static bool gOcclusionBackgroundLoadedFromFile = false;
static bool gOcclusionBackgroundInitAttempted = false;

static const char* OCCLUSION_WINDOW = "Occlusion Controls";
static const char* OCCLUSION_MASK_WINDOW = "Occlusion Mask Preview";
#endif

bool isOcclusionProtectionEnabled()
{
#if OCCLUSION_PROTECTION
    return gOcclusionProtection != 0;
#else
    return false;
#endif
}

static double currentSeconds()
{
    using clock = chrono::steady_clock;
    return chrono::duration<double>(clock::now().time_since_epoch()).count();
}

static double getOcclusionRecoveryGraceSeconds()
{
#if OCCLUSION_PROTECTION
    return max(0.0, gOcclusionRecoveryGraceSeconds);
#else
    return 0.0;
#endif
}

static int getOcclusionMinSeenFrames()
{
#if OCCLUSION_PROTECTION
    return max(1, gOcclusionMinSeenFrames);
#else
    return 1;
#endif
}

static int getOcclusionNoiseMaskMode()
{
#if OCCLUSION_PROTECTION
    return gOcclusionNoiseMaskMode != 0 ? 1 : 0;
#else
    return 0;
#endif
}

static int getOcclusionEdgeDiffThreshold()
{
#if OCCLUSION_PROTECTION
    return max(1, gOcclusionEdgeDiffThreshold);
#else
    return 1;
#endif
}

static int getOcclusionEdgeDiffMinArea()
{
#if OCCLUSION_PROTECTION
    return max(1, gOcclusionEdgeDiffMinArea);
#else
    return 1;
#endif
}

static int getOcclusionEdgeFrameBorderPx()
{
#if OCCLUSION_PROTECTION
    return max(0, gOcclusionEdgeFrameBorderPx);
#else
    return 0;
#endif
}

static int getOcclusionEdgeDiffDilatePx()
{
#if OCCLUSION_PROTECTION
    return max(0, gOcclusionEdgeDiffDilatePx);
#else
    return 0;
#endif
}

static int getOcclusionEdgeMaskStickyRefreshes()
{
#if OCCLUSION_PROTECTION
    return max(0, OCCLUSION_EDGE_MASK_STICKY_REFRESHES);
#else
    return 0;
#endif
}


static void printOcclusionBackgroundMessage(const string& message)
{
#if OCCLUSION_PROTECTION && OCCLUSION_BACKGROUND_CONSOLE_OUTPUT
    cout << message << endl;
#else
    (void)message;
#endif
}

static bool loadOcclusionBackgroundFromFile(Size expectedSize, bool reportErrors)
{
#if OCCLUSION_PROTECTION
    Mat loaded = imread(OCCLUSION_BACKGROUND_IMAGE_PATH, IMREAD_COLOR);

    if (loaded.empty())
    {
        if (reportErrors)
            printOcclusionBackgroundMessage(string("Occlusion background PNG not found: ") + OCCLUSION_BACKGROUND_IMAGE_PATH);
        return false;
    }

    if (expectedSize.width > 0 && expectedSize.height > 0 &&
        (loaded.cols != expectedSize.width || loaded.rows != expectedSize.height))
    {
        if (reportErrors)
        {
            printOcclusionBackgroundMessage(
                string("Occlusion background PNG size does not match detector frame; ignoring: ") +
                OCCLUSION_BACKGROUND_IMAGE_PATH
            );
        }
        return false;
    }

    gOcclusionBackgroundFrame = loaded.clone();
    gOcclusionBackgroundReady = true;
    gOcclusionBackgroundLoadedFromFile = true;
    gEdgeConnectedMotionMask.release();
    gStickyOcclusionMask.release();
    gStickyOcclusionMaskFrames = 0;

    if (reportErrors)
        printOcclusionBackgroundMessage(string("Occlusion background loaded from PNG: ") + OCCLUSION_BACKGROUND_IMAGE_PATH);

    return true;
#else
    (void)expectedSize;
    (void)reportErrors;
    return false;
#endif
}

static void captureOcclusionBackgroundFrame(const Mat& detectorFrame, bool loadedFromFile, const string& reason)
{
#if OCCLUSION_PROTECTION
    if (detectorFrame.empty())
        return;

    gOcclusionBackgroundFrame = detectorFrame.clone();
    gOcclusionBackgroundReady = true;
    gOcclusionBackgroundLoadedFromFile = loadedFromFile;
    gEdgeConnectedMotionMask.release();
    gStickyOcclusionMask.release();
    gStickyOcclusionMaskFrames = 0;

    printOcclusionBackgroundMessage(reason);
#else
    (void)detectorFrame;
    (void)loadedFromFile;
    (void)reason;
#endif
}

void initializeOcclusionNoiseBackground(const Mat& detectorFrame)
{
#if OCCLUSION_PROTECTION
    if (!isOcclusionProtectionEnabled() || getOcclusionNoiseMaskMode() != 1)
        return;

    if (detectorFrame.empty() || gOcclusionBackgroundInitAttempted)
        return;

    gOcclusionBackgroundInitAttempted = true;

    if (loadOcclusionBackgroundFromFile(detectorFrame.size(), true))
        return;

#if OCCLUSION_BACKGROUND_AUTO_CAPTURE_IF_MISSING
    captureOcclusionBackgroundFrame(
        detectorFrame,
        false,
        string("Occlusion background PNG missing/unusable; using current frame as temporary background. ") +
        "For best result: remove balls/hand/cue, press F to calibrate, then G to save."
    );
#else
    printOcclusionBackgroundMessage("Occlusion background not ready; press F to calibrate from current frame or G to save after calibration.");
#endif
#else
    (void)detectorFrame;
#endif
}

static bool saveOcclusionBackgroundToFile()
{
#if OCCLUSION_PROTECTION
    if (!gOcclusionBackgroundReady || gOcclusionBackgroundFrame.empty())
    {
        printOcclusionBackgroundMessage("Cannot save occlusion background: no calibration frame is available.");
        return false;
    }

    bool ok = imwrite(OCCLUSION_BACKGROUND_IMAGE_PATH, gOcclusionBackgroundFrame);
    if (ok)
    {
        gOcclusionBackgroundLoadedFromFile = true;
        printOcclusionBackgroundMessage(string("Occlusion background saved to PNG: ") + OCCLUSION_BACKGROUND_IMAGE_PATH);
    }
    else
    {
        printOcclusionBackgroundMessage(string("Error: could not save occlusion background PNG: ") + OCCLUSION_BACKGROUND_IMAGE_PATH);
    }

    return ok;
#else
    return false;
#endif
}

void handleOcclusionCalibrationKey(int key, const Mat& detectorFrame)
{
#if OCCLUSION_PROTECTION
    if (!isOcclusionProtectionEnabled() || getOcclusionNoiseMaskMode() != 1)
    {
        (void)key;
        (void)detectorFrame;
        return;
    }

    if (key == 'f' || key == 'F')
    {
        if (detectorFrame.empty())
        {
            printOcclusionBackgroundMessage("Cannot calibrate occlusion background: current frame is empty.");
            return;
        }

        captureOcclusionBackgroundFrame(
            detectorFrame,
            false,
            "Occlusion background calibrated from current frame. Press G to save it as PNG."
        );
        gOcclusionBackgroundInitAttempted = true;
        return;
    }

    if (key == 'g' || key == 'G')
    {
        if (!gOcclusionBackgroundReady && !detectorFrame.empty())
        {
            captureOcclusionBackgroundFrame(
                detectorFrame,
                false,
                "Occlusion background calibrated from current frame before saving."
            );
        }
        saveOcclusionBackgroundToFile();
        gOcclusionBackgroundInitAttempted = true;
        return;
    }

    if (key == 'j' || key == 'J')
    {
        Mat previousBackground = gOcclusionBackgroundFrame.clone();
        bool previousReady = gOcclusionBackgroundReady;
        bool previousFromFile = gOcclusionBackgroundLoadedFromFile;

        gOcclusionBackgroundReady = false;
        gOcclusionBackgroundLoadedFromFile = false;
        gOcclusionBackgroundFrame.release();
        gOcclusionBackgroundInitAttempted = true;

        if (!loadOcclusionBackgroundFromFile(detectorFrame.size(), true))
        {
            gOcclusionBackgroundFrame = previousBackground;
            gOcclusionBackgroundReady = previousReady;
            gOcclusionBackgroundLoadedFromFile = previousFromFile;
            printOcclusionBackgroundMessage("Occlusion background reload failed: no matching saved PNG exists; kept current calibration.");
        }
        return;
    }
#else
    (void)key;
    (void)detectorFrame;
#endif
}

void createOcclusionTrackbars()
{
#if OCCLUSION_PROTECTION && OCCLUSION_TUNING_WINDOW
    namedWindow(OCCLUSION_WINDOW, WINDOW_NORMAL);
    resizeWindow(OCCLUSION_WINDOW, OCCLUSION_WINDOW_WIDTH, OCCLUSION_WINDOW_HEIGHT);

    // Keep this window simple. The detailed values still live in config.h;
    // during runtime the only mask value that normally needs tuning is threshold.
    createTrackbar("Enable", OCCLUSION_WINDOW, &gOcclusionProtection, 1);
    createTrackbar("Threshold", OCCLUSION_WINDOW, &gOcclusionEdgeDiffThreshold, 100);
    createTrackbar("Fill", OCCLUSION_WINDOW, &gOcclusionEdgeDiffDilatePx, 20);
    createTrackbar("MaskPreview", OCCLUSION_WINDOW, &gOcclusionMaskPreview, 1);
#endif
}

void updateOcclusionTrackbars()
{
#if OCCLUSION_PROTECTION && OCCLUSION_TUNING_WINDOW
    gOcclusionProtection = gOcclusionProtection != 0 ? 1 : 0;
    gOcclusionRecoveryGraceSeconds = max(0.0, gOcclusionRecoveryGraceSeconds);
    gOcclusionMinSeenFrames = max(1, gOcclusionMinSeenFrames);
    gOcclusionNoiseMaskMode = gOcclusionNoiseMaskMode != 0 ? 1 : 0;
    gOcclusionEdgeDiffThreshold = max(1, gOcclusionEdgeDiffThreshold);
    gOcclusionEdgeDiffMinArea = max(1, gOcclusionEdgeDiffMinArea);
    gOcclusionEdgeFrameBorderPx = max(0, gOcclusionEdgeFrameBorderPx);
    gOcclusionEdgeDiffDilatePx = max(0, gOcclusionEdgeDiffDilatePx);
    gOcclusionMaskPreview = gOcclusionMaskPreview != 0 ? 1 : 0;
#endif
}

vector<TunedConfigValue> getOcclusionTunedValues()
{
    vector<TunedConfigValue> values;

#if OCCLUSION_PROTECTION && OCCLUSION_TUNING_WINDOW
    updateOcclusionTrackbars();

    values.push_back({ "OCCLUSION_PROTECTION", to_string(gOcclusionProtection) });
    values.push_back({ "OCCLUSION_EDGE_DIFF_THRESHOLD", to_string(gOcclusionEdgeDiffThreshold) });
    values.push_back({ "OCCLUSION_EDGE_DIFF_DILATE_PX", to_string(gOcclusionEdgeDiffDilatePx) });
    values.push_back({ "OCCLUSION_MASK_PREVIEW", to_string(gOcclusionMaskPreview) });
#endif

    return values;
}

static bool candidateOverlapsEdgeConnectedMotion(
    const Mat& edgeConnectedMotionMask,
    Point center,
    int radius
);

void showOcclusionMaskPreview(const Mat& frame, const array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
#if OCCLUSION_PROTECTION
    if (frame.empty() || gOcclusionMaskPreview == 0 || areDebugWindowsHidden())
        return;

    Mat preview = Mat::zeros(frame.size(), CV_8UC3);
    Mat displayMask;
    bool hasMask = false;

    if (!gEdgeConnectedMotionMask.empty())
    {
        if (gEdgeConnectedMotionMask.size() == frame.size())
            displayMask = gEdgeConnectedMotionMask;
        else
            resize(gEdgeConnectedMotionMask, displayMask, frame.size(), 0, 0, INTER_NEAREST);

        preview.setTo(Scalar(255, 255, 255), displayMask); // white mask on black background
        hasMask = true;
    }

    for (const BallInfo& ball : Ball_info)
    {
        if (!ball.tracked || ball.r <= 0)
            continue;

        Point center(ball.x, ball.y);
        int radius = max(1, ball.r);

        if (!ball.occlusionHeld)
        {
            // Thin green outlines show normal tracked balls on top of the mask
            // preview so calibration is understandable. They are visual only.
            circle(preview, center, radius, Scalar(0, 190, 0), 1, LINE_AA);
            continue;
        }

        bool stillCovered = hasMask && candidateOverlapsEdgeConnectedMotion(displayMask, center, radius);
        Scalar stateColor = stillCovered ? Scalar(0, 255, 255) : Scalar(0, 165, 255);
        const char* stateText = stillCovered ? "COVERED" : "WAITING RE-DETECT";

        circle(preview, center, radius, stateColor, 2, LINE_AA);
        circle(preview, center, 3, stateColor, -1, LINE_AA);
        putText(
            preview,
            stateText,
            Point(max(5, center.x - ball.r), max(18, center.y - ball.r - 8)),
            FONT_HERSHEY_SIMPLEX,
            0.55,
            stateColor,
            2,
            LINE_AA
        );
    }

    string modeText = getOcclusionNoiseMaskMode() == 1 ?
        "Occlusion mask: WHITE = fast frame-edge hand/cue/object mask" :
        "Occlusion mask: WHITE = final moving edge-object mask";

    putText(preview, modeText, Point(20, 32), FONT_HERSHEY_SIMPLEX, 0.62, Scalar(255, 255, 255), 2, LINE_AA);
    putText(preview, "Yellow = covered tracked ball, orange = waiting for re-detect", Point(20, 60), FONT_HERSHEY_SIMPLEX, 0.58, Scalar(255, 255, 255), 1, LINE_AA);
    putText(preview, "Standalone ball blobs are discarded; only frame-edge blobs are kept.", Point(20, 86), FONT_HERSHEY_SIMPLEX, 0.58, Scalar(255, 255, 255), 1, LINE_AA);

    imshow(OCCLUSION_MASK_WINDOW, preview);
#else
    (void)frame;
    (void)Ball_info;
#endif
}

static double centerDistance(const BallInfo& a, const BallInfo& b)
{
    int dx = a.x - b.x;
    int dy = a.y - b.y;
    return sqrt(static_cast<double>(dx * dx + dy * dy));
}


struct DetectorCandidate
{
    Point center;
    int radius = 0;
    float confidence = 0.0f;
    bool insideOcclusionMask = false;
    bool assigned = false;
};


static bool oldBallOverlapsOcclusionMask(
    const BallInfo& oldBall,
    const Mat* edgeConnectedMotionMask
);

static vector<int> assignWaitingOcclusionRelinks(
    const array<BallInfo, MAX_BALL_NUMBER>& oldBalls,
    const array<bool, MAX_BALL_NUMBER>& usedOld,
    const vector<DetectorCandidate>& candidates,
    const Mat& edgeConnectedMotionMask)
{
    vector<int> assignment(candidates.size(), -1);

#if OCCLUSION_PROTECTION
    if (!isOcclusionProtectionEnabled())
        return assignment;

    vector<int> waitingOld;
    vector<int> availableCandidates;

    for (int i = 0; i < MAX_BALL_NUMBER; ++i)
    {
        if (usedOld[i] || !oldBalls[i].tracked || !oldBalls[i].occlusionHeld)
            continue;

        // Same-refresh relink: if the mask no longer covers the old yellow ball,
        // treat it as waiting immediately. Do not wait one extra YOLO refresh for
        // occlusionRecoveryFrames to become non-zero.
        if (!oldBallOverlapsOcclusionMask(oldBalls[i], &edgeConnectedMotionMask))
            waitingOld.push_back(i);
    }

    for (int c = 0; c < static_cast<int>(candidates.size()); ++c)
    {
        if (!candidates[c].insideOcclusionMask && !candidates[c].assigned)
            availableCandidates.push_back(c);
    }

    while (!waitingOld.empty() && !availableCandidates.empty())
    {
        double bestScore = numeric_limits<double>::max();
        int bestOldPos = -1;
        int bestCandidatePos = -1;

        for (int oi = 0; oi < static_cast<int>(waitingOld.size()); ++oi)
        {
            int oldIndex = waitingOld[oi];

            for (int ci = 0; ci < static_cast<int>(availableCandidates.size()); ++ci)
            {
                int candidateIndex = availableCandidates[ci];
                const DetectorCandidate& candidate = candidates[candidateIndex];

                int dx = candidate.center.x - oldBalls[oldIndex].x;
                int dy = candidate.center.y - oldBalls[oldIndex].y;
                double score = sqrt(static_cast<double>(dx * dx + dy * dy));

                if (score < bestScore)
                {
                    bestScore = score;
                    bestOldPos = oi;
                    bestCandidatePos = ci;
                }
            }
        }

        if (bestOldPos < 0 || bestCandidatePos < 0)
            break;

        int oldIndex = waitingOld[bestOldPos];
        int candidateIndex = availableCandidates[bestCandidatePos];
        assignment[candidateIndex] = oldIndex;

        waitingOld.erase(waitingOld.begin() + bestOldPos);
        availableCandidates.erase(availableCandidates.begin() + bestCandidatePos);
    }
#endif

    return assignment;
}

static bool touchesFrameBorder(const Rect& box, const Size& frameSize, int borderPx)
{
    if (frameSize.width <= 0 || frameSize.height <= 0)
        return false;

    return box.x <= borderPx ||
           box.y <= borderPx ||
           box.x + box.width >= frameSize.width - borderPx ||
           box.y + box.height >= frameSize.height - borderPx;
}

static bool buildEdgeConnectedMotionMask(
    const Mat& previousFrame,
    const Mat& currentFrame,
    Mat& edgeMask)
{
#if OCCLUSION_PROTECTION
    edgeMask.release();

    if (!isOcclusionProtectionEnabled())
        return false;

    if (currentFrame.empty())
        return false;

    const Mat* referenceFrame = &previousFrame;
    if (getOcclusionNoiseMaskMode() == 1)
    {
        if (!gOcclusionBackgroundReady || gOcclusionBackgroundFrame.empty())
            return false;
        referenceFrame = &gOcclusionBackgroundFrame;
    }

    if (referenceFrame->empty() || referenceFrame->cols != currentFrame.cols || referenceFrame->rows != currentFrame.rows)
        return false;

    Mat diff;
    absdiff(*referenceFrame, currentFrame, diff);

    Mat gray;
    if (diff.channels() == 3)
    {
        vector<Mat> channels;
        split(diff, channels);
        max(channels[0], channels[1], gray);
        max(gray, channels[2], gray);
    }
    else
    {
        gray = diff;
    }

    Mat motionMask;
    threshold(gray, motionMask, getOcclusionEdgeDiffThreshold(), 255, THRESH_BINARY);

    Mat labels, stats, centroids;
    int labelCount = connectedComponentsWithStats(motionMask, labels, stats, centroids, 8, CV_32S);

    Mat currentMask = Mat::zeros(currentFrame.size(), CV_8U);
    int minArea = getOcclusionEdgeDiffMinArea();
    int borderPx = getOcclusionEdgeFrameBorderPx();
    Mat componentMask;
    for (int label = 1; label < labelCount; ++label)
    {
        int area = stats.at<int>(label, CC_STAT_AREA);
        if (area < minArea)
            continue;

        Rect box(
            stats.at<int>(label, CC_STAT_LEFT),
            stats.at<int>(label, CC_STAT_TOP),
            stats.at<int>(label, CC_STAT_WIDTH),
            stats.at<int>(label, CC_STAT_HEIGHT)
        );

        // Simple fast rule: only foreground components touching the camera
        // frame edge can become occlusion mask. Standalone ball blobs from the
        // empty-table difference are discarded here.
        if (!touchesFrameBorder(box, currentFrame.size(), borderPx))
            continue;

        compare(labels, label, componentMask, CMP_EQ);
        currentMask.setTo(255, componentMask);
    }

    int fillPx = getOcclusionEdgeDiffDilatePx();
    if (fillPx > 0 && countNonZero(currentMask) > 0)
    {
        int k = fillPx * 2 + 1;
        Mat kernel = getStructuringElement(MORPH_ELLIPSE, Size(k, k));
        // Expand only the final accepted edge mask. This is much cheaper and
        // safer than doing heavy close/fill on the whole raw foreground image.
        dilate(currentMask, currentMask, kernel);
    }

    if (countNonZero(currentMask) > 0)
    {
        gStickyOcclusionMask = currentMask.clone();
        gStickyOcclusionMaskFrames = getOcclusionEdgeMaskStickyRefreshes();
        edgeMask = currentMask;
        return true;
    }

    // Short mask hold smooths one-frame threshold flicker. It is intentionally
    // small and hidden in config.h so the runtime tuning remains simple.
    if (!gStickyOcclusionMask.empty() && gStickyOcclusionMask.size() == currentFrame.size() && gStickyOcclusionMaskFrames > 0)
    {
        edgeMask = gStickyOcclusionMask.clone();
        gStickyOcclusionMaskFrames--;
        return true;
    }

    gStickyOcclusionMask.release();
    gStickyOcclusionMaskFrames = 0;
    return false;
#else
    (void)previousFrame;
    (void)currentFrame;
    edgeMask.release();
    return false;
#endif
}

static bool candidateOverlapsEdgeConnectedMotion(
    const Mat& edgeConnectedMotionMask,
    Point center,
    int radius)
{
#if OCCLUSION_PROTECTION
    if (edgeConnectedMotionMask.empty() || radius <= 0)
        return false;

    int x = max(0, center.x - radius);
    int y = max(0, center.y - radius);
    int w = min(edgeConnectedMotionMask.cols - x, radius * 2 + 1);
    int h = min(edgeConnectedMotionMask.rows - y, radius * 2 + 1);

    if (w <= 0 || h <= 0)
        return false;

    Rect roiRect(x, y, w, h);
    Mat localCircle = Mat::zeros(h, w, CV_8U);
    circle(localCircle, Point(center.x - x, center.y - y), radius, Scalar(255), -1, LINE_AA);

    Mat overlap;
    bitwise_and(edgeConnectedMotionMask(roiRect), localCircle, overlap);
    return countNonZero(overlap) > 0;
#else
    (void)edgeConnectedMotionMask;
    (void)center;
    (void)radius;
    return false;
#endif
}

static bool candidateInsideOcclusionNoiseMask(
    const array<BallInfo, MAX_BALL_NUMBER>& oldBalls,
    const array<bool, MAX_BALL_NUMBER>& usedOld,
    const Mat& edgeConnectedMotionMask,
    Point center,
    int radius)
{
#if OCCLUSION_PROTECTION
    (void)oldBalls;
    (void)usedOld;

    if (!isOcclusionProtectionEnabled())
        return false;

    // Simple passive rule: any unmatched/new detection overlapping the final
    // occlusion mask is rejected. No legacy held-ball fallback path.
    return candidateOverlapsEdgeConnectedMotion(edgeConnectedMotionMask, center, radius);
#else
    (void)oldBalls;
    (void)usedOld;
    (void)edgeConnectedMotionMask;
    (void)center;
    (void)radius;
    return false;
#endif
}

static bool oldBallOverlapsOcclusionMask(
    const BallInfo& oldBall,
    const Mat* edgeConnectedMotionMask)
{
#if OCCLUSION_PROTECTION
    if (!edgeConnectedMotionMask || edgeConnectedMotionMask->empty() || !oldBall.tracked || oldBall.r <= 0)
        return false;

    return candidateOverlapsEdgeConnectedMotion(
        *edgeConnectedMotionMask,
        Point(oldBall.x, oldBall.y),
        max(1, oldBall.r)
    );
#else
    (void)oldBall;
    (void)edgeConnectedMotionMask;
    return false;
#endif
}

static bool canOcclusionHoldOldBall(
    const BallInfo& oldBall,
    int oldIndex,
    bool changedSinceLastDetection,
    const Mat* edgeConnectedMotionMask)
{
#if OCCLUSION_PROTECTION
    (void)oldIndex;

    if (!isOcclusionProtectionEnabled())
        return false;

    if (!oldBall.tracked)
        return false;

    bool maskCoversOldPosition = oldBallOverlapsOcclusionMask(oldBall, edgeConnectedMotionMask);
    double maxRecoverySeconds = getOcclusionRecoveryGraceSeconds();

    // Existing covered/waiting ball is already protected. Do not re-apply
    // new-ball confirmation checks here: once a ball became yellow/orange, it
    // must stay visible until it relinks or the outside-mask failsafe expires.
    if (oldBall.occlusionHeld)
    {
        if (maskCoversOldPosition)
            return true;

        double recoveryStart = oldBall.occlusionRecoveryStartSec;
        if (recoveryStart < 0.0)
            return true;

        return (currentSeconds() - recoveryStart) < maxRecoverySeconds;
    }

    if (oldBall.seenFrames < getOcclusionMinSeenFrames())
        return false;

    // New cover event: the final occlusion mask itself is the reason to preserve the old ball.
    // Do not require a second heuristic beyond confirmation; this avoids losing balls when
    // frame-change/ROI tests are too weak or too strict.
    (void)changedSinceLastDetection;
    return maskCoversOldPosition;
#else
    (void)oldBall;
    (void)oldIndex;
    (void)changedSinceLastDetection;
    (void)edgeConnectedMotionMask;
    return false;
#endif
}

static int findFreeUpdatedSlot(
    const array<BallInfo, MAX_BALL_NUMBER>& oldBalls,
    const array<bool, MAX_BALL_NUMBER>& occupied,
    const array<bool, MAX_BALL_NUMBER>& usedOld,
    const Mat* edgeConnectedMotionMask)
{
    // Prefer slots that were already empty so stable old ball indices are not
    // disturbed. Pocket candidates are indexed by ball slot, so preserving slots
    // avoids false pocket events after a detector refresh.
    for (int i = 0; i < MAX_BALL_NUMBER; ++i)
    {
        if (!occupied[i] && !oldBalls[i].tracked)
            return i;
    }

    // If no empty slot exists, allow a new detection to replace an old unmatched
    // track only when that old ROI changed since the previous detector result.
    // With occlusion enabled, do not replace an old track if its changed ROI
    // overlaps the final occlusion mask; keep that slot for the covered ball.
    for (int i = 0; i < MAX_BALL_NUMBER; ++i)
    {
        if (occupied[i] || usedOld[i] || !oldBalls[i].tracked || !oldBalls[i].roiChangedSinceLastDetection)
            continue;

        if (canOcclusionHoldOldBall(oldBalls[i], i, true, edgeConnectedMotionMask))
            continue;

        return i;
    }

    return -1;
}


static bool detectorFrameRoiChangedForBall(
    const Mat& previousDetectorFrame,
    const Mat& currentDetectorFrame,
    const BallInfo& ball,
    int threshold)
{
    if (previousDetectorFrame.empty() || currentDetectorFrame.empty())
        return false;

    int detectorX = ball.hasDetectionPosition ? ball.lastDetectionX : ball.x;
    int detectorY = ball.hasDetectionPosition ? ball.lastDetectionY : ball.y;

#if USE_DOWNSCALED_HOUGH && DETECTION_MODE == 0
    Point center(cvRound(detectorX * HOUGH_DOWNSCALE), cvRound(detectorY * HOUGH_DOWNSCALE));
    int radius = cvRound(ball.r * HOUGH_DOWNSCALE);
#else
    Point center(detectorX, detectorY);
    int radius = ball.r;
#endif

    return frameChanged(previousDetectorFrame, currentDetectorFrame, center, radius, threshold);
}

static void updateRoiChangesSinceLastDetection(
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    const Mat& detectorFrame,
    int threshold)
{
    for (BallInfo& ball : Ball_info)
    {
        if (!ball.tracked)
            continue;

        ball.roiChangedSinceLastDetection = detectorFrameRoiChangedForBall(
            gLastDetectorRoiFrame,
            detectorFrame,
            ball,
            threshold
        );
    }
}

static void rememberDetectorRoiFrame(const Mat& detectorFrame)
{
    if (!detectorFrame.empty())
        gLastDetectorRoiFrame = detectorFrame.clone();
}

static int findBestTrackedMatch(
    const array<BallInfo, MAX_BALL_NUMBER>& oldBalls,
    const array<bool, MAX_BALL_NUMBER>& usedOld,
    Point center,
    int radius,
    double multiplier)
{
    int bestIndex = -1;
    double bestDistance = numeric_limits<double>::max();

    for (int i = 0; i < MAX_BALL_NUMBER; ++i)
    {
        if (usedOld[i] || !oldBalls[i].tracked)
            continue;

#if OCCLUSION_PROTECTION
        // Covered/waiting balls relink only through the explicit orange relink pass,
        // not through normal distance matching. This keeps occlusion behavior single-path.
        if (isOcclusionProtectionEnabled() && oldBalls[i].occlusionHeld)
            continue;
#endif

        double maxDistance = max(1.0, radius * multiplier);

        int dx = center.x - oldBalls[i].x;
        int dy = center.y - oldBalls[i].y;
        double distance = sqrt(static_cast<double>(dx * dx + dy * dy));

        if (distance <= maxDistance && distance < bestDistance)
        {
            bestDistance = distance;
            bestIndex = i;
        }
    }

    return bestIndex;
}


static void prepareUpdatedBallFromDetector(
    BallInfo& outBall,
    const BallInfo* matchedOldBall,
    Point center,
    int radius,
    float confidence)
{
    if (matchedOldBall)
    {
        outBall = *matchedOldBall;
        int detectionGap = max(1, matchedOldBall->framesSinceDetection + 1);

        outBall.prevX = matchedOldBall->x;
        outBall.prevY = matchedOldBall->y;
        outBall.hasPreviousPosition = true;

        if (matchedOldBall->hasDetectionPosition)
        {
            outBall.velocityX = static_cast<float>(center.x - matchedOldBall->lastDetectionX) / detectionGap;
            outBall.velocityY = static_cast<float>(center.y - matchedOldBall->lastDetectionY) / detectionGap;
        }
        else
        {
            outBall.velocityX = 0.0f;
            outBall.velocityY = 0.0f;
        }

        outBall.seenFrames = matchedOldBall->seenFrames + 1;
        outBall.needsInfoUpdate = outBall.needsInfoUpdate || center.x != matchedOldBall->x || center.y != matchedOldBall->y;
    }
    else
    {
        outBall = BallInfo{};
        outBall.prevX = center.x;
        outBall.prevY = center.y;
        outBall.hasPreviousPosition = false;
        outBall.velocityX = 0.0f;
        outBall.velocityY = 0.0f;
        outBall.seenFrames = 1;
        outBall.needsInfoUpdate = true;

#if COLOR_DETECTION
        clearBallColor(outBall);
#endif

#if TYPE_DETECTION
        outBall.type = BallType::Unknown;
        outBall.whitePercent = 0.0;
        outBall.cueWhitePercent = 0.0;
#endif
    }

    outBall.x = center.x;
    outBall.y = center.y;
    outBall.r = radius;
    outBall.lastDetectionX = center.x;
    outBall.lastDetectionY = center.y;
    outBall.hasDetectionPosition = true;
    outBall.framesSinceDetection = 0;
    outBall.predictionFrames = 0;
    outBall.pendingCenterX = 0;
    outBall.pendingCenterY = 0;
    outBall.pendingCenterFrames = 0;
    outBall.yoloConfidence = confidence;
    outBall.roiChanged = false;
    outBall.roiChangedSinceLastDetection = false;
    outBall.occlusionHeld = false;
    outBall.occlusionFrames = 0;
    outBall.occlusionRecoveryFrames = 0;
    outBall.occlusionRecoveryStartSec = -1.0;
    outBall.tracked = true;
    outBall.lostFrames = 0;

#if ENHANCED_VISUALS
#if TRACKING_FLASH_UNCONFIRMED_BALLS
    outBall.locked = outBall.seenFrames >= TRACKING_CONFIRM_FRAMES;
#else
    outBall.locked = true;
#endif
#endif
}

static bool detectBallsHoughImpl(
    const Mat& trackingFrame,
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int ballsInGame,
    int minDist,
    int edge,
    int accum,
    int minRadius,
    int maxRadius,
    int beta,
    int alpha)
{
    Rect detectionRect = getTableMaskBoundingRectForFrame(trackingFrame);
    Mat detectionFrame = trackingFrame(detectionRect);

#if USE_DOWNSCALED_HOUGH
    Size fullFrameSize(
        max(1, cvRound(trackingFrame.cols / HOUGH_DOWNSCALE)),
        max(1, cvRound(trackingFrame.rows / HOUGH_DOWNSCALE))
    );
#else
    Size fullFrameSize = trackingFrame.size();
#endif

    Mat gray;
    cvtColor(detectionFrame, gray, COLOR_BGR2GRAY);

    Mat brightGray;
    float brightness = beta / 10.0f;
    float contrast = alpha / 100.0f;
    gray.convertTo(brightGray, -1, contrast, brightness);

    Mat blurred;
    GaussianBlur(brightGray, blurred, Size(9, 9), 2);

    vector<Vec3f> circles;

#if USE_DOWNSCALED_HOUGH
    int scaledMinDist = max(1, cvRound(minDist * HOUGH_DOWNSCALE));
    int scaledMinRadius = max(1, cvRound(minRadius * HOUGH_DOWNSCALE));
    int scaledMaxRadius = max(1, cvRound(maxRadius * HOUGH_DOWNSCALE));
#else
    int scaledMinDist = max(1, minDist);
    int scaledMinRadius = minRadius;
    int scaledMaxRadius = maxRadius;
#endif

    HoughCircles(
        blurred,
        circles,
        HOUGH_GRADIENT,
        1,
        scaledMinDist,
        max(1, edge),
        max(1, accum),
        scaledMinRadius,
        scaledMaxRadius
    );

    array<BallInfo, MAX_BALL_NUMBER> oldBalls = Ball_info;
    array<BallInfo, MAX_BALL_NUMBER> updatedBalls{};
    array<bool, MAX_BALL_NUMBER> usedOld{};
    array<bool, MAX_BALL_NUMBER> occupied{};

    Mat edgeConnectedMotionMask;
#if OCCLUSION_PROTECTION
    buildEdgeConnectedMotionMask(gLastDetectorRoiFrame, trackingFrame, edgeConnectedMotionMask);
    gEdgeConnectedMotionMask = edgeConnectedMotionMask.clone();
#endif

    int activeCount = 0;
    int targetCount = max(0, min(ballsInGame, MAX_BALL_NUMBER));

    vector<DetectorCandidate> candidates;
    candidates.reserve(circles.size());

    for (const Vec3f& circleCandidate : circles)
    {
#if USE_DOWNSCALED_HOUGH
        Point center(
            cvRound((circleCandidate[0] + detectionRect.x) / HOUGH_DOWNSCALE),
            cvRound((circleCandidate[1] + detectionRect.y) / HOUGH_DOWNSCALE)
        );
        int radius = cvRound(circleCandidate[2] / HOUGH_DOWNSCALE);
#else
        Point center(
            cvRound(circleCandidate[0] + detectionRect.x),
            cvRound(circleCandidate[1] + detectionRect.y)
        );
        int radius = cvRound(circleCandidate[2]);
#endif

        if (!isBallInsideTableMask(center, radius, fullFrameSize))
            continue;

        DetectorCandidate candidate;
        candidate.center = center;
        candidate.radius = radius;
        candidate.confidence = 0.0f;
        candidate.insideOcclusionMask = candidateInsideOcclusionNoiseMask(oldBalls, usedOld, edgeConnectedMotionMask, center, radius);
        candidates.push_back(candidate);
    }

    auto writeHoughCandidate = [&](int targetSlot, const BallInfo* matchedOldBall, DetectorCandidate& candidate) -> bool
    {
        if (targetSlot < 0 || occupied[targetSlot])
            return false;

        prepareUpdatedBallFromDetector(
            updatedBalls[targetSlot],
            matchedOldBall,
            candidate.center,
            candidate.radius,
            candidate.confidence
        );

        occupied[targetSlot] = true;
        candidate.assigned = true;
        activeCount++;
        return true;
    };

    // Pass 1: normal tracked balls take their own detections first.
    // Orange/waiting balls are intentionally skipped here.
    for (DetectorCandidate& candidate : candidates)
    {
        if (activeCount >= targetCount || candidate.assigned || candidate.insideOcclusionMask)
            continue;

        int oldIndex = findBestTrackedMatch(oldBalls, usedOld, candidate.center, candidate.radius, 3.2);
        if (oldIndex < 0 || usedOld[oldIndex])
            continue;

        usedOld[oldIndex] = true;
        writeHoughCandidate(oldIndex, &oldBalls[oldIndex], candidate);
    }

    // Pass 2: orange/waiting balls relink only to leftover detections that were
    // not already used by normal balls. This prevents a removed covered ball
    // from stealing some other already-tracked ball.
    vector<int> waitingRelinkAssignment = assignWaitingOcclusionRelinks(oldBalls, usedOld, candidates, edgeConnectedMotionMask);
    for (int candidateIndex = 0; candidateIndex < static_cast<int>(candidates.size()); ++candidateIndex)
    {
        if (activeCount >= targetCount)
            break;

        DetectorCandidate& candidate = candidates[candidateIndex];
        int oldIndex = waitingRelinkAssignment[candidateIndex];
        if (candidate.assigned || candidate.insideOcclusionMask || oldIndex < 0 || usedOld[oldIndex])
            continue;

        usedOld[oldIndex] = true;
        writeHoughCandidate(oldIndex, &oldBalls[oldIndex], candidate);
    }

    // Pass 3: only remaining detections may create/replace normal slots.
    for (DetectorCandidate& candidate : candidates)
    {
        if (activeCount >= targetCount || candidate.assigned || candidate.insideOcclusionMask)
            continue;

        int targetSlot = findFreeUpdatedSlot(oldBalls, occupied, usedOld, &edgeConnectedMotionMask);
        if (targetSlot >= 0 && oldBalls[targetSlot].tracked && !usedOld[targetSlot])
        {
            registerLostBallPocketCandidate(oldBalls[targetSlot], targetSlot);
            usedOld[targetSlot] = true;
        }

        writeHoughCandidate(targetSlot, nullptr, candidate);
    }

    for (int i = 0; i < MAX_BALL_NUMBER; ++i)
    {
        if (usedOld[i] || occupied[i] || !oldBalls[i].tracked)
            continue;

        BallInfo carried = oldBalls[i];
        bool changedSinceLastDetection = carried.roiChangedSinceLastDetection;
        carried.lostFrames++;

        if (canOcclusionHoldOldBall(oldBalls[i], i, changedSinceLastDetection, &edgeConnectedMotionMask))
        {
            bool maskCoversOldPosition = oldBallOverlapsOcclusionMask(oldBalls[i], &edgeConnectedMotionMask);
            carried.occlusionHeld = true;
            carried.occlusionFrames = oldBalls[i].occlusionFrames + 1;
            if (maskCoversOldPosition)
            {
                carried.occlusionRecoveryFrames = 0;
                carried.occlusionRecoveryStartSec = -1.0;
            }
            else
            {
                carried.occlusionRecoveryFrames = oldBalls[i].occlusionRecoveryFrames + 1;
                carried.occlusionRecoveryStartSec = oldBalls[i].occlusionRecoveryStartSec >= 0.0
                    ? oldBalls[i].occlusionRecoveryStartSec
                    : currentSeconds();
            }
            carried.roiChanged = true;
            carried.needsInfoUpdate = false;

#if ENHANCED_VISUALS
#if TRACKING_FLASH_UNCONFIRMED_BALLS
            carried.locked = carried.seenFrames >= TRACKING_CONFIRM_FRAMES;
#else
            carried.locked = true;
#endif
#endif

            updatedBalls[i] = carried;
            occupied[i] = true;
            continue;
        }

        carried.occlusionHeld = false;
        carried.occlusionFrames = 0;
        carried.occlusionRecoveryFrames = 0;
        carried.occlusionRecoveryStartSec = -1.0;

        int allowedLostRefreshes =
            carried.seenFrames >= TRACKING_CONFIRM_FRAMES
                ? TRACKING_LOCKED_LOST_REFRESHES_BEFORE_REMOVE
                : TRACKING_UNCONFIRMED_LOST_REFRESHES_BEFORE_REMOVE;

        if (changedSinceLastDetection)
            allowedLostRefreshes = 0;

        if (carried.lostFrames > allowedLostRefreshes)
        {
            registerLostBallPocketCandidate(oldBalls[i], i);
            continue;
        }

#if ENHANCED_VISUALS
#if TRACKING_FLASH_UNCONFIRMED_BALLS
        carried.locked = carried.seenFrames >= TRACKING_CONFIRM_FRAMES;
#else
        carried.locked = true;
#endif
#endif

        updatedBalls[i] = carried;
        occupied[i] = true;
        activeCount++;
    }

    Ball_info = updatedBalls;

#if SHOW_GRAY_WINDOW
    if (!areDebugWindowsHidden())
        imshow("Gray", brightGray);
#endif

    return true;
}

#if DETECTION_MODE != 0
static YoloDetector& getSharedYoloDetector()
{
    static YoloDetector detector;
    static bool attemptedLoad = false;
    static bool loaded = false;

    if (!attemptedLoad)
    {
        attemptedLoad = true;
        loaded = detector.load(YOLO_MODEL_PATH);

#if YOLO_CONSOLE_OUTPUT
        if (!loaded)
            std::cerr << "YOLO detector failed to load." << std::endl;
#endif
    }

    return detector;
}

static bool isSharedYoloDetectorLoaded()
{
    YoloDetector& detector = getSharedYoloDetector();
    return detector.loaded();
}

static void enforceMaxTracked(array<BallInfo, MAX_BALL_NUMBER>& Ball_info, int ballsInGame)
{
    int tracked = countTracked(Ball_info);

    while (tracked > ballsInGame)
    {
        int removeIndex = -1;
        float lowestConfidence = numeric_limits<float>::max();

        for (int i = 0; i < MAX_BALL_NUMBER; ++i)
        {
            if (!Ball_info[i].tracked)
                continue;

#if OCCLUSION_PROTECTION
            // Yellow/orange occlusion-memory balls are not active detections;
            // never delete them as part of max-visible-ball cleanup.
            if (isOcclusionProtectionEnabled() && Ball_info[i].occlusionHeld)
                continue;
#endif

            float confidence = Ball_info[i].yoloConfidence > 0.0f ? Ball_info[i].yoloConfidence : 1.0f;

            if (confidence < lowestConfidence)
            {
                lowestConfidence = confidence;
                removeIndex = i;
            }
        }

        if (removeIndex < 0)
            return;

        Ball_info[removeIndex] = BallInfo{};
        tracked--;
    }
}

static bool refineYoloDetectionWithLocalHough(
    const Mat& frame,
    const YoloDetection& detection,
    Point& refinedCenter,
    int& refinedRadius)
{
    refinedCenter = detection.center;
    refinedRadius = max(1, getYoloBallRadius());

    if (frame.empty())
        return false;

    int expectedRadius = max(1, getYoloBallRadius());
    int roiRadius = max(expectedRadius * 3, 36);

    Rect frameRect(0, 0, frame.cols, frame.rows);
    Rect roi(
        detection.center.x - roiRadius,
        detection.center.y - roiRadius,
        roiRadius * 2,
        roiRadius * 2
    );

    roi &= frameRect;

    if (roi.width < expectedRadius * 2 || roi.height < expectedRadius * 2)
        return false;

    Mat patch = frame(roi);
    Mat gray;
    cvtColor(patch, gray, COLOR_BGR2GRAY);
    GaussianBlur(gray, gray, Size(9, 9), 2);

    vector<Vec3f> circles;
    HoughCircles(
        gray,
        circles,
        HOUGH_GRADIENT,
        1,
        max(1, expectedRadius),
        max(1, EDGE),
        max(8, ACCUM - 12),
        max(1, expectedRadius - 8),
        expectedRadius + 8
    );

    Point localTarget(detection.center.x - roi.x, detection.center.y - roi.y);
    double bestDistance = numeric_limits<double>::max();
    Vec3f bestCircle;
    bool found = false;

    for (const Vec3f& circleCandidate : circles)
    {
        Point localCenter(cvRound(circleCandidate[0]), cvRound(circleCandidate[1]));
        int dx = localCenter.x - localTarget.x;
        int dy = localCenter.y - localTarget.y;
        double distance = sqrt(static_cast<double>(dx * dx + dy * dy));

        if (distance <= expectedRadius * 1.25 && distance < bestDistance)
        {
            bestDistance = distance;
            bestCircle = circleCandidate;
            found = true;
        }
    }

    if (!found)
        return false;

    refinedCenter = Point(
        roi.x + cvRound(bestCircle[0]),
        roi.y + cvRound(bestCircle[1])
    );
    refinedRadius = cvRound(bestCircle[2]);
    refinedRadius = max(MIN_RADIUS, min(MAX_RADIUS, refinedRadius));

    return true;
}

static vector<YoloDetection> selectYoloDetectionsForCurrentConfidence(
    const vector<YoloDetection>& detections,
    const array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int ballsInGame)
{
    if (!getYoloAutoConfidenceEnabled())
    {
        int confidencePercent = getYoloConfidencePercent();
        setLastYoloConfidencePercent(confidencePercent);
        float threshold = confidencePercent / 100.0f;
        vector<YoloDetection> selected;
        for (const YoloDetection& det : detections)
        {
            if (det.confidence >= threshold)
                selected.push_back(det);
        }
        return selected;
    }

    vector<YoloDetection> best;
    int bestConfidencePercent = getYoloAutoConfidenceMinPercent();
    int targetDetections = max(1, min(ballsInGame, MAX_BALL_NUMBER));

    for (int confidencePercent = getYoloAutoConfidenceStartPercent();
         confidencePercent >= getYoloAutoConfidenceMinPercent();
         confidencePercent -= getYoloAutoConfidenceStepPercent())
    {
        float threshold = confidencePercent / 100.0f;
        vector<YoloDetection> current;
        for (const YoloDetection& det : detections)
        {
            if (det.confidence < threshold)
                continue;

            current.push_back(det);
        }

        best = current;
        bestConfidencePercent = confidencePercent;

        if (static_cast<int>(current.size()) >= targetDetections)
            break;
    }

    setLastYoloConfidencePercent(bestConfidencePercent);
    return best;
}

static vector<YoloDetection> runYoloOnce(YoloDetector& detector, const Mat& frame)
{
    int confidencePercent = getYoloAutoConfidenceEnabled()
        ? getYoloAutoConfidenceMinPercent()
        : getYoloConfidencePercent();

    float confidence = max(0, confidencePercent) / 100.0f;
    return detector.detect(frame, confidence);
}

static int findBestYoloMatch(
    const array<BallInfo, MAX_BALL_NUMBER>& oldBalls,
    const array<bool, MAX_BALL_NUMBER>& usedOld,
    Point center,
    int radius)
{
    int bestIndex = -1;
    double bestDistance = numeric_limits<double>::max();

    for (int i = 0; i < MAX_BALL_NUMBER; ++i)
    {
        if (usedOld[i] || !oldBalls[i].tracked)
            continue;

#if OCCLUSION_PROTECTION
        // Covered/waiting balls relink only through the explicit orange relink pass,
        // not through normal distance matching. This keeps occlusion behavior single-path.
        if (isOcclusionProtectionEnabled() && oldBalls[i].occlusionHeld)
            continue;
#endif

        // Confirmed/lost balls get a slightly wider matching gate so a ball that
        // YOLO sees only intermittently re-attaches to the old track instead of
        // being created as a new flickering track.
        double maxDistance = max(1.0, radius * 2.2);
        if (oldBalls[i].seenFrames >= TRACKING_CONFIRM_FRAMES || oldBalls[i].lostFrames > 0)
            maxDistance = max(maxDistance, radius * 3.2);

        int dx = center.x - oldBalls[i].x;
        int dy = center.y - oldBalls[i].y;
        double distance = sqrt(static_cast<double>(dx * dx + dy * dy));

        if (distance <= maxDistance && distance < bestDistance)
        {
            bestDistance = distance;
            bestIndex = i;
        }
    }

    return bestIndex;
}

static Point smoothLockedYoloCenter(const BallInfo& oldBall, Point detectedCenter, BallInfo& updatedBall)
{
    if (oldBall.seenFrames < TRACKING_CONFIRM_FRAMES)
    {
        updatedBall.pendingCenterX = 0;
        updatedBall.pendingCenterY = 0;
        updatedBall.pendingCenterFrames = 0;
        return detectedCenter;
    }

    int dx = detectedCenter.x - oldBall.x;
    int dy = detectedCenter.y - oldBall.y;
    double distance = sqrt(static_cast<double>(dx * dx + dy * dy));
    const int trackingDeadzonePx = getYoloTrackingDeadzonePx();

#if TRACKING_CENTER_UPDATE_MODE == 0
    // Mode 0: simple WigglePx deadzone.
    // A matched locked ball ignores tiny YOLO center changes no matter what the
    // local pixels did. This is the most predictable anti-jitter mode.
    if (distance <= trackingDeadzonePx)
    {
        updatedBall.pendingCenterX = 0;
        updatedBall.pendingCenterY = 0;
        updatedBall.pendingCenterFrames = 0;
        return Point(oldBall.x, oldBall.y);
    }
#else
    // Mode 1: frameChanged/ROI-gated tiny updates.
    // If YOLO reports a small shift but the ball's ROI did not change, treat it
    // as detector jitter and keep the locked center. If the ROI did change, let
    // the normal recenter confirmation below decide whether to move.
    if (!oldBall.roiChanged && distance <= trackingDeadzonePx)
    {
        updatedBall.pendingCenterX = 0;
        updatedBall.pendingCenterY = 0;
        updatedBall.pendingCenterFrames = 0;
        return Point(oldBall.x, oldBall.y);
    }
#endif

    if (distance >= TRACKING_FAST_MOVE_DISTANCE_PX)
    {
        updatedBall.pendingCenterX = 0;
        updatedBall.pendingCenterY = 0;
        updatedBall.pendingCenterFrames = 0;
        return detectedCenter;
    }

    int pendingDx = detectedCenter.x - oldBall.pendingCenterX;
    int pendingDy = detectedCenter.y - oldBall.pendingCenterY;
    double pendingDistance = sqrt(static_cast<double>(pendingDx * pendingDx + pendingDy * pendingDy));

    bool samePendingCorrection =
        oldBall.pendingCenterFrames > 0 &&
        pendingDistance <= TRACKING_RECENTER_CANDIDATE_TOLERANCE_PX;

    if (samePendingCorrection)
    {
        updatedBall.pendingCenterX = detectedCenter.x;
        updatedBall.pendingCenterY = detectedCenter.y;
        updatedBall.pendingCenterFrames = oldBall.pendingCenterFrames + 1;
    }
    else
    {
        updatedBall.pendingCenterX = detectedCenter.x;
        updatedBall.pendingCenterY = detectedCenter.y;
        updatedBall.pendingCenterFrames = 1;
    }

    // Very small but consistent offset: correct it after confirmation.
    // This keeps normal jitter frozen, but fixes stale centers without pressing R.
    if (distance <= TRACKING_LOCKED_POSITION_HOLD_PX)
    {
        if (updatedBall.pendingCenterFrames >= TRACKING_RECENTER_CONFIRM_FRAMES)
        {
            updatedBall.pendingCenterX = 0;
            updatedBall.pendingCenterY = 0;
            updatedBall.pendingCenterFrames = 0;
            return detectedCenter;
        }

        return Point(oldBall.x, oldBall.y);
    }

    if (updatedBall.pendingCenterFrames >= TRACKING_RECENTER_CONFIRM_FRAMES)
    {
        updatedBall.pendingCenterX = 0;
        updatedBall.pendingCenterY = 0;
        updatedBall.pendingCenterFrames = 0;
        return detectedCenter;
    }

    double alpha = TRACKING_POSITION_SMOOTHING_ALPHA_X100 / 100.0;

    return Point(
        cvRound(oldBall.x * (1.0 - alpha) + detectedCenter.x * alpha),
        cvRound(oldBall.y * (1.0 - alpha) + detectedCenter.y * alpha)
    );
}

static void prepareUpdatedBallFromYolo(
    BallInfo& outBall,
    const BallInfo* matchedOldBall,
    Point center,
    int radius,
    float confidence)
{
    if (matchedOldBall)
    {
        outBall = *matchedOldBall;
        Point smoothedCenter = smoothLockedYoloCenter(*matchedOldBall, center, outBall);
        outBall.prevX = matchedOldBall->x;
        outBall.prevY = matchedOldBall->y;
        outBall.hasPreviousPosition = true;
        outBall.seenFrames = matchedOldBall->seenFrames + 1;
        outBall.roiChanged = false;
        outBall.roiChangedSinceLastDetection = false;
        outBall.occlusionHeld = false;
        outBall.occlusionFrames = 0;
        outBall.occlusionRecoveryFrames = 0;
    outBall.occlusionRecoveryStartSec = -1.0;
        center = smoothedCenter;

        int detectionGap = max(1, matchedOldBall->framesSinceDetection + 1);
        if (matchedOldBall->hasDetectionPosition)
        {
            outBall.velocityX = static_cast<float>(center.x - matchedOldBall->lastDetectionX) / detectionGap;
            outBall.velocityY = static_cast<float>(center.y - matchedOldBall->lastDetectionY) / detectionGap;
        }
        else
        {
            outBall.velocityX = 0.0f;
            outBall.velocityY = 0.0f;
        }
        outBall.lastDetectionX = center.x;
        outBall.lastDetectionY = center.y;
        outBall.hasDetectionPosition = true;
        outBall.framesSinceDetection = 0;
        outBall.predictionFrames = 0;

        int movedDx = center.x - matchedOldBall->x;
        int movedDy = center.y - matchedOldBall->y;
        const int trackingDeadzonePx = getYoloTrackingDeadzonePx();
        if (movedDx * movedDx + movedDy * movedDy > trackingDeadzonePx * trackingDeadzonePx)
            outBall.needsInfoUpdate = true;
    }
    else
    {
        outBall = BallInfo{};
        outBall.prevX = center.x;
        outBall.prevY = center.y;
        outBall.hasPreviousPosition = false;
        outBall.lastDetectionX = center.x;
        outBall.lastDetectionY = center.y;
        outBall.hasDetectionPosition = true;
        outBall.velocityX = 0.0f;
        outBall.velocityY = 0.0f;
        outBall.framesSinceDetection = 0;
        outBall.predictionFrames = 0;
        outBall.seenFrames = 1;
        outBall.roiChanged = true;
        outBall.roiChangedSinceLastDetection = false;
        outBall.occlusionHeld = false;
        outBall.occlusionFrames = 0;
        outBall.occlusionRecoveryFrames = 0;
    outBall.occlusionRecoveryStartSec = -1.0;
        outBall.pendingCenterX = 0;
        outBall.pendingCenterY = 0;
        outBall.pendingCenterFrames = 0;
        outBall.needsInfoUpdate = true;

#if COLOR_DETECTION
        clearBallColor(outBall);
#endif

#if TYPE_DETECTION
        outBall.type = BallType::Unknown;
        outBall.whitePercent = 0.0;
        outBall.cueWhitePercent = 0.0;
#endif
    }

    outBall.x = center.x;
    outBall.y = center.y;
    outBall.r = radius;
    outBall.lastDetectionX = center.x;
    outBall.lastDetectionY = center.y;
    outBall.hasDetectionPosition = true;
    outBall.framesSinceDetection = 0;
    outBall.predictionFrames = 0;
    outBall.yoloConfidence = confidence;
    outBall.tracked = true;
    outBall.lostFrames = 0;

#if ENHANCED_VISUALS
#if TRACKING_FLASH_UNCONFIRMED_BALLS
    outBall.locked = outBall.seenFrames >= TRACKING_CONFIRM_FRAMES;
#else
    outBall.locked = true;
#endif
#endif
}



static bool addYoloDetections(
    const Mat& validationFrame,
    const vector<YoloDetection>& detections,
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int ballsInGame)
{
    array<BallInfo, MAX_BALL_NUMBER> oldBalls = Ball_info;
    array<BallInfo, MAX_BALL_NUMBER> updatedBalls{};
    array<bool, MAX_BALL_NUMBER> usedOld{};
    array<bool, MAX_BALL_NUMBER> occupied{};

    Mat edgeConnectedMotionMask;
#if OCCLUSION_PROTECTION
    buildEdgeConnectedMotionMask(gLastDetectorRoiFrame, validationFrame, edgeConnectedMotionMask);
    gEdgeConnectedMotionMask = edgeConnectedMotionMask.clone();
#endif

    int activeCount = 0;
    int targetCount = max(0, min(ballsInGame, MAX_BALL_NUMBER));

    vector<DetectorCandidate> candidates;
    candidates.reserve(detections.size());

    for (const YoloDetection& detection : detections)
    {
        Point candidateCenter = detection.center;
        int candidateRadius = max(1, getYoloBallRadius());
        bool refinedByHough = false;
        bool tryLocalHough = getYoloLocalHoughConfirmEnabled();

        if (tryLocalHough)
        {
            refinedByHough = refineYoloDetectionWithLocalHough(
                validationFrame,
                detection,
                candidateCenter,
                candidateRadius
            );
        }

        if (tryLocalHough && !refinedByHough)
            continue;

        if (!isBallAcceptedByTableMaskWithPocketRecovery(candidateCenter, candidateRadius, validationFrame.size()))
            continue;

        DetectorCandidate candidate;
        candidate.center = candidateCenter;
        candidate.radius = candidateRadius;
        candidate.confidence = detection.confidence;
        candidate.insideOcclusionMask = candidateInsideOcclusionNoiseMask(oldBalls, usedOld, edgeConnectedMotionMask, candidateCenter, candidateRadius);
        candidates.push_back(candidate);
    }

    auto writeYoloCandidate = [&](int targetSlot, const BallInfo* matchedOldBall, DetectorCandidate& candidate) -> bool
    {
        if (targetSlot < 0 || occupied[targetSlot])
            return false;

        prepareUpdatedBallFromYolo(
            updatedBalls[targetSlot],
            matchedOldBall,
            candidate.center,
            candidate.radius,
            candidate.confidence
        );

        occupied[targetSlot] = true;
        candidate.assigned = true;
        activeCount++;
        return true;
    };

    // Pass 1: normal tracked balls take their own detections first.
    // Orange/waiting balls are intentionally skipped by findBestYoloMatch().
    for (DetectorCandidate& candidate : candidates)
    {
        if (activeCount >= targetCount || candidate.assigned || candidate.insideOcclusionMask)
            continue;

        int oldIndex = findBestYoloMatch(oldBalls, usedOld, candidate.center, candidate.radius);
        if (oldIndex < 0 || usedOld[oldIndex])
            continue;

        usedOld[oldIndex] = true;
        writeYoloCandidate(oldIndex, &oldBalls[oldIndex], candidate);
    }

    // Pass 2: orange/waiting balls relink only to leftover detections that were
    // not already used by normal balls. This prevents a removed covered ball
    // from stealing some other already-tracked ball.
    vector<int> waitingRelinkAssignment = assignWaitingOcclusionRelinks(oldBalls, usedOld, candidates, edgeConnectedMotionMask);
    for (int candidateIndex = 0; candidateIndex < static_cast<int>(candidates.size()); ++candidateIndex)
    {
        if (activeCount >= targetCount)
            break;

        DetectorCandidate& candidate = candidates[candidateIndex];
        int oldIndex = waitingRelinkAssignment[candidateIndex];
        if (candidate.assigned || candidate.insideOcclusionMask || oldIndex < 0 || usedOld[oldIndex])
            continue;

        usedOld[oldIndex] = true;
        writeYoloCandidate(oldIndex, &oldBalls[oldIndex], candidate);
    }

    // Pass 3: only remaining detections may create/replace normal slots.
    for (DetectorCandidate& candidate : candidates)
    {
        if (activeCount >= targetCount || candidate.assigned || candidate.insideOcclusionMask)
            continue;

        int targetSlot = findFreeUpdatedSlot(oldBalls, occupied, usedOld, &edgeConnectedMotionMask);

        // Replacing a stale old slot with a new detection: register the old
        // track for pocket logic before overwriting that slot.
        if (targetSlot >= 0 && oldBalls[targetSlot].tracked && !usedOld[targetSlot])
        {
            registerLostBallPocketCandidate(oldBalls[targetSlot], targetSlot);
            usedOld[targetSlot] = true;
        }

        writeYoloCandidate(targetSlot, nullptr, candidate);
    }

    for (int i = 0; i < MAX_BALL_NUMBER; ++i)
    {
        if (usedOld[i] || occupied[i] || !oldBalls[i].tracked)
            continue;

        BallInfo carried = oldBalls[i];
        bool changedSinceLastDetection = carried.roiChangedSinceLastDetection;

        // Always age unmatched YOLO tracks. The frame-change test decides how
        // quickly they expire: changed old ROIs are stale and are removed at the
        // first missed detector refresh; unchanged old ROIs get the normal short
        // grace period for YOLO flicker. This prevents indefinite ghost balls.
        carried.lostFrames++;

        if (canOcclusionHoldOldBall(oldBalls[i], i, changedSinceLastDetection, &edgeConnectedMotionMask))
        {
            bool maskCoversOldPosition = oldBallOverlapsOcclusionMask(oldBalls[i], &edgeConnectedMotionMask);
            carried.occlusionHeld = true;
            carried.occlusionFrames = oldBalls[i].occlusionFrames + 1;
            if (maskCoversOldPosition)
            {
                carried.occlusionRecoveryFrames = 0;
                carried.occlusionRecoveryStartSec = -1.0;
            }
            else
            {
                carried.occlusionRecoveryFrames = oldBalls[i].occlusionRecoveryFrames + 1;
                carried.occlusionRecoveryStartSec = oldBalls[i].occlusionRecoveryStartSec >= 0.0
                    ? oldBalls[i].occlusionRecoveryStartSec
                    : currentSeconds();
            }
            carried.roiChanged = true;
            carried.needsInfoUpdate = false;

#if ENHANCED_VISUALS
#if TRACKING_FLASH_UNCONFIRMED_BALLS
            carried.locked = carried.seenFrames >= TRACKING_CONFIRM_FRAMES;
#else
            carried.locked = true;
#endif
#endif

            updatedBalls[i] = carried;
            occupied[i] = true;
            continue;
        }

        carried.occlusionHeld = false;
        carried.occlusionFrames = 0;
        carried.occlusionRecoveryFrames = 0;
        carried.occlusionRecoveryStartSec = -1.0;

#if TRACKING_STATIC_CONFIRM_UNMATCHED
        if (!changedSinceLastDetection && carried.seenFrames < TRACKING_CONFIRM_FRAMES)
            carried.seenFrames++;
#endif

        int allowedLostRefreshes =
            carried.seenFrames >= TRACKING_CONFIRM_FRAMES
                ? TRACKING_LOCKED_LOST_REFRESHES_BEFORE_REMOVE
                : TRACKING_UNCONFIRMED_LOST_REFRESHES_BEFORE_REMOVE;

        if (changedSinceLastDetection)
            allowedLostRefreshes = 0;

        if (carried.lostFrames > allowedLostRefreshes)
        {
            registerLostBallPocketCandidate(oldBalls[i], i);
            continue;
        }

#if ENHANCED_VISUALS
#if TRACKING_FLASH_UNCONFIRMED_BALLS
        carried.locked = carried.seenFrames >= TRACKING_CONFIRM_FRAMES;
#else
        carried.locked = true;
#endif
#endif

        updatedBalls[i] = carried;
        occupied[i] = true;
        activeCount++;
    }

    Ball_info = updatedBalls;
    return true;
}



#if YOLO_ASYNC_DETECTION
struct AsyncYoloResult
{
    int generation = 0;
    Mat sourceFrame;
    vector<YoloDetection> detections;
};

static future<AsyncYoloResult> gYoloFuture;
static int gYoloCooldown = 0;
static atomic<int> gYoloGeneration{0};
static atomic<bool> gYoloForceRequest{false};

void invalidatePendingYoloDetections()
{
    gYoloGeneration.fetch_add(1);
}

void requestYoloDetectionNow()
{
    gYoloForceRequest.store(true);
}

static bool pollAsyncYolo(
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int ballsInGame,
    int motionThreshold,
    Mat* detectorInfoFrame)
{
    if (!gYoloFuture.valid())
        return false;

    if (gYoloFuture.wait_for(chrono::milliseconds(0)) != future_status::ready)
        return false;

    AsyncYoloResult result = gYoloFuture.get();

    if (result.generation != gYoloGeneration.load() || result.sourceFrame.empty())
        return false;

    updateRoiChangesSinceLastDetection(Ball_info, result.sourceFrame, motionThreshold);
    vector<YoloDetection> selected = selectYoloDetectionsForCurrentConfidence(result.detections, Ball_info, ballsInGame);
    bool applied = addYoloDetections(result.sourceFrame, selected, Ball_info, ballsInGame);
    rememberDetectorRoiFrame(result.sourceFrame);

    if (detectorInfoFrame)
        *detectorInfoFrame = result.sourceFrame.clone();

    return applied;
}

static void launchAsyncYoloIfNeeded(const Mat& frame, bool shouldLaunch, int cooldownFrames)
{
    if (!shouldLaunch)
        return;

    if (gYoloFuture.valid())
        return;

    if (gYoloCooldown > 0)
    {
        gYoloCooldown--;
        return;
    }

    Mat frameCopy = frame.clone();
    int generation = gYoloGeneration.load();

    gYoloFuture = async(launch::async, [frameCopy, generation]()
    {
        YoloDetector& detector = getSharedYoloDetector();
        if (!detector.loaded())
            return AsyncYoloResult{generation, frameCopy, {}};

        return AsyncYoloResult{generation, frameCopy, runYoloOnce(detector, frameCopy)};
    });

    gYoloCooldown = max(1, cooldownFrames);
}
#else
void invalidatePendingYoloDetections()
{
}

void requestYoloDetectionNow()
{
}
#endif
#endif

#if DETECTION_MODE == 0
void invalidatePendingYoloDetections()
{
}

void requestYoloDetectionNow()
{
}
#endif

bool detectBalls(
    const Mat& trackingFrame,
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int ballsInGame,
    int minDist,
    int edge,
    int accum,
    int minRadius,
    int maxRadius,
    int beta,
    int alpha,
    int motionThreshold,
    Mat* detectorInfoFrame)
{
    if (detectorInfoFrame)
        detectorInfoFrame->release();

#if DETECTION_MODE == 1
#if YOLO_ASYNC_DETECTION
    if (!isSharedYoloDetectorLoaded())
    {
#if YOLO_ALLOW_HOUGH_FALLBACK
#if YOLO_CONSOLE_OUTPUT
        static bool printedAsyncFallbackMessage = false;
        if (!printedAsyncFallbackMessage)
        {
            cerr << "YOLO unavailable. Falling back to Hough detection." << endl;
            printedAsyncFallbackMessage = true;
        }
#endif
        updateRoiChangesSinceLastDetection(Ball_info, trackingFrame, motionThreshold);
        bool applied = detectBallsHoughImpl(trackingFrame, Ball_info, ballsInGame, minDist, edge, accum, minRadius, maxRadius, beta, alpha);
        rememberDetectorRoiFrame(trackingFrame);
        if (detectorInfoFrame)
            *detectorInfoFrame = trackingFrame.clone();
        return applied;
#else
        return false;
#endif
    }

    bool applied = pollAsyncYolo(Ball_info, ballsInGame, motionThreshold, detectorInfoFrame);

    int missingCount = max(0, ballsInGame - countTracked(Ball_info));
    bool forced = gYoloForceRequest.exchange(false);
    bool shouldLaunch = forced || (missingCount > 0 && getYoloRunWhenBallsMissingEnabled());
    launchAsyncYoloIfNeeded(trackingFrame, shouldLaunch, getYoloCooldownFrames());

    return applied;
#else
    if (isSharedYoloDetectorLoaded())
    {
        YoloDetector& detector = getSharedYoloDetector();
        updateRoiChangesSinceLastDetection(Ball_info, trackingFrame, motionThreshold);
        vector<YoloDetection> detections = runYoloOnce(detector, trackingFrame);
        vector<YoloDetection> selected = selectYoloDetectionsForCurrentConfidence(detections, Ball_info, ballsInGame);
        bool applied = addYoloDetections(trackingFrame, selected, Ball_info, ballsInGame);
        rememberDetectorRoiFrame(trackingFrame);
        if (detectorInfoFrame)
            *detectorInfoFrame = trackingFrame.clone();
        return applied;
    }

#if YOLO_ALLOW_HOUGH_FALLBACK
#if YOLO_CONSOLE_OUTPUT
    cerr << "YOLO unavailable. Falling back to Hough detection." << endl;
#endif
    updateRoiChangesSinceLastDetection(Ball_info, trackingFrame, motionThreshold);
    bool applied = detectBallsHoughImpl(trackingFrame, Ball_info, ballsInGame, minDist, edge, accum, minRadius, maxRadius, beta, alpha);
    rememberDetectorRoiFrame(trackingFrame);
    if (detectorInfoFrame)
        *detectorInfoFrame = trackingFrame.clone();
    return applied;
#else
    return false;
#endif
#endif
#else
    updateRoiChangesSinceLastDetection(Ball_info, trackingFrame, motionThreshold);
    bool applied = detectBallsHoughImpl(trackingFrame, Ball_info, ballsInGame, minDist, edge, accum, minRadius, maxRadius, beta, alpha);
    rememberDetectorRoiFrame(trackingFrame);
    if (detectorInfoFrame)
        *detectorInfoFrame = trackingFrame.clone();
    return applied;
#endif
}
