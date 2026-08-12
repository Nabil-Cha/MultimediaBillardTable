#include "setup.h"
#include "config.h"

#include <opencv2/highgui.hpp>

#include <cstdlib>
#include <iostream>

using namespace cv;
using namespace std;

void printControls()
{
#if SETUP_CONSOLE_OUTPUT
    cout << "Controls:" << endl;
    cout << "R = reset tracked balls only" << endl;
    cout << "X = full reset (tracked balls + active count + pockets/color inventory)" << endl;
    cout << "T = show/hide rack template" << endl;
    cout << "P = enable/disable tracking" << endl;
    cout << "O = show/hide pocket markers" << endl;
#if DETECTION_MODE != 0
    cout << "B = show/hide YOLO boxes" << endl;
#endif
#if CUE_DETECTION
    cout << "C = show/hide cue calibration" << endl;
    cout << "S = swap cue red/blue direction (when rack template is hidden)" << endl;
#endif
    cout << "H = show/hide help window" << endl;
#if OCCLUSION_PROTECTION
    cout << "F = calibrate occlusion background from current frame" << endl;
    cout << "G = save occlusion background PNG" << endl;
    cout << "J = reload/reset occlusion background from saved PNG" << endl;
#endif
    cout << "WASD = move template" << endl;
    cout << "+/- = resize template" << endl;
    cout << "I = initialize rack from template" << endl;
    cout << "U = save all live-tuned slider values into config.h (writes a .bak backup first)" << endl;
    cout << "L = hide/restore all debug and tuning windows except Ball Detection" << endl;
#if COLOR_DETECTION
    cout << "K = enable/disable color calibration mode" << endl;
    cout << "1-9 = (calibration mode) select Yellow/Blue/Red/Purple/Orange/Green/Maroon/Black/White, then click that ball" << endl;
#endif
    cout << "Q = quit" << endl;
    cout << "Adjust trackbars to tune detection!" << endl;
    cout << endl;
#endif
}

bool setupCamera(VideoCapture& cap)
{
#ifdef _WIN32
    cap.open(0);
#elif defined(__APPLE__)
    // macOS has no V4L2; use the default AVFoundation backend. The built-in
    // FaceTime camera usually sits at index 0, so an external USB table camera
    // may land at 1 - override without rebuilding via MMBT_CAMERA_INDEX.
    {
        const char* indexOverride = std::getenv("MMBT_CAMERA_INDEX");
        cap.open(indexOverride != nullptr ? std::atoi(indexOverride) : 0);
    }
#else
    cap.open(2, CAP_V4L2);
#endif

    if (!cap.isOpened())
    {
#if SETUP_CONSOLE_OUTPUT
        cout << "Error: Camera could not be opened." << endl;
#endif
        return false;
    }

    cap.set(CAP_PROP_FOURCC, VideoWriter::fourcc('M', 'J', 'P', 'G'));
    cap.set(CAP_PROP_FRAME_WIDTH,  CAMERA_WIDTH);
    cap.set(CAP_PROP_FRAME_HEIGHT, CAMERA_HEIGHT);
    cap.set(CAP_PROP_FPS,          FPS);

#if SETUP_CONSOLE_OUTPUT
    int actualWidth = static_cast<int>(cap.get(CAP_PROP_FRAME_WIDTH));
    int actualHeight = static_cast<int>(cap.get(CAP_PROP_FRAME_HEIGHT));
    double actualFps = cap.get(CAP_PROP_FPS);

    cout << "Camera opened: " << actualWidth << "x" << actualHeight
         << " @ " << actualFps << " FPS" << endl;

    if (actualWidth != CAMERA_WIDTH || actualHeight != CAMERA_HEIGHT)
    {
        cout << "Note: camera resolution differs from config; table mask is scaled to the captured frame." << endl;
    }
#endif

    return true;
}

void createTrackbars(
    int minDist,
    int edge,
    int accum,
    int minRadius,
    int maxRadius,
    int beta,
    int alpha,
    int threshold
)
{
    namedWindow("Hough Detection Controls", WINDOW_NORMAL);
    resizeWindow("Hough Detection Controls", 600, 400);

    createTrackbar("Min Dist",   "Hough Detection Controls", nullptr, 300);
    createTrackbar("Edge",       "Hough Detection Controls", nullptr, 300);
    createTrackbar("Accum",      "Hough Detection Controls", nullptr, 100);
    createTrackbar("Min Radius", "Hough Detection Controls", nullptr, 200);
    createTrackbar("Max Radius", "Hough Detection Controls", nullptr, 400);
    createTrackbar("Brightness", "Hough Detection Controls", nullptr, 255);
    createTrackbar("Contrast",   "Hough Detection Controls", nullptr, 50);
    createTrackbar("Threshold",  "Hough Detection Controls", nullptr, 1500);

    setTrackbarPos("Min Dist",   "Hough Detection Controls", minDist);
    setTrackbarPos("Edge",       "Hough Detection Controls", edge);
    setTrackbarPos("Accum",      "Hough Detection Controls", accum);
    setTrackbarPos("Min Radius", "Hough Detection Controls", minRadius);
    setTrackbarPos("Max Radius", "Hough Detection Controls", maxRadius);
    setTrackbarPos("Brightness", "Hough Detection Controls", beta);
    setTrackbarPos("Contrast",   "Hough Detection Controls", alpha);
    setTrackbarPos("Threshold",  "Hough Detection Controls", threshold);
}

void readTrackbars(
    int& minDist,
    int& edge,
    int& accum,
    int& minRadius,
    int& maxRadius,
    int& beta,
    int& alpha,
    int& threshold
)
{
    minDist   = getTrackbarPos("Min Dist",   "Hough Detection Controls");
    edge      = getTrackbarPos("Edge",       "Hough Detection Controls");
    accum     = getTrackbarPos("Accum",      "Hough Detection Controls");
    minRadius = getTrackbarPos("Min Radius", "Hough Detection Controls");
    maxRadius = getTrackbarPos("Max Radius", "Hough Detection Controls");
    beta      = getTrackbarPos("Brightness", "Hough Detection Controls");
    alpha     = getTrackbarPos("Contrast",   "Hough Detection Controls");
    threshold = getTrackbarPos("Threshold",  "Hough Detection Controls");
}
