#include "type_tracking.h"
#include "color_tracking.h"

#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

#include <sstream>
#include <iomanip>
#include <algorithm>

using namespace cv;
using namespace std;

// Slider values ending in "x0.1%" use 0..1000, where 325 means 32.5%.
static int stripeWhitePercentThresholdSlider = STRIPED_WHITE_PERCENT_THRESHOLD;
static int whiteBallPercentThresholdSlider = WHITE_BALL_WHITE_PERCENT_THRESHOLD;
static int whiteBallHysteresisMarginSlider = WHITE_BALL_HYSTERESIS_MARGIN;
static int whiteBrightnessThreshold = WHITE_BRIGHTNESS_THRESHOLD;
static int whiteBallMaxSaturation = WHITE_BALL_MAX_SATURATION;
static int cueWhiteMaxSaturation = CUE_WHITE_MAX_SATURATION;
static int typeDuplicateColorResolveSlider = TYPE_DUPLICATE_COLOR_RESOLVE;

string ballTypeToString(BallType type)
{
    switch (type)
    {
    case BallType::Solid:
        return "Solid";
    case BallType::Striped:
        return "Striped";
    default:
        return "Unknown";
    }
}

static double percentFromSlider(int sliderValue)
{
    return sliderValue / 10.0;
}

static string formatPercent(double value)
{
    ostringstream stream;
    stream << fixed << setprecision(1) << value;
    return stream.str();
}

static bool isNormalColor(BallColor color)
{
    return color == BallColor::Yellow ||
           color == BallColor::Blue ||
           color == BallColor::Red ||
           color == BallColor::Purple ||
           color == BallColor::Orange ||
           color == BallColor::Green ||
           color == BallColor::Maroon;
}

static bool createBallROI(
    const Mat& frame,
    Point center,
    int radius,
    Mat& roi,
    Point& localCenter
)
{
    if (frame.empty() || radius <= 0)
        return false;

    int x = max(0, center.x - radius);
    int y = max(0, center.y - radius);
    int w = min(frame.cols - x, 2 * radius + 1);
    int h = min(frame.rows - y, 2 * radius + 1);

    if (w <= 0 || h <= 0)
        return false;

    roi = frame(Rect(x, y, w, h));
    localCenter = Point(center.x - x, center.y - y);

    return true;
}

static double getWhitePercentBGR(
    const Mat& roi,
    Point localCenter,
    int radius,
    int maxSaturation
)
{
    int whiteCount = 0;
    int totalPixels = 0;
    int radiusSquared = radius * radius;

    for (int row = 0; row < roi.rows; row++)
    {
        const Vec3b* roiRow = roi.ptr<Vec3b>(row);

        for (int col = 0; col < roi.cols; col++)
        {
            int dx = col - localCenter.x;
            int dy = row - localCenter.y;
            int distanceSquared = dx * dx + dy * dy;

            if (distanceSquared > radiusSquared)
                continue;

            totalPixels++;

            Vec3b pixel = roiRow[col];

            int minChannel = min({ static_cast<int>(pixel[0]), static_cast<int>(pixel[1]), static_cast<int>(pixel[2]) });
            int maxChannel = max({ static_cast<int>(pixel[0]), static_cast<int>(pixel[1]), static_cast<int>(pixel[2]) });
            int saturation = (maxChannel > 0)
                ? ((maxChannel - minChannel) * 255) / maxChannel
                : 0;

            if (
                minChannel > whiteBrightnessThreshold &&
                saturation <= maxSaturation
            )
            {
                whiteCount++;
            }
        }
    }

    if (totalPixels <= 0)
        return 0.0;

    return (whiteCount * 100.0) / totalPixels;
}

static void resolveDuplicateColorTypes(array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
    if (!typeDuplicateColorResolveSlider)
        return;

    BallColor colors[] =
    {
        BallColor::Yellow,
        BallColor::Blue,
        BallColor::Red,
        BallColor::Purple,
        BallColor::Orange,
        BallColor::Green,
        BallColor::Maroon
    };

    for (BallColor color : colors)
    {
        int firstIndex = -1;
        int secondIndex = -1;

        for (int i = 0; i < MAX_BALL_NUMBER; i++)
        {
            if (!Ball_info[i].tracked)
                continue;

            if (Ball_info[i].color != color)
                continue;

            if (firstIndex == -1)
                firstIndex = i;
            else if (secondIndex == -1)
                secondIndex = i;
            else
                break;
        }

        if (firstIndex == -1 || secondIndex == -1)
            continue;

        BallInfo& firstBall = Ball_info[firstIndex];
        BallInfo& secondBall = Ball_info[secondIndex];

        if (firstBall.whitePercent >= secondBall.whitePercent)
        {
            firstBall.type = BallType::Striped;
            secondBall.type = BallType::Solid;
        }
        else
        {
            firstBall.type = BallType::Solid;
            secondBall.type = BallType::Striped;
        }
    }
}

void resolveWhiteBallByType(
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info
)
{
    double whiteBallThreshold = percentFromSlider(whiteBallPercentThresholdSlider);
    double hysteresisMargin = percentFromSlider(whiteBallHysteresisMarginSlider);
    double whiteBallStayThreshold = max(0.0, whiteBallThreshold - hysteresisMargin);

    int currentWhiteIndex = -1;

    for (int i = 0; i < MAX_BALL_NUMBER; i++)
    {
        if (Ball_info[i].tracked && Ball_info[i].color == BallColor::White)
        {
            currentWhiteIndex = i;
            break;
        }
    }

    // The ball already known to be the cue ball only needs to stay above the
    // lower "stay" threshold to keep that identity, and a challenger must
    // clear the full threshold plus the incumbent's margin to take over.
    // Without this, a single-frame dip in whitePercent (shadow, glare,
    // motion blur) drops White status entirely - the ball has to win it back
    // from scratch next frame, which is what showed up as the cue ball
    // "getting confused" intermittently even though nothing about it
    // actually changed.
    int bestIndex = -1;
    double bestScore = -1.0;

    for (int i = 0; i < MAX_BALL_NUMBER; i++)
    {
        BallInfo& ball = Ball_info[i];

        if (!ball.tracked || ball.occlusionHeld)
            continue;

        bool isIncumbent = (i == currentWhiteIndex);
        double myThreshold = isIncumbent ? whiteBallStayThreshold : whiteBallThreshold;

        if (ball.cueWhitePercent < myThreshold)
            continue;

        double score = ball.cueWhitePercent + (isIncumbent ? hysteresisMargin : 0.0);

        if (score > bestScore)
        {
            bestScore = score;
            bestIndex = i;
        }
    }

    if (bestIndex == -1)
    {
        // The incumbent no longer reaches even the lower stay threshold and
        // no replacement qualifies. Restore its last real object color
        // instead of allowing an invalid White identity to persist forever.
        if (currentWhiteIndex >= 0)
        {
            BallInfo& previousWhite = Ball_info[currentWhiteIndex];
            previousWhite.color = previousWhite.backupColor;

            if (isNormalColor(previousWhite.color) && previousWhite.type == BallType::Unknown)
                previousWhite.type = BallType::Solid;
        }

        return;
    }

    for (int i = 0; i < MAX_BALL_NUMBER; i++)
    {
        BallInfo& ball = Ball_info[i];

        if (!ball.tracked || i == bestIndex)
            continue;

        if (ball.color == BallColor::White)
        {
            ball.color = ball.backupColor;

            if (isNormalColor(ball.color) && ball.type == BallType::Unknown)
                ball.type = BallType::Solid;
        }
    }

    Ball_info[bestIndex].color = BallColor::White;
    Ball_info[bestIndex].type = BallType::Unknown;
}

static void updateBallTypeOldBGR(
    const Mat& frame,
    BallInfo& ball,
    int scaledR,
    Point scaledCenter
)
{
    Mat roi;
    Point localCenter;

    if (!createBallROI(frame, scaledCenter, scaledR, roi, localCenter))
        return;

    double whitePercent = getWhitePercentBGR(roi, localCenter, scaledR, whiteBallMaxSaturation);
    double cueWhitePercent = getWhitePercentBGR(roi, localCenter, scaledR, cueWhiteMaxSaturation);

    ball.whitePercent = whitePercent;
    ball.cueWhitePercent = cueWhitePercent;
    ball.outerWhitePercent = whitePercent;
    ball.colorPercent = 0.0;

    if (ball.color == BallColor::Black)
        ball.type = BallType::Unknown;
    else if (whitePercent > percentFromSlider(stripeWhitePercentThresholdSlider))
        ball.type = BallType::Striped;
    else
        ball.type = BallType::Solid;
}

void updateBallTypes(
    const Mat& frame,
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    bool whiteDetectionPaused
)
{
#if TYPE_DETECTION
    for (BallInfo& ball : Ball_info)
    {
        if (!ball.tracked)
            continue;

        if (ball.occlusionHeld)
            continue;

#if SKIP_TYPE_IF_STATIC
        if (!ball.needsInfoUpdate)
            continue;
#endif

        ball.whitePercent = 0.0;
        ball.cueWhitePercent = 0.0;
        ball.outerWhitePercent = 0.0;
        ball.colorPercent = 0.0;

        int sampleX = ball.hasDetectionPosition ? ball.lastDetectionX : ball.x;
        int sampleY = ball.hasDetectionPosition ? ball.lastDetectionY : ball.y;

#if USE_DOWNSCALED_HOUGH && DETECTION_MODE == 0
        int scaledR = cvRound(ball.r * HOUGH_DOWNSCALE);
        Point scaledCenter(cvRound(sampleX * HOUGH_DOWNSCALE), cvRound(sampleY * HOUGH_DOWNSCALE));
#else
        int scaledR = ball.r;
        Point scaledCenter(sampleX, sampleY);
#endif

        updateBallTypeOldBGR(frame, ball, scaledR, scaledCenter);
    }

#if COLOR_DETECTION && TYPE_DETECTION
    resolveDuplicateColorTypes(Ball_info);

    if (!whiteDetectionPaused)
        resolveWhiteBallByType(Ball_info);
#endif
#else
    (void)frame;
    (void)Ball_info;
    (void)whiteDetectionPaused;
#endif
}

void createTypeTrackbars()
{
#if TYPE_DETECTION && TYPE_TUNING
    namedWindow("Type Tuning", WINDOW_NORMAL);
    resizeWindow("Type Tuning", 520, 340);

    createTrackbar("Striped x0.1%", "Type Tuning", nullptr, 1000);
    createTrackbar("White Ball x0.1%", "Type Tuning", nullptr, 1000);
    createTrackbar("White Hysteresis x0.1%", "Type Tuning", nullptr, 1000);
    createTrackbar("White BGR Min", "Type Tuning", nullptr, 255);
    createTrackbar("White S Max", "Type Tuning", nullptr, 255);
    createTrackbar("Cue S Max", "Type Tuning", nullptr, 255);
    createTrackbar("Pair Resolve", "Type Tuning", nullptr, 1);

    setTrackbarPos("Striped x0.1%", "Type Tuning", stripeWhitePercentThresholdSlider);
    setTrackbarPos("White Ball x0.1%", "Type Tuning", whiteBallPercentThresholdSlider);
    setTrackbarPos("White Hysteresis x0.1%", "Type Tuning", whiteBallHysteresisMarginSlider);
    setTrackbarPos("White BGR Min", "Type Tuning", whiteBrightnessThreshold);
    setTrackbarPos("White S Max", "Type Tuning", whiteBallMaxSaturation);
    setTrackbarPos("Cue S Max", "Type Tuning", cueWhiteMaxSaturation);
    setTrackbarPos("Pair Resolve", "Type Tuning", typeDuplicateColorResolveSlider);
#endif
}

void updateTypeTrackbars()
{
#if TYPE_DETECTION && TYPE_TUNING
    stripeWhitePercentThresholdSlider = getTrackbarPos("Striped x0.1%", "Type Tuning");
    whiteBallPercentThresholdSlider = getTrackbarPos("White Ball x0.1%", "Type Tuning");
    whiteBallHysteresisMarginSlider = getTrackbarPos("White Hysteresis x0.1%", "Type Tuning");
    whiteBrightnessThreshold = getTrackbarPos("White BGR Min", "Type Tuning");
    whiteBallMaxSaturation = getTrackbarPos("White S Max", "Type Tuning");
    cueWhiteMaxSaturation = getTrackbarPos("Cue S Max", "Type Tuning");
    typeDuplicateColorResolveSlider = getTrackbarPos("Pair Resolve", "Type Tuning");
#endif
}

void setWhiteBrightnessThreshold(int value)
{
    whiteBrightnessThreshold = max(0, min(255, value));
}

vector<TunedConfigValue> getTypeTunedValues()
{
    vector<TunedConfigValue> values;

#if TYPE_DETECTION && TYPE_TUNING
    values.push_back({ "STRIPED_WHITE_PERCENT_THRESHOLD", to_string(stripeWhitePercentThresholdSlider) });
    values.push_back({ "WHITE_BALL_WHITE_PERCENT_THRESHOLD", to_string(whiteBallPercentThresholdSlider) });
    values.push_back({ "WHITE_BALL_HYSTERESIS_MARGIN", to_string(whiteBallHysteresisMarginSlider) });
    values.push_back({ "WHITE_BRIGHTNESS_THRESHOLD", to_string(whiteBrightnessThreshold) });
    values.push_back({ "WHITE_BALL_MAX_SATURATION", to_string(whiteBallMaxSaturation) });
    values.push_back({ "CUE_WHITE_MAX_SATURATION", to_string(cueWhiteMaxSaturation) });
    values.push_back({ "TYPE_DUPLICATE_COLOR_RESOLVE", to_string(typeDuplicateColorResolveSlider) });
#endif

    return values;
}

void drawTypeTuningStatus(Mat& frame)
{
#if TYPE_DETECTION && TYPE_TUNING && DISPLAY_TYPE_TUNING_TEXT
    string text = "Type OldBGR | Stripe: " +
                  formatPercent(percentFromSlider(stripeWhitePercentThresholdSlider)) +
                  "% | Cue white: " +
                  formatPercent(percentFromSlider(whiteBallPercentThresholdSlider)) +
                  "% | BGR min: " + to_string(whiteBrightnessThreshold) +
                  " | S max: " + to_string(whiteBallMaxSaturation) +
                  " | Cue S max: " + to_string(cueWhiteMaxSaturation);

    putText(
        frame,
        text,
        Point(20, frame.rows - 40),
        FONT_HERSHEY_SIMPLEX,
        0.75,
        Scalar(255, 0, 255),
        2
    );
#else
    (void)frame;
#endif
}

void showTypeMaskPreview(const Mat& frame)
{
#if TYPE_DETECTION && TYPE_MASK_PREVIEW
    if (frame.empty())
        return;

    Mat brightnessMask;

    inRange(
        frame,
        Scalar(whiteBrightnessThreshold + 1, whiteBrightnessThreshold + 1, whiteBrightnessThreshold + 1),
        Scalar(255, 255, 255),
        brightnessMask
    );

    Mat hsv;
    Mat saturationMask;
    Mat whiteMask;
    cvtColor(frame, hsv, COLOR_BGR2HSV);
    inRange(hsv, Scalar(0, 0, 0), Scalar(179, whiteBallMaxSaturation, 255), saturationMask);
    bitwise_and(brightnessMask, saturationMask, whiteMask);

    imshow("Type White Mask", whiteMask);
#else
    (void)frame;
#endif
}
