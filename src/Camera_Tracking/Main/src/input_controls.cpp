#include "input_controls.h"
#include "ball_tracking.h"
#include "pocket_detection.h"
#include "color_tracking.h"
#include "yolo_detector.h"

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

using namespace cv;
using namespace std;


namespace
{
const char* HELP_WINDOW_NAME = "Controls Help";
bool gHelpWindowVisible = false;

vector<string> buildHelpLines()
{
    vector<string> lines;
    lines.push_back("Runtime controls");
    lines.push_back("H - show/hide this help window and print controls");
    lines.push_back("Q - quit");
    lines.push_back("P - enable/disable tracking");
    lines.push_back("R - reset tracked balls only");
    lines.push_back("X - full reset: tracking, active count, pockets, inventory");
    lines.push_back("T - toggle rack template mode");
    lines.push_back("I - initialize rack from template");
    lines.push_back("O - show/hide pocket markers");
#if DETECTION_MODE != 0
    lines.push_back("B - show/hide YOLO detection boxes");
#endif
#if CUE_DETECTION
    lines.push_back("C - toggle cue calibration");
    lines.push_back("S - swap cue tape colors when not in template mode");
#endif
    lines.push_back("Template mode: W/A/S/D move rack template");
    lines.push_back("Template mode: +/- resize rack template");
    lines.push_back("U - save all live-tuned slider values into config.h (writes a .bak backup first)");
    lines.push_back("L - hide/restore all debug and tuning windows except Ball Detection");
#if COLOR_DETECTION
    lines.push_back("K - enable/disable color calibration mode");
    lines.push_back("1-9 - (calibration mode) select Yellow/Blue/Red/Purple/Orange/Green/Maroon/Black/White, then click that ball");
#endif
#if OCCLUSION_PROTECTION
    lines.push_back("F - calibrate occlusion background from current frame");
    lines.push_back("G - save occlusion background PNG");
    lines.push_back("J - reload occlusion background from saved PNG");
#endif
    lines.push_back("Occlusion window: use Threshold first; MaskPreview shows white mask on black.");
    lines.push_back("Other tuning sliders are controlled in their OpenCV windows.");
    return lines;
}
}

void printControlsHelp()
{
#if TRACKING_CONSOLE_OUTPUT
    cout << endl;
    for (const string& line : buildHelpLines())
        cout << line << endl;
    cout << endl;
#endif
}

bool handleHelpKey(int key)
{
    if (key != 'h' && key != 'H')
        return false;

    gHelpWindowVisible = !gHelpWindowVisible;
    printControlsHelp();

    if (!gHelpWindowVisible)
        destroyWindow(HELP_WINDOW_NAME);

    return true;
}

void renderHelpWindowIfVisible()
{
    if (!gHelpWindowVisible)
        return;

    const vector<string> lines = buildHelpLines();
    const int lineHeight = 24;
    const int margin = 18;
    const int width = 760;
    const int height = std::max(220, margin * 2 + lineHeight * static_cast<int>(lines.size()));

    Mat helpImage(height, width, CV_8UC3, Scalar(28, 28, 28));

    for (size_t i = 0; i < lines.size(); ++i)
    {
        const int y = margin + 22 + static_cast<int>(i) * lineHeight;
        const double scale = (i == 0) ? 0.72 : 0.55;
        const int thickness = (i == 0) ? 2 : 1;
        const Scalar color = (i == 0) ? Scalar(240, 240, 240) : Scalar(215, 215, 215);
        putText(helpImage, lines[i], Point(margin, y), FONT_HERSHEY_SIMPLEX, scale, color, thickness, LINE_AA);
    }

    imshow(HELP_WINDOW_NAME, helpImage);
}

bool handleInput(
    int key,
    bool& showTemplate,
    bool& pauseTracking,
    bool& trackingEnabled,
    bool& showPocketMarkers,
    int& ballsInGame,
    Point& rackFront,
    Point& rackBackCenter,
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info
)
{
    if (key == 't' || key == 'T')
    {
        showTemplate = !showTemplate;
        pauseTracking = showTemplate;

        if (showTemplate)
        {
#if TRACKING_CONSOLE_OUTPUT
            cout << "Template mode on." << endl;
            cout << "Tracking paused." << endl;
#endif
            resetTracked(Ball_info);
            invalidatePendingYoloDetections();
            ballsInGame = MAX_BALL_NUMBER;
            resetPockets();
            resetPocketedColorInventory();
        }
        else
        {
#if TRACKING_CONSOLE_OUTPUT
            cout << "Template mode off." << endl;
            cout << "Tracking resumed." << endl;
#endif
        }
    }

    if (key == 'p' || key == 'P')
    {
        trackingEnabled = !trackingEnabled;

        if (!trackingEnabled)
        {
#if TRACKING_CONSOLE_OUTPUT
            cout << "Tracking disabled." << endl;
#endif
            resetTracked(Ball_info);
            invalidatePendingYoloDetections();
            ballsInGame = MAX_BALL_NUMBER;
            resetPockets();
            resetPocketedColorInventory();
        }
        else
        {
#if TRACKING_CONSOLE_OUTPUT
            cout << "Tracking enabled." << endl;
#endif
        }
    }

    if (key == 'o' || key == 'O')
    {
        showPocketMarkers = !showPocketMarkers;

#if TRACKING_CONSOLE_OUTPUT
        cout << "Pocket markers " << (showPocketMarkers ? "shown." : "hidden.") << endl;
#endif
    }

    if (key == 'i' || key == 'I')
    {
        if (showTemplate)
        {
#if TRACKING_CONSOLE_OUTPUT
            cout << "Initializing rack from template." << endl;
#endif

            resetTracked(Ball_info);
            invalidatePendingYoloDetections();
            ballsInGame = MAX_BALL_NUMBER;
            resetPockets();
            resetPocketedColorInventory();
            fillRack(Ball_info, rackFront, rackBackCenter);

            showTemplate = false;
            pauseTracking = false;
            trackingEnabled = true;
        }
    }

    if (showTemplate)
    {
        if (key == 'w' || key == 'W')
        {
            rackFront.y -= moveAmount;
            rackBackCenter.y -= moveAmount;
        }

        if (key == 's' || key == 'S')
        {
            rackFront.y += moveAmount;
            rackBackCenter.y += moveAmount;
        }

        if (key == 'a' || key == 'A')
        {
            rackFront.x -= moveAmount;
            rackBackCenter.x -= moveAmount;
        }

        if (key == 'd' || key == 'D')
        {
            rackFront.x += moveAmount;
            rackBackCenter.x += moveAmount;
        }

        if (key == '+' || key == '=')
        {
            rackBackCenter.x += resizeAmount;
        }

        if (key == '-' || key == '_')
        {
            rackBackCenter.x -= resizeAmount;
        }
    }

    if (key == 'r' || key == 'R')
    {
#if TRACKING_CONSOLE_OUTPUT
        cout << "Resetting tracked balls only." << endl;
#endif
        resetTracked(Ball_info);
        invalidatePendingYoloDetections();
        requestYoloDetectionNow();
    }

    if (key == 'x' || key == 'X')
    {
#if TRACKING_CONSOLE_OUTPUT
        cout << "Full reset: tracked balls, active count, pocket state, and color inventory." << endl;
#endif
        resetTracked(Ball_info);
        invalidatePendingYoloDetections();
        ballsInGame = MAX_BALL_NUMBER;
        resetPockets();
        resetPocketedColorInventory();
        requestYoloDetectionNow();
    }


#if DETECTION_MODE != 0
    if (key == 'b' || key == 'B')
    {
        toggleYoloBoxDebugVisible();
#if TRACKING_CONSOLE_OUTPUT
        cout << "YOLO boxes " << (isYoloBoxDebugVisible() ? "shown." : "hidden.") << endl;
#endif
    }
#endif

    if (key == 'q' || key == 'Q')
        return true;

    return false;
}
