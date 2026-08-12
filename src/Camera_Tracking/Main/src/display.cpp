#include "display.h"
#include "ball_tracking.h"
#include "color_tracking.h"
#include "type_tracking.h"
#include "config.h"
#include "yolo_detector.h"
#include "yolo_controls.h"

#include <opencv2/imgproc.hpp>

#include <string>
#include <cmath>
#include <vector>

using namespace cv;
using namespace std;

string getBallLabel(const BallInfo& ball)
{
    string label = "";

#if COLOR_DETECTION
    if (ball.color != BallColor::Unknown)
    {
        label += ballColorToString(ball.color);
    }
#endif

#if TYPE_DETECTION
    if (ball.type != BallType::Unknown)
    {
        if (!label.empty())
            label += " ";

        label += ballTypeToString(ball.type);
    }
#endif

    return label;
}

void drawRackTemplate(Mat& frame, Point front, Point backCenter)
{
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

    for (int row = 0; row < 5; row++)
    {
        double rowCenterX = front.x + dirX * rowSpacing * row;
        double rowCenterY = front.y + dirY * rowSpacing * row;

        for (int col = 0; col <= row; col++)
        {
            double offset = (col - row / 2.0) * colSpacing;

            Point center(
                cvRound(rowCenterX + perpX * offset),
                cvRound(rowCenterY + perpY * offset)
            );

            circle(frame, center, cvRound(radius), Scalar(255, 0, 255), 2);
            circle(frame, center, 3, Scalar(255, 0, 255), -1);
        }
    }

    putText(
        frame,
        "TEMPLATE MODE - align balls, press I to lock rack",
        Point(20, 100),
        FONT_HERSHEY_SIMPLEX,
        0.8,
        Scalar(255, 0, 255),
        OVERLAY_FONT_THICKNESS
    );
}

double calculateFPS()
{
    static int frameCount = 0;
    static double fps = 0.0;
    static int64 lastTick = getTickCount();

    frameCount++;

    if (frameCount >= FPS_UPDATE_INTERVAL)
    {
        int64 currentTick = getTickCount();
        double elapsedTime = (currentTick - lastTick) / getTickFrequency();

        fps = frameCount / elapsedTime;

        frameCount = 0;
        lastTick = currentTick;
    }

    return fps;
}

void drawFPS(Mat& frame, double fps)
{
#if SHOW_DEBUG_OVERLAY
    string fpsText = "FPS: " + to_string(static_cast<int>(fps));

    int baseline = 0;
    Size textSize = getTextSize(
        fpsText,
        FONT_HERSHEY_SIMPLEX,
        1.0,
        2,
        &baseline
    );

    Point position(
        frame.cols - textSize.width - 20,
        40
    );

    putText(
        frame,
        fpsText,
        position,
        FONT_HERSHEY_SIMPLEX,
        1.0,
        Scalar(0, 255, 255),
        OVERLAY_FONT_THICKNESS
    );
#endif
}

void drawTrackedBalls(
    Mat& frame,
    const array<BallInfo, MAX_BALL_NUMBER>& Ball_info
)
{
    for (size_t i = 0; i < Ball_info.size(); i++)
    {
        if (!Ball_info[i].tracked)
            continue;

        Point center(Ball_info[i].x, Ball_info[i].y);
        int radius = Ball_info[i].r;

#if ENHANCED_VISUALS
        Scalar outlineColor = Ball_info[i].locked ? Scalar(0, 0, 255) : Scalar(0, 255, 0);
#else
        Scalar outlineColor = Scalar(0, 255, 0);
#endif

#if OCCLUSION_PROTECTION
        if (Ball_info[i].occlusionHeld)
        {
            // Yellow = currently covered by the occlusion mask.
            // Orange = mask cleared, waiting for re-detection before failsafe delete.
            outlineColor = Ball_info[i].occlusionRecoveryStartSec >= 0.0
                ? Scalar(0, 165, 255)
                : Scalar(0, 255, 255);
        }
#endif

        circle(frame, center, radius, outlineColor, BALL_OUTLINE_THICKNESS);
        circle(frame, center, 3, Scalar(0, 0, 255), -1);

#if DETECTION_MODE != 0 && SHOW_DEBUG_OVERLAY
        if (getYoloConfidenceLabelsEnabled() && Ball_info[i].yoloConfidence > 0.0f)
        {
            string confLabel = to_string(static_cast<int>(Ball_info[i].yoloConfidence * 100.0f + 0.5f)) + "%";
            putText(
                frame,
                confLabel,
                Point(center.x - radius, center.y - radius - CONFIDENCE_LABEL_OFFSET_Y),
                FONT_HERSHEY_SIMPLEX,
                LABEL_FONT_SCALE,
                Scalar(255, 255, 255),
                LABEL_FONT_THICKNESS
            );
        }
#endif

#if COLOR_DETECTION || TYPE_DETECTION
        string label = getBallLabel(Ball_info[i]);

        if (!label.empty())
        {
            putText(
                frame,
                label,
                Point(center.x - radius, center.y - radius - TYPE_COLOR_LABEL_OFFSET_Y),
                FONT_HERSHEY_SIMPLEX,
                LABEL_FONT_SCALE,
                Scalar(0, 255, 0),
                LABEL_FONT_THICKNESS
            );
        }
#endif
    }
}

void drawTrackedCount(
    Mat& frame,
    const array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int ballsInGame
)
{
#if SHOW_DEBUG_OVERLAY && DISPLAY_BALL_COUNT_TEXT
    string countText = "Balls tracked: " + to_string(countTracked(Ball_info)) + " / " + to_string(ballsInGame);

    putText(
        frame,
        countText,
        Point(20, 40),
        FONT_HERSHEY_SIMPLEX,
        1.0,
        Scalar(0, 183, 235),
        OVERLAY_FONT_THICKNESS
    );
#endif
}

void drawMotionStatus(
    Mat& frame,
    bool trackingEnabled,
    bool pauseTracking,
    int checkedBalls,
    bool anyFrameChanged
)
{
#if SHOW_DEBUG_OVERLAY && DISPLAY_MOTION_DETECTION
    string frameChangeText;

    if (!trackingEnabled)
    {
        frameChangeText = "Tracking disabled";
    }
    else if (pauseTracking)
    {
        frameChangeText = "Tracking paused";
    }
    else if (checkedBalls == 0)
    {
        frameChangeText = "Frame check: none";
    }
    else if (anyFrameChanged)
    {

        frameChangeText = "Motion Detected!";
    }
    else
    {

        frameChangeText = "Motion Undetected";
    }

    putText(
        frame,
        frameChangeText,
        Point(20, 80),
        FONT_HERSHEY_SIMPLEX,
        1.0,
        anyFrameChanged ? Scalar(0, 100, 250) : Scalar(0, 250, 100),
        OVERLAY_FONT_THICKNESS
    );
#endif
}


#if DETECTION_MODE != 0
void drawYoloDebugOverlay(Mat& frame)
{
#if SHOW_DEBUG_OVERLAY
    if (isYoloBoxDebugVisible())
    {
        const Scalar orange(0, 140, 255);

        for (const YoloDetection& det : getLastYoloAcceptedDetections())
        {
            rectangle(frame, det.box, orange, 2);
            string label = to_string(static_cast<int>(det.confidence * 100.0f + 0.5f)) + "%";
            putText(frame, label, Point(det.box.x, max(0, det.box.y - 6)), FONT_HERSHEY_SIMPLEX, 0.6, orange, 2);
        }

#if DISPLAY_YOLO_REJECTED_DETECTIONS
        for (const YoloDetection& det : getLastYoloRejectedDetections())
        {
            rectangle(frame, det.box, Scalar(0, 0, 255), 1);
        }
#endif
    }

    int y = 120;

#if DISPLAY_YOLO_INFERENCE_TIME
    putText(frame,
        "YOLO inf: " + to_string(static_cast<int>(getLastYoloInferenceMs())) + " ms",
        Point(20, y), FONT_HERSHEY_SIMPLEX, OVERLAY_FONT_SCALE, Scalar(0, 255, 255), OVERLAY_FONT_THICKNESS);
    y += 35;
#endif

#if DISPLAY_YOLO_GPU_STATUS
    putText(frame,
        string("YOLO: ") + (getLastYoloUsingCuda() ? "CUDA" : "CPU"),
        Point(20, y), FONT_HERSHEY_SIMPLEX, OVERLAY_FONT_SCALE, Scalar(0, 255, 255), OVERLAY_FONT_THICKNESS);
    y += 35;
#endif

#if DISPLAY_YOLO_DETECTION_REASON
    putText(frame,
        string("Boxes: ") + (isYoloBoxDebugVisible() ? "ON" : "OFF") + "  Conf: " + to_string(getLastYoloConfidencePercent()) + "%",
        Point(20, y), FONT_HERSHEY_SIMPLEX, OVERLAY_FONT_SCALE, Scalar(0, 255, 255), OVERLAY_FONT_THICKNESS);
#endif
#endif
}
#endif
