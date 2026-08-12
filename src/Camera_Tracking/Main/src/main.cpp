#include "config.h"
#include "tracking_publisher.h"
#include "tracking_info.h"
#include "ball_tracking.h"
#include "color_tracking.h"
#include "type_tracking.h"
#include "pocket_detection.h"
#include "display.h"
#include "setup.h"
#include "input_controls.h"
#include "yolo_detector.h"
#include "table_mask.h"
#include "yolo_controls.h"
#include "config_writer.h"
#include "window_loadout.h"
#if CUE_DETECTION
#include "CueDetector.h"
#endif

#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>

#include <iostream>
#include <array>
#include <algorithm>
#include <vector>
#include <chrono>
#include <string>

using namespace cv;
using namespace std;

static vector<BallData> buildBallDataList(const array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
    vector<BallData> ballDataList;

#if TRACKING_PUBLISHER
    for (const BallInfo& ball : Ball_info)
    {
        if (!ball.tracked)
            continue;

        BallData data;

#if COLOR_DETECTION
        data.colour = ballColorToString(ball.color);
#else
        data.colour = "Unknown";
#endif

#if TYPE_DETECTION
        data.type = ballTypeToString(ball.type);
#else
        data.type = "Unknown";
#endif

        data.label = getBallLabel(ball);

        if (data.label.empty())
            data.label = "Unknown";

        data.x = static_cast<float>(ball.x) / CAMERA_WIDTH;
        data.y = static_cast<float>(ball.y) / CAMERA_HEIGHT;

        ballDataList.push_back(data);
    }
#endif

    return ballDataList;
}


static bool ballNeedsInformationUpdate(const BallInfo& ball)
{
#if !COLOR_DETECTION && !TYPE_DETECTION
    return false;
#else
    if (!ball.tracked || ball.needsInfoUpdate)
        return ball.tracked;

#if COLOR_DETECTION
    if (ball.color == BallColor::Unknown)
        return true;
#endif

#if TYPE_DETECTION
#if COLOR_DETECTION
    if (ball.color != BallColor::Unknown &&
        ball.color != BallColor::Black &&
        ball.color != BallColor::White &&
        ball.type == BallType::Unknown)
    {
        return true;
    }
#else
    if (ball.type == BallType::Unknown)
        return true;
#endif
#endif

    return false;
#endif
}

static bool hasPendingBallInformation(const array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
    for (const BallInfo& ball : Ball_info)
    {
        if (ballNeedsInformationUpdate(ball))
            return true;
    }

    return false;
}

static bool ballInformationComplete(const BallInfo& ball)
{
    if (!ball.tracked)
        return true;

#if COLOR_DETECTION
    if (ball.color == BallColor::Unknown)
        return false;
#endif

#if TYPE_DETECTION
#if COLOR_DETECTION
    if (ball.color != BallColor::Unknown &&
        ball.color != BallColor::Black &&
        ball.color != BallColor::White &&
        ball.type == BallType::Unknown)
    {
        return false;
    }
#else
    if (ball.type == BallType::Unknown)
        return false;
#endif
#endif

    return true;
}

static vector<PocketEventData> buildPocketEventDataList(const vector<PocketEvent>& pocketEvents)
{
    vector<PocketEventData> pocketEventDataList;

#if TRACKING_PUBLISHER
    for (const PocketEvent& event : pocketEvents)
    {
        PocketEventData data;
        data.pocketIndex = event.pocketIndex;
        data.colour = event.label;

        if (data.colour.empty())
            data.colour = "Unknown";

        pocketEventDataList.push_back(data);
    }
#endif

    return pocketEventDataList;
}


#if CUE_DETECTION
static void drawCachedCueOverlay(cv::Mat& frame, const CueState& state, bool isGreen)
{
    if (frame.empty())
        return;

    if (state.detected)
    {
        cv::line(frame, state.p1, state.p2, cv::Scalar(0, 255, 0), 3, cv::LINE_AA);
        
        // Highlight Rear tape (p1)
        if (!isGreen) {
            cv::circle(frame, state.p1, 8, cv::Scalar(0, 0, 255), -1, cv::LINE_AA); // Red
        } else {
            cv::circle(frame, state.p1, 8, cv::Scalar(0, 255, 0), -1, cv::LINE_AA); // Green
        }
        cv::circle(frame, state.p1, 10, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);
        
        // Highlight Front tape (p2) — Blue dot
        cv::circle(frame, state.p2, 8, cv::Scalar(255, 0, 0), -1, cv::LINE_AA);
        cv::circle(frame, state.p2, 10, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);
        
        // Highlight physical cueTip (Orange circle)
        cv::circle(frame, state.cueTip, 6, cv::Scalar(0, 165, 255), -1, cv::LINE_AA);
        cv::circle(frame, state.cueTip, 8, cv::Scalar(255, 255, 255), 1, cv::LINE_AA);

        const float dashLength = 15.0f;
        const float gapLength = 10.0f;
        const float totalTrajectory = 800.0f;
        for (float i = 0.0f; i < totalTrajectory; i += (dashLength + gapLength))
        {
            cv::Point2f startSegment = state.cueTip + state.direction * i;
            cv::Point2f endSegment = state.cueTip + state.direction * (i + dashLength);
            cv::line(frame, startSegment, endSegment, !isGreen ? cv::Scalar(0, 0, 255) : cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
        }

        // Cached text overlays removed to prevent overlapping and flickering
    }
}
#endif

int main()
{
    int minDist   = MIN_DIST;
    int edge      = EDGE;
    int accum     = ACCUM;
    int minRadius = MIN_RADIUS;
    int maxRadius = MAX_RADIUS;

    int alpha = ALPHA;
    int beta  = BETA;
    int threshold = THRESHOLD;

    bool showTemplate = false;
    bool pauseTracking = false;
    bool trackingEnabled = true;
    bool showPocketMarkers = POCKET_MARKERS_DEFAULT;

    Point rackFront(RACK_FRONT_X, RACK_FRONT_Y);
    Point rackBackCenter(RACK_BACK_CENTER_X, RACK_BACK_CENTER_Y);

    array<BallInfo, MAX_BALL_NUMBER> Ball_info{};
    int ballsInGame = MAX_BALL_NUMBER;

#if DECREASE_BALL_COUNT_ON_POCKET
    bool whiteDetectionPaused = false;
    int previousTrackedCount = 0;
#endif

    VideoCapture cap;

    if (!setupCamera(cap))
        return 1;

#if DETECTION_MODE != 1
    createTrackbars(
        minDist,
        edge,
        accum,
        minRadius,
        maxRadius,
        beta,
        alpha,
        threshold
    );
#endif

#if COLOR_DETECTION && (COLOR_NEAREST_TUNING || (COLOR_FILTER && COLOR_FILTER_TUNING))
    createColorTrackbars();
#endif

#if TYPE_DETECTION && TYPE_TUNING
    createTypeTrackbars();
#endif

#if POCKET_DETECTION && POCKET_TUNING_WINDOW
    createPocketTrackbars();
#endif

#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY && POCKET_CLUSTER_TUNING_WINDOW
    createPocketClusterTrackbars();
#endif

#if TABLE_MASK_TUNING_WINDOW
    createTableMaskTrackbars();
#endif

#if DETECTION_MODE != 0 && YOLO_TUNING_WINDOW
    createYoloTrackbars();
#endif

#if OCCLUSION_PROTECTION && OCCLUSION_TUNING_WINDOW
    createOcclusionTrackbars();
#endif

    initializeWindowLoadout();

    printControls();

    TrackingPublisher publisher;

    Mat prevFrame;
    Mat lastDetectorInfoFrame;
    int frameCounter = 0;

#if CUE_DETECTION
    CueDetector cueDetector;
    enum CueType {
        CUE_NONE,
        CUE_RED_BLUE,
        CUE_GREEN_BLUE
    };
    CueType player1CueType = CUE_NONE;
    CueType player2CueType = CUE_NONE;
    auto lastSeenRed = std::chrono::steady_clock::now() - std::chrono::seconds(10);
    auto lastSeenGreen = std::chrono::steady_clock::now() - std::chrono::seconds(10);
    int activePlayer = 0;
    CombinedCueState lastCombinedState;
#endif

#if DETECTION_MODE != 0
    namedWindow("Ball Detection", WINDOW_NORMAL);
    resizeWindow("Ball Detection", MAIN_WINDOW_WIDTH, MAIN_WINDOW_HEIGHT);
    moveWindow("Ball Detection", MAIN_WINDOW_X, MAIN_WINDOW_Y);
#endif

    while (true)
    {
        frameCounter++;

#if DETECTION_MODE != 1
        readTrackbars(
            minDist,
            edge,
            accum,
            minRadius,
            maxRadius,
            beta,
            alpha,
            threshold
        );
#endif

#if DETECTION_MODE != 0 && YOLO_TUNING_WINDOW
        updateYoloTrackbars();
#if DETECTION_MODE == 1
        threshold = getYoloMotionThreshold();
        for (BallInfo& ball : Ball_info)
        {
            if (ball.tracked)
                ball.r = getYoloBallRadius();
        }
#endif
#if !DECREASE_BALL_COUNT_ON_POCKET
        ballsInGame = getYoloMaxBalls();
#endif
#endif

#if COLOR_DETECTION && COLOR_NEAREST_TUNING
        updateColorTrackbars();
#endif

#if COLOR_DETECTION && COLOR_FILTER && COLOR_FILTER_TUNING
        updateColorFilterTrackbars();
#endif

#if TYPE_DETECTION && TYPE_TUNING
        updateTypeTrackbars();
#endif

#if OCCLUSION_PROTECTION && OCCLUSION_TUNING_WINDOW
        updateOcclusionTrackbars();
#endif

#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY && POCKET_CLUSTER_TUNING_WINDOW
        updatePocketClusterTrackbars();
#endif

        Mat originalFrame;
        cap.read(originalFrame);

        if (originalFrame.empty())
        {
#if SETUP_CONSOLE_OUTPUT
            cout << "Error: Empty frame." << endl;
#endif
            break;
        }



        Mat trackingFrame = originalFrame;


        Mat displayFrame = originalFrame.clone();

        Mat processingFrame;
#if DETECTION_MODE != 0

        processingFrame = originalFrame;
#elif USE_DOWNSCALED_HOUGH
        resize(originalFrame, processingFrame, Size(), HOUGH_DOWNSCALE, HOUGH_DOWNSCALE, INTER_AREA);
#else
        processingFrame = originalFrame;
#endif

#if DETECTION_MODE != 0
        Mat infoFrame = originalFrame;
#else
        Mat infoFrame = processingFrame;
#endif

#if OCCLUSION_PROTECTION
        initializeOcclusionNoiseBackground(processingFrame);
#endif

#if COLOR_DETECTION && COLOR_FILTER
        Mat colorFrame;
#endif

#if DISPLAY_FPS
        double currentFPS = calculateFPS();
#endif

        bool anyFrameChanged = false;
        int checkedBalls = 0;
        vector<PocketEvent> pocketEvents;

        if (!pauseTracking && trackingEnabled)
        {
            updateTrackedBalls(
                prevFrame,
                processingFrame,
                Ball_info,
                threshold,
                checkedBalls,
                anyFrameChanged
            );

#if DETECTION_MODE != 0
            bool autoRefreshDue =
                TRACKING_AUTO_REFRESH_ENABLED &&
                TRACKING_AUTO_REFRESH_FRAMES > 0 &&
                frameCounter % TRACKING_AUTO_REFRESH_FRAMES == 0;

            bool hardResetDue =
                TRACKING_HARD_RESET_EVERY_N_FRAMES > 0 &&
                frameCounter % TRACKING_HARD_RESET_EVERY_N_FRAMES == 0;

            if (hardResetDue)
            {
                resetTracked(Ball_info);
                resetPockets();
                invalidatePendingYoloDetections();
                requestYoloDetectionNow();
            }
            else if (autoRefreshDue)
            {
                requestYoloDetectionNow();
            }

            if (anyFrameChanged)
            {
                if (getYoloRunOnMotionEnabled())
                    requestYoloDetectionNow();
            }

            bool needDetection =
                autoRefreshDue ||
                hardResetDue ||
                (getYoloRunWhenBallsMissingEnabled() && countTracked(Ball_info) < ballsInGame) ||
                (getYoloRunOnMotionEnabled() && anyFrameChanged);
#else
            bool needDetection = countTracked(Ball_info) < ballsInGame;
#endif

            bool detectorUpdated = false;
            Mat detectorInfoFrame;

            bool occlusionPending = hasOcclusionPendingBalls(Ball_info);

            // Normal play still respects DETECT_EVERY_N_FRAMES for FPS.
            // During occlusion recovery, run the detector every frame so an
            // uncovered/orange ball can relink as soon as YOLO sees it.
            if (needDetection && (occlusionPending || frameCounter % DETECT_EVERY_N_FRAMES == 0))
            {
                detectorUpdated = detectBalls(
                    processingFrame,
                    Ball_info,
                    ballsInGame,
                    minDist,
                    edge,
                    accum,
                    minRadius,
                    maxRadius,
                    beta,
                    alpha,
                    threshold,
                    &detectorInfoFrame
                );

                if (detectorUpdated && !detectorInfoFrame.empty())
                    lastDetectorInfoFrame = detectorInfoFrame.clone();
            }

            if (!detectorUpdated)
                updateBetweenDetections(Ball_info);

#if DECREASE_BALL_COUNT_ON_POCKET
            int currentTrackedCount = countTracked(Ball_info);

            if (whiteDetectionPaused && currentTrackedCount > previousTrackedCount)
            {
                whiteDetectionPaused = false;
            }

            previousTrackedCount = currentTrackedCount;
#endif

            bool tableIsActive = anyFrameChanged || needDetection || detectorUpdated;
            bool pendingInfoUpdate = hasPendingBallInformation(Ball_info);
            bool infoWasUpdated = false;
            bool typeWasUpdated = false;

            Mat infoSourceFrame;

            if (!lastDetectorInfoFrame.empty())
                infoSourceFrame = lastDetectorInfoFrame;
            else
                infoSourceFrame = infoFrame;

#if COLOR_DETECTION && COLOR_FILTER
            if (!infoSourceFrame.empty())
            {
                applyColorFilter(infoSourceFrame, colorFrame);

#if SHOW_COLOR_FRAME
                if (!areDebugWindowsHidden())
                    imshow("Color Detection Frame", colorFrame);
#endif
            }
#endif

#if COLOR_DETECTION
#if COLOR_FILTER
            processColorCalibrationClick(colorFrame, Ball_info);
#else
            processColorCalibrationClick(infoSourceFrame, Ball_info);
#endif
#endif

            bool canUpdateInfo = !infoSourceFrame.empty() &&
                (detectorUpdated || pendingInfoUpdate || !SKIP_COLOR_IF_STATIC || !SKIP_TYPE_IF_STATIC);

#if COLOR_DETECTION
            if (canUpdateInfo && (!SKIP_COLOR_IF_STATIC || detectorUpdated || pendingInfoUpdate))
            {
#if COLOR_FILTER
                updateBallColors(colorFrame, Ball_info);
#else
                updateBallColors(infoSourceFrame, Ball_info);
#endif
                infoWasUpdated = true;
            }
#endif

#if TYPE_DETECTION
            if (canUpdateInfo && (!SKIP_TYPE_IF_STATIC || detectorUpdated || pendingInfoUpdate))
            {
#if DECREASE_BALL_COUNT_ON_POCKET
                updateBallTypes(infoSourceFrame, Ball_info, whiteDetectionPaused);
#else
                updateBallTypes(infoSourceFrame, Ball_info, false);
#endif
                infoWasUpdated = true;
                typeWasUpdated = true;
            }
#endif

            if (infoWasUpdated)
            {
                for (BallInfo& ball : Ball_info)
                {
                    if (ball.tracked)
                        ball.needsInfoUpdate = !ballInformationComplete(ball);
                }
            }

#if POCKET_DETECTION
            if (!SKIP_POCKET_IF_STATIC || tableIsActive)
            {
                pocketEvents = updatePockets(Ball_info, ballsInGame);

#if COLOR_DETECTION && COLOR_REMOVE_POCKETED_FROM_POOL
                for (const PocketEvent& event : pocketEvents)
                    registerPocketedColor(event.color);
#endif

#if DECREASE_BALL_COUNT_ON_POCKET && COLOR_DETECTION
                for (const PocketEvent& event : pocketEvents)
                {
                    if (event.color == BallColor::White)
                    {
                        whiteDetectionPaused = true;
                    }
                }
#endif
            }
#endif
        }

        drawTrackedBalls(displayFrame, Ball_info);
        drawTrackedCount(displayFrame, Ball_info, ballsInGame);

#if DISPLAY_MOTION_DETECTION
        drawMotionStatus(
            displayFrame,
            trackingEnabled,
            pauseTracking,
            checkedBalls,
            anyFrameChanged
        );
#endif

        if (showTemplate)
        {
            drawRackTemplate(displayFrame, rackFront, rackBackCenter);
        }

#if POCKET_DETECTION
        if (showPocketMarkers)
        {
            drawPockets(displayFrame);
        }
#endif

        drawTableMaskPreview(displayFrame);

#if SHOW_DEBUG_OVERLAY && COLOR_DETECTION && COLOR_NEAREST_TUNING
        drawColorTuningStatus(displayFrame);
#endif

#if COLOR_DETECTION
        drawColorCalibrationStatus(displayFrame);
#endif

#if SHOW_DEBUG_OVERLAY && TYPE_DETECTION && TYPE_TUNING
        drawTypeTuningStatus(displayFrame);
#endif

#if COLOR_DETECTION && COLOR_NEAREST_MASK_PREVIEW
        showHSVMaskPreview(trackingFrame);
#endif

#if TYPE_DETECTION && TYPE_MASK_PREVIEW
        showTypeMaskPreview(trackingFrame);
#endif

#if OCCLUSION_PROTECTION
        showOcclusionMaskPreview(trackingFrame, Ball_info);
#endif

#if DISPLAY_FPS
        drawFPS(displayFrame, currentFPS);
#endif

#if DETECTION_MODE != 0
        drawYoloDebugOverlay(displayFrame);
#endif


        CueData cueData;
#if CUE_DETECTION
        CombinedCueState combinedState;
        const bool cueRefreshDue = (frameCounter % CUE_PROCESS_EVERY_N_FRAMES) == 0;

        if (cueRefreshDue)
        {
            std::vector<cv::Vec3f> ballExclusions;
            for (const BallInfo& b : Ball_info)
            {
                if (b.tracked && b.r > 0)
                    ballExclusions.emplace_back(static_cast<float>(b.x),
                                                static_cast<float>(b.y),
                                                static_cast<float>(b.r));
            }

            combinedState = cueDetector.processFrame(displayFrame, originalFrame, ballExclusions);
            lastCombinedState = combinedState;
        }
        else
        {
            combinedState = lastCombinedState;
#if CUE_DRAW_CACHED_FRAMES
            drawCachedCueOverlay(displayFrame, combinedState.redBlueCue, false);
            drawCachedCueOverlay(displayFrame, combinedState.greenBlueCue, true);
#endif
        }

        auto now = std::chrono::steady_clock::now();

        // 1. Check direct detection of cues this frame
        if (combinedState.redBlueCue.detected) {
            lastSeenRed = now;
            if (player1CueType == CUE_NONE) {
                player1CueType = CUE_RED_BLUE;
                player2CueType = CUE_GREEN_BLUE;
            }
        }
        if (combinedState.greenBlueCue.detected) {
            lastSeenGreen = now;
            if (player1CueType == CUE_NONE) {
                player1CueType = CUE_GREEN_BLUE;
                player2CueType = CUE_RED_BLUE;
            }
        }

        // 2. Determine if cues are present (within 2.5s mercy window)
        bool redPresent = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastSeenRed).count() < 2500;
        bool greenPresent = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastSeenGreen).count() < 2500;

        // 3. Map cue types to player IDs (1 or 2)
        int redPlayerId = 0;
        int greenPlayerId = 0;
        if (player1CueType == CUE_RED_BLUE) {
            redPlayerId = 1;
            greenPlayerId = 2;
        } else if (player1CueType == CUE_GREEN_BLUE) {
            redPlayerId = 2;
            greenPlayerId = 1;
        }

        // 4. Update the active player
        if (!redPresent && !greenPresent) {
            activePlayer = 0;
        } else if (redPresent && !greenPresent) {
            activePlayer = redPlayerId;
        } else if (!redPresent && greenPresent) {
            activePlayer = greenPlayerId;
        } else {
            // Both are present: keep the current active player if they are still present.
            // If activePlayer was 0, default to the one seen most recently.
            if (activePlayer != redPlayerId && activePlayer != greenPlayerId) {
                if (lastSeenRed >= lastSeenGreen) {
                    activePlayer = redPlayerId;
                } else {
                    activePlayer = greenPlayerId;
                }
            }
        }

        // 5. Populate cueData for active player
        cueData.player = activePlayer;
        if (activePlayer == redPlayerId) {
            cueData.detected = redPresent;
            if (combinedState.redBlueCue.detected) {
                cueData.back_x = combinedState.redBlueCue.rearTape.x / static_cast<float>(CAMERA_WIDTH);
                cueData.back_y = combinedState.redBlueCue.rearTape.y / static_cast<float>(CAMERA_HEIGHT);
                cueData.front_x = combinedState.redBlueCue.blueTape.x / static_cast<float>(CAMERA_WIDTH);
                cueData.front_y = combinedState.redBlueCue.blueTape.y / static_cast<float>(CAMERA_HEIGHT);
                cueData.tip_x = combinedState.redBlueCue.cueTip.x / static_cast<float>(CAMERA_WIDTH);
                cueData.tip_y = combinedState.redBlueCue.cueTip.y / static_cast<float>(CAMERA_HEIGHT);
                cueData.direction_x = combinedState.redBlueCue.direction.x;
                cueData.direction_y = combinedState.redBlueCue.direction.y;
                cueData.angle = static_cast<float>(combinedState.redBlueCue.angle);
                cueData.offset = static_cast<float>(cueDetector.getTipOffset());
            } else {
                cueData.back_x = 0.0f;
                cueData.back_y = 0.0f;
                cueData.front_x = 0.0f;
                cueData.front_y = 0.0f;
                cueData.tip_x = 0.0f;
                cueData.tip_y = 0.0f;
                cueData.direction_x = 0.0f;
                cueData.direction_y = 0.0f;
                cueData.angle = 0.0f;
                cueData.offset = static_cast<float>(cueDetector.getTipOffset());
            }
        } else if (activePlayer == greenPlayerId) {
            cueData.detected = greenPresent;
            if (combinedState.greenBlueCue.detected) {
                cueData.back_x = combinedState.greenBlueCue.rearTape.x / static_cast<float>(CAMERA_WIDTH);
                cueData.back_y = combinedState.greenBlueCue.rearTape.y / static_cast<float>(CAMERA_HEIGHT);
                cueData.front_x = combinedState.greenBlueCue.blueTape.x / static_cast<float>(CAMERA_WIDTH);
                cueData.front_y = combinedState.greenBlueCue.blueTape.y / static_cast<float>(CAMERA_HEIGHT);
                cueData.tip_x = combinedState.greenBlueCue.cueTip.x / static_cast<float>(CAMERA_WIDTH);
                cueData.tip_y = combinedState.greenBlueCue.cueTip.y / static_cast<float>(CAMERA_HEIGHT);
                cueData.direction_x = combinedState.greenBlueCue.direction.x;
                cueData.direction_y = combinedState.greenBlueCue.direction.y;
                cueData.angle = static_cast<float>(combinedState.greenBlueCue.angle);
                cueData.offset = static_cast<float>(cueDetector.getTipOffset());
            } else {
                cueData.back_x = 0.0f;
                cueData.back_y = 0.0f;
                cueData.front_x = 0.0f;
                cueData.front_y = 0.0f;
                cueData.tip_x = 0.0f;
                cueData.tip_y = 0.0f;
                cueData.direction_x = 0.0f;
                cueData.direction_y = 0.0f;
                cueData.angle = 0.0f;
                cueData.offset = static_cast<float>(cueDetector.getTipOffset());
            }
        } else {
            cueData.detected = false;
            cueData.back_x = 0.0f;
            cueData.back_y = 0.0f;
            cueData.front_x = 0.0f;
            cueData.front_y = 0.0f;
            cueData.tip_x = 0.0f;
            cueData.tip_y = 0.0f;
            cueData.direction_x = 0.0f;
            cueData.direction_y = 0.0f;
            cueData.angle = 0.0f;
            cueData.offset = 0.0f;
        }

        // Draw active player text on displayFrame
        if (activePlayer != 0) {
            std::string playerStr = "Active Player: " + std::to_string(activePlayer);
            cv::putText(displayFrame, playerStr, cv::Point(20, 120), 
                        cv::FONT_HERSHEY_DUPLEX, 0.65, cv::Scalar(0, 165, 255), 2);
        }

        // Draw cue status texts on the right side (if DISPLAY_CUE_STATUS_TEXT is enabled)
#if DISPLAY_CUE_STATUS_TEXT
        int cueTextX = std::max(20, displayFrame.cols - 350);
        
        // 1. Red-Blue Cue Status (top-right, Y = 90)
        int redTextY = 90;
        if (combinedState.redBlueCue.detected) {
            cv::putText(displayFrame, "RED/BLUE CUE DETECTED", cv::Point(cueTextX, redTextY),
                        cv::FONT_HERSHEY_DUPLEX, 0.65, cv::Scalar(0, 255, 0), 2);
            cv::putText(displayFrame, "Angle: " + std::to_string(static_cast<int>(combinedState.redBlueCue.angle)) + " deg",
                        cv::Point(cueTextX, redTextY + 28), cv::FONT_HERSHEY_DUPLEX, 0.55, cv::Scalar(255, 255, 255), 1);
            cv::putText(displayFrame, "Tip: (" + std::to_string(static_cast<int>(combinedState.redBlueCue.cueTip.x)) + ", " + std::to_string(static_cast<int>(combinedState.redBlueCue.cueTip.y)) + ")",
                        cv::Point(cueTextX, redTextY + 52), cv::FONT_HERSHEY_DUPLEX, 0.55, cv::Scalar(255, 255, 255), 1);
        } else {
            cv::putText(displayFrame, "RED/BLUE CUE UNDETECTED", cv::Point(cueTextX, redTextY),
                        cv::FONT_HERSHEY_DUPLEX, 0.65, cv::Scalar(0, 0, 255), 2);
        }

        // 2. Green-Blue Cue Status (middle-right, Y = 180)
        int greenTextY = 180;
        if (combinedState.greenBlueCue.detected) {
            cv::putText(displayFrame, "GREEN/BLUE CUE DETECTED", cv::Point(cueTextX, greenTextY),
                        cv::FONT_HERSHEY_DUPLEX, 0.65, cv::Scalar(0, 255, 0), 2);
            cv::putText(displayFrame, "Angle: " + std::to_string(static_cast<int>(combinedState.greenBlueCue.angle)) + " deg",
                        cv::Point(cueTextX, greenTextY + 28), cv::FONT_HERSHEY_DUPLEX, 0.55, cv::Scalar(255, 255, 255), 1);
            cv::putText(displayFrame, "Tip: (" + std::to_string(static_cast<int>(combinedState.greenBlueCue.cueTip.x)) + ", " + std::to_string(static_cast<int>(combinedState.greenBlueCue.cueTip.y)) + ")",
                        cv::Point(cueTextX, greenTextY + 52), cv::FONT_HERSHEY_DUPLEX, 0.55, cv::Scalar(255, 255, 255), 1);
        } else {
            cv::putText(displayFrame, "GREEN/BLUE CUE UNDETECTED", cv::Point(cueTextX, greenTextY),
                        cv::FONT_HERSHEY_DUPLEX, 0.65, cv::Scalar(0, 0, 255), 2);
        }
#endif
#endif

#if TRACKING_PUBLISHER
        if (publisher.isReady())
        {
            publisher.send(
                buildBallDataList(Ball_info),
                buildPocketEventDataList(pocketEvents),
                anyFrameChanged,
                cueData
            );
        }
#endif

        imshow("Ball Detection", displayFrame);
        renderHelpWindowIfVisible();

        prevFrame = processingFrame.clone();

        int key = waitKey(1);
        handleHelpKey(key);
        bool resetTrackedOnlyKey = (key == 'r' || key == 'R');
        bool resetFullGameStateKey = (key == 'x' || key == 'X');

        if (handleInput(
            key,
            showTemplate,
            pauseTracking,
            trackingEnabled,
            showPocketMarkers,
            ballsInGame,
            rackFront,
            rackBackCenter,
            Ball_info
        ))
        {
            break;
        }

        if (resetTrackedOnlyKey || resetFullGameStateKey)
        {
            prevFrame.release();
            lastDetectorInfoFrame.release();
        }

#if OCCLUSION_PROTECTION
        handleOcclusionCalibrationKey(key, processingFrame);
#endif

#if CUE_DETECTION
        if (resetFullGameStateKey)
        {
            cueDetector.resetTracking();
            lastCombinedState = CombinedCueState();
        }

        if (key == 'c' || key == 'C')
        {
            cueDetector.toggleCalibration(!cueDetector.isCalibrationEnabled());
        }

        if (!showTemplate && (key == 's' || key == 'S'))
        {
            cueDetector.toggleSwap();
        }
#endif

        if (key == 'l' || key == 'L')
        {
            toggleWindowLoadout();
        }

#if COLOR_DETECTION
        if (key == 'k' || key == 'K')
        {
            setColorCalibrationEnabled(!isColorCalibrationEnabled());
        }

        if (isColorCalibrationEnabled() && key >= '1' && key <= '9')
        {
            selectColorCalibrationSlot(key - '1');
        }
#endif

        if (key == 'u' || key == 'U')
        {
            vector<TunedConfigValue> tunedValues;

            auto appendValues = [&tunedValues](const vector<TunedConfigValue>& extra)
            {
                tunedValues.insert(tunedValues.end(), extra.begin(), extra.end());
            };

            appendValues(getTableMaskTunedValues());
            appendValues(getPocketTunedValues());
            appendValues(getOcclusionTunedValues());
            appendValues(getYoloTunedValues());
            appendValues(getColorTunedValues());
            appendValues(getTypeTunedValues());

#if DETECTION_MODE != 1
            tunedValues.push_back({ "MIN_DIST", to_string(minDist) });
            tunedValues.push_back({ "EDGE", to_string(edge) });
            tunedValues.push_back({ "ACCUM", to_string(accum) });
            tunedValues.push_back({ "MIN_RADIUS", to_string(minRadius) });
            tunedValues.push_back({ "MAX_RADIUS", to_string(maxRadius) });
            tunedValues.push_back({ "BETA", to_string(beta) });
            tunedValues.push_back({ "ALPHA", to_string(alpha) });
            tunedValues.push_back({ "THRESHOLD", to_string(threshold) });
#endif

            string saveErrorMessage;
            bool savedCleanly = saveTunedValuesToConfigHeader(tunedValues, saveErrorMessage);

            cout << "Saved " << tunedValues.size() << " live-tuned value(s) to config.h"
                 << (savedCleanly ? "." : " (with warnings below; a .bak backup was written first):") << endl;

            if (!saveErrorMessage.empty())
                cout << saveErrorMessage;
        }
    }

    cap.release();
    destroyAllWindows();

    return 0;
}
