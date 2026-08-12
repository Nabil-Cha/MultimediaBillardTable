#include "color_tracking.h"
#include "type_tracking.h"

#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

#include <array>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace cv;
using namespace std;

struct BallColorInfo
{
    BallColor color;
    const char* name;
};

static BallColorInfo ballColors[] =
{
    { BallColor::Yellow, "Yellow" },
    { BallColor::Blue,   "Blue" },
    { BallColor::Red,    "Red" },
    { BallColor::Purple, "Purple" },
    { BallColor::Orange, "Orange" },
    { BallColor::Green,  "Green" },
    { BallColor::Maroon, "Maroon" },
    { BallColor::Black,  "Black" }
};

static constexpr int BALL_COLOR_COUNT = static_cast<int>(sizeof(ballColors) / sizeof(ballColors[0]));

static int nearestSelectedColorIndex = COLOR_MASK_COLOR_INDEX;
static int nearestLastSelectedColorIndex = -1;
static int nearestHueTolerance = COLOR_NEAREST_HUE_TOLERANCE;
static int nearestSatTolerance = COLOR_NEAREST_SAT_TOLERANCE;
static int nearestValTolerance = COLOR_NEAREST_VAL_TOLERANCE;
static int nearestWhiteSMax = COLOR_NEAREST_WHITE_S_MAX;
static int nearestWhiteVMin = COLOR_NEAREST_WHITE_V_MIN;
static int nearestColoredMinS = COLOR_NEAREST_COLORED_MIN_S;
static int nearestColoredMinV = COLOR_NEAREST_COLORED_MIN_V;
static int nearestBlackSMax = COLOR_NEAREST_BLACK_S_MAX;
static int nearestBlackVMax = COLOR_NEAREST_BLACK_V_MAX;

static int colorAlphaSlider = COLOR_ALPHA;
static int colorBetaSlider = COLOR_BETA + 100;

static const char* NEAREST_COLOR_WINDOW = "Nearest Color Tuning";
static const char* COLOR_FILTER_WINDOW = "Color Filter Tuning";

static std::array<int, BALL_COLOR_COUNT> pocketedColorCounts{};

struct BallColorCandidate
{
    int ballIndex = -1;
    BallColor color = BallColor::Unknown;
    double score = 0.0;
};

struct ColorPrototype
{
    BallColor color;
    int h;
    int s;
    int v;
};

static ColorPrototype colorPrototypes[] =
{
    { BallColor::Yellow, COLOR_PROTO_YELLOW_H, COLOR_PROTO_YELLOW_S, COLOR_PROTO_YELLOW_V },
    { BallColor::Blue,   COLOR_PROTO_BLUE_H,   COLOR_PROTO_BLUE_S,   COLOR_PROTO_BLUE_V },
    { BallColor::Red,    COLOR_PROTO_RED_H,    COLOR_PROTO_RED_S,    COLOR_PROTO_RED_V },
    { BallColor::Purple, COLOR_PROTO_PURPLE_H, COLOR_PROTO_PURPLE_S, COLOR_PROTO_PURPLE_V },
    { BallColor::Orange, COLOR_PROTO_ORANGE_H, COLOR_PROTO_ORANGE_S, COLOR_PROTO_ORANGE_V },
    { BallColor::Green,  COLOR_PROTO_GREEN_H,  COLOR_PROTO_GREEN_S,  COLOR_PROTO_GREEN_V },
    { BallColor::Maroon, COLOR_PROTO_MAROON_H, COLOR_PROTO_MAROON_S, COLOR_PROTO_MAROON_V },
    { BallColor::Black,  COLOR_PROTO_BLACK_H,  COLOR_PROTO_BLACK_S,  COLOR_PROTO_BLACK_V }
};

static int clampColorIndex(int index)
{
    if (index < 0)
        return 0;

    if (index >= BALL_COLOR_COUNT)
        return BALL_COLOR_COUNT - 1;

    return index;
}

string ballColorToString(BallColor color)
{
    switch (color)
    {
    case BallColor::Yellow:
        return "Yellow";
    case BallColor::Blue:
        return "Blue";
    case BallColor::Red:
        return "Red";
    case BallColor::Purple:
        return "Purple";
    case BallColor::Orange:
        return "Orange";
    case BallColor::Green:
        return "Green";
    case BallColor::Maroon:
        return "Maroon";
    case BallColor::Black:
        return "Black";
    case BallColor::White:
        return "White";
    default:
        return "Unknown";
    }
}

static int getBallColorIndex(BallColor color)
{
    for (int i = 0; i < BALL_COLOR_COUNT; i++)
    {
        if (ballColors[i].color == color)
            return i;
    }

    return -1;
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

static int getBaseMaxColorCount(BallColor color)
{
    if (isNormalColor(color))
        return 2;

    if (color == BallColor::Black)
        return 1;

    return 0;
}

static int getAvailableColorCount(BallColor color)
{
    int baseMax = getBaseMaxColorCount(color);

#if COLOR_REMOVE_POCKETED_FROM_POOL
    int colorIndex = getBallColorIndex(color);

    if (colorIndex >= 0)
        baseMax -= pocketedColorCounts[colorIndex];
#endif

    return std::max(0, baseMax);
}

static int hueDistance(int a, int b)
{
    int diff = abs(a - b);
    return min(diff, 180 - diff);
}

static bool createBallHSV(
    const Mat& frame,
    Point center,
    int radius,
    Mat& hsv,
    Mat& ballMask
)
{
    int x = max(0, center.x - radius);
    int y = max(0, center.y - radius);
    int w = min(frame.cols - x, 2 * radius);
    int h = min(frame.rows - y, 2 * radius);

    if (w <= 0 || h <= 0)
        return false;

    Mat ballROI = frame(Rect(x, y, w, h));
    cvtColor(ballROI, hsv, COLOR_BGR2HSV);

    ballMask = Mat::zeros(h, w, CV_8U);

    Point localCenter(
        center.x - x,
        center.y - y
    );

    circle(ballMask, localCenter, radius, Scalar(255), -1);

    return true;
}

static bool shouldUpdateColor(const BallInfo& ball)
{
    if (ball.occlusionHeld)
        return false;

    // White is resolved by type_tracking.cpp after object-color scoring. Keep
    // an established cue-ball identity here so this classifier (which has no
    // White candidate) cannot replace it with Yellow or another fallback
    // color before cue-ball hysteresis gets a chance to evaluate it.
    if (ball.color == BallColor::White)
        return false;

#if SKIP_COLOR_IF_STATIC
    if (!ball.needsInfoUpdate && ball.color != BallColor::Unknown)
        return false;
#endif

    return true;
}

static double softDistanceScore(int difference, int tolerance)
{
    return 1.0 / (1.0 + static_cast<double>(difference) / max(1, tolerance));
}

static double scoreNormalColorPixel(int hue, int saturation, int value, const ColorPrototype& prototype)
{
    if (saturation < nearestColoredMinS || value < nearestColoredMinV)
        return 0.0;

    int hueDiff = hueDistance(hue, prototype.h);
    int satDiff = abs(saturation - prototype.s);
    int valDiff = abs(value - prototype.v);

    double hueScore = softDistanceScore(hueDiff, nearestHueTolerance);
    double satScore = softDistanceScore(satDiff, nearestSatTolerance);
    double valScore = softDistanceScore(valDiff, nearestValTolerance);

    return 100.0 * hueScore * (0.35 + 0.65 * satScore) * (0.35 + 0.65 * valScore);
}

static double scoreBlackPixel(int saturation, int value)
{
    if (value > nearestBlackVMax || saturation > nearestBlackSMax)
        return 0.0;

    double darkScore = static_cast<double>(nearestBlackVMax - value);
    double lowChromaScore = static_cast<double>(nearestBlackSMax - saturation);

    // Normal prototype pixels can score close to 100. Give genuinely dark
    // pixels comparable weight so a cool blue/green cast does not overpower
    // their much stronger darkness evidence.
    return darkScore * 1.6 + lowChromaScore * 0.4;
}

static void collectNearestColorScores(
    const Mat& hsv,
    const Mat& ballMask,
    array<double, BALL_COLOR_COUNT>& scores
)
{
    scores.fill(0.0);

    int coloredPixels = 0;
    int blackPixels = 0;
    double bestNormalScore = 0.0;

    for (int row = 0; row < hsv.rows; row++)
    {
        const Vec3b* hsvRow = hsv.ptr<Vec3b>(row);
        const uchar* maskRow = ballMask.ptr<uchar>(row);

        for (int col = 0; col < hsv.cols; col++)
        {
            if (maskRow[col] == 0)
                continue;

            int h = hsvRow[col][0];
            int s = hsvRow[col][1];
            int v = hsvRow[col][2];

            bool whiteLike = (s < nearestWhiteSMax && v > nearestWhiteVMin);

            if (whiteLike)
                continue;

            // Only the darkest, least-saturated core is exclusively black.
            // Brighter tinted-black pixels may vote both for black and for a
            // normal prototype, allowing the whole-ball totals to distinguish
            // a cool-lit black ball from a genuinely blue or green ball.
            bool definitelyBlack =
                (s <= COLOR_NEAREST_BLACK_EXCLUSIVE_S_MAX &&
                 v <= COLOR_NEAREST_BLACK_EXCLUSIVE_V_MAX);

            if (!definitelyBlack && s >= nearestColoredMinS && v >= nearestColoredMinV)
            {
                coloredPixels++;

                for (int prototypeIndex = 0; prototypeIndex < BALL_COLOR_COUNT; prototypeIndex++)
                {
                    const ColorPrototype& prototype = colorPrototypes[prototypeIndex];

                    if (!isNormalColor(prototype.color))
                        continue;

                    int colorIndex = getBallColorIndex(prototype.color);

                    if (colorIndex < 0)
                        continue;

                    double score = scoreNormalColorPixel(h, s, v, prototype);
                    scores[colorIndex] += score;
                    bestNormalScore = max(bestNormalScore, scores[colorIndex]);
                }
            }

            double blackScore = scoreBlackPixel(s, v);

            if (blackScore > 0.0)
            {
                int blackIndex = getBallColorIndex(BallColor::Black);

                if (blackIndex >= 0)
                    scores[blackIndex] += blackScore;

                blackPixels++;
            }
        }
    }

    int blackIndex = getBallColorIndex(BallColor::Black);

    if (blackIndex >= 0)
    {
        // Penalize black only when colored evidence greatly outnumbers dark
        // evidence. A tinted black ball commonly contributes to both counts.
        if (coloredPixels > blackPixels * 2)
            scores[blackIndex] -= bestNormalScore * 0.75;

        if (scores[blackIndex] < 0.0)
            scores[blackIndex] = 0.0;
    }
}

static void addNearestColorCandidates(
    int ballIndex,
    const Mat& hsv,
    const Mat& ballMask,
    vector<BallColorCandidate>& candidates
)
{
    array<double, BALL_COLOR_COUNT> scores{};
    collectNearestColorScores(hsv, ballMask, scores);

    for (int colorIndex = 0; colorIndex < BALL_COLOR_COUNT; colorIndex++)
    {
        BallColor color = ballColors[colorIndex].color;
        double score = scores[colorIndex];

        // Permanent color mode: always provide a fallback physical pool color.
        if (score <= 0.0)
            score = 0.01;

        candidates.push_back(
            {
                ballIndex,
                color,
                score
            }
        );
    }
}

static void updateBallColorsNearest(
    const Mat& frame,
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info
)
{
    vector<BallColorCandidate> candidates;
    array<bool, MAX_BALL_NUMBER> ballsBeingUpdated{};
    array<int, BALL_COLOR_COUNT> usedColorCounts{};

    for (int ballIndex = 0; ballIndex < MAX_BALL_NUMBER; ballIndex++)
    {
        BallInfo& ball = Ball_info[ballIndex];

        if (!ball.tracked)
            continue;

        if (!shouldUpdateColor(ball))
        {
            int existingColorIndex = getBallColorIndex(ball.color);

            if (existingColorIndex >= 0)
                usedColorCounts[existingColorIndex]++;

            continue;
        }

        ballsBeingUpdated[ballIndex] = true;
        setBallColor(ball, BallColor::Unknown);

        Mat hsv;
        Mat ballMask;

        int sampleX = ball.hasDetectionPosition ? ball.lastDetectionX : ball.x;
        int sampleY = ball.hasDetectionPosition ? ball.lastDetectionY : ball.y;

#if USE_DOWNSCALED_HOUGH && DETECTION_MODE == 0
        Point scaledCenter(cvRound(sampleX * HOUGH_DOWNSCALE), cvRound(sampleY * HOUGH_DOWNSCALE));
        int scaledRadius = cvRound(ball.r * HOUGH_DOWNSCALE);

        if (!createBallHSV(frame, scaledCenter, scaledRadius, hsv, ballMask))
#else
        if (!createBallHSV(frame, Point(sampleX, sampleY), ball.r, hsv, ballMask))
#endif
            continue;

        addNearestColorCandidates(ballIndex, hsv, ballMask, candidates);
    }

    sort(candidates.begin(), candidates.end(),
        [](const BallColorCandidate& a, const BallColorCandidate& b)
        {
            return a.score > b.score;
        });

    array<bool, MAX_BALL_NUMBER> assignedBalls{};

    for (const BallColorCandidate& candidate : candidates)
    {
        if (candidate.ballIndex < 0 || candidate.ballIndex >= MAX_BALL_NUMBER)
            continue;

        if (!ballsBeingUpdated[candidate.ballIndex])
            continue;

        if (assignedBalls[candidate.ballIndex])
            continue;

        int colorIndex = getBallColorIndex(candidate.color);

        if (colorIndex < 0)
            continue;

        if (usedColorCounts[colorIndex] >= getAvailableColorCount(candidate.color))
            continue;

        setBallColor(Ball_info[candidate.ballIndex], candidate.color);
        assignedBalls[candidate.ballIndex] = true;
        usedColorCounts[colorIndex]++;
    }

    // A visible, sampleable ball should never remain Unknown. If inventory limits
    // block every candidate, keep the best nearest-color result anyway.
    for (int ballIndex = 0; ballIndex < MAX_BALL_NUMBER; ballIndex++)
    {
        if (!ballsBeingUpdated[ballIndex] || assignedBalls[ballIndex])
            continue;

        BallColor bestColor = BallColor::Unknown;
        double bestScore = -1.0;

        for (const BallColorCandidate& candidate : candidates)
        {
            if (candidate.ballIndex != ballIndex)
                continue;

            if (candidate.score > bestScore && getBallColorIndex(candidate.color) >= 0)
            {
                bestScore = candidate.score;
                bestColor = candidate.color;
            }
        }

        if (bestColor != BallColor::Unknown)
            setBallColor(Ball_info[ballIndex], bestColor);
    }
}

void resetPocketedColorInventory()
{
    pocketedColorCounts.fill(0);
}

void registerPocketedColor(BallColor color)
{
#if COLOR_REMOVE_POCKETED_FROM_POOL
    if (color == BallColor::White || color == BallColor::Unknown)
        return;

    int colorIndex = getBallColorIndex(color);

    if (colorIndex < 0)
        return;

    int baseMax = getBaseMaxColorCount(color);

    if (pocketedColorCounts[colorIndex] < baseMax)
        pocketedColorCounts[colorIndex]++;
#else
    (void)color;
#endif
}

void updateBallColors(
    const Mat& frame,
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info
)
{
#if COLOR_DETECTION
    updateBallColorsNearest(frame, Ball_info);
#else
    (void)frame;
    (void)Ball_info;
#endif
}

void createColorTrackbars()
{
#if COLOR_DETECTION && COLOR_NEAREST_TUNING
    nearestSelectedColorIndex = clampColorIndex(nearestSelectedColorIndex);

    namedWindow(NEAREST_COLOR_WINDOW, WINDOW_NORMAL);
    resizeWindow(NEAREST_COLOR_WINDOW, 520, 520);

    createTrackbar("Color Index", NEAREST_COLOR_WINDOW, nullptr, BALL_COLOR_COUNT - 1);
    createTrackbar("Proto H",     NEAREST_COLOR_WINDOW, nullptr, 179);
    createTrackbar("Proto S",     NEAREST_COLOR_WINDOW, nullptr, 255);
    createTrackbar("Proto V",     NEAREST_COLOR_WINDOW, nullptr, 255);
    createTrackbar("Hue Tol",     NEAREST_COLOR_WINDOW, nullptr, 90);
    createTrackbar("Sat Tol",     NEAREST_COLOR_WINDOW, nullptr, 255);
    createTrackbar("Val Tol",     NEAREST_COLOR_WINDOW, nullptr, 255);
    createTrackbar("White SMax",  NEAREST_COLOR_WINDOW, nullptr, 255);
    createTrackbar("White VMin",  NEAREST_COLOR_WINDOW, nullptr, 255);
    createTrackbar("Color MinS",  NEAREST_COLOR_WINDOW, nullptr, 255);
    createTrackbar("Color MinV",  NEAREST_COLOR_WINDOW, nullptr, 255);
    createTrackbar("Black SMax",  NEAREST_COLOR_WINDOW, nullptr, 255);
    createTrackbar("Black VMax",  NEAREST_COLOR_WINDOW, nullptr, 255);

    setTrackbarPos("Color Index", NEAREST_COLOR_WINDOW, nearestSelectedColorIndex);
    setTrackbarPos("Proto H", NEAREST_COLOR_WINDOW, colorPrototypes[nearestSelectedColorIndex].h);
    setTrackbarPos("Proto S", NEAREST_COLOR_WINDOW, colorPrototypes[nearestSelectedColorIndex].s);
    setTrackbarPos("Proto V", NEAREST_COLOR_WINDOW, colorPrototypes[nearestSelectedColorIndex].v);
    setTrackbarPos("Hue Tol", NEAREST_COLOR_WINDOW, nearestHueTolerance);
    setTrackbarPos("Sat Tol", NEAREST_COLOR_WINDOW, nearestSatTolerance);
    setTrackbarPos("Val Tol", NEAREST_COLOR_WINDOW, nearestValTolerance);
    setTrackbarPos("White SMax", NEAREST_COLOR_WINDOW, nearestWhiteSMax);
    setTrackbarPos("White VMin", NEAREST_COLOR_WINDOW, nearestWhiteVMin);
    setTrackbarPos("Color MinS", NEAREST_COLOR_WINDOW, nearestColoredMinS);
    setTrackbarPos("Color MinV", NEAREST_COLOR_WINDOW, nearestColoredMinV);
    setTrackbarPos("Black SMax", NEAREST_COLOR_WINDOW, nearestBlackSMax);
    setTrackbarPos("Black VMax", NEAREST_COLOR_WINDOW, nearestBlackVMax);

    nearestLastSelectedColorIndex = nearestSelectedColorIndex;
#endif

#if COLOR_DETECTION && COLOR_FILTER && COLOR_FILTER_TUNING
    namedWindow(COLOR_FILTER_WINDOW, WINDOW_NORMAL);
    resizeWindow(COLOR_FILTER_WINDOW, 500, 180);
    createTrackbar("C_Contrast", COLOR_FILTER_WINDOW, nullptr, 300);
    createTrackbar("C_Brightness", COLOR_FILTER_WINDOW, nullptr, 200);
    setTrackbarPos("C_Contrast", COLOR_FILTER_WINDOW, colorAlphaSlider);
    setTrackbarPos("C_Brightness", COLOR_FILTER_WINDOW, colorBetaSlider);
#endif
}

void updateColorTrackbars()
{
#if COLOR_DETECTION && COLOR_NEAREST_TUNING
    if (getWindowProperty(NEAREST_COLOR_WINDOW, WND_PROP_VISIBLE) >= 0)
    {
        int currentIndex = getTrackbarPos("Color Index", NEAREST_COLOR_WINDOW);
        nearestSelectedColorIndex = clampColorIndex(currentIndex);

        nearestHueTolerance = max(1, getTrackbarPos("Hue Tol", NEAREST_COLOR_WINDOW));
        nearestSatTolerance = max(1, getTrackbarPos("Sat Tol", NEAREST_COLOR_WINDOW));
        nearestValTolerance = max(1, getTrackbarPos("Val Tol", NEAREST_COLOR_WINDOW));
        nearestWhiteSMax = getTrackbarPos("White SMax", NEAREST_COLOR_WINDOW);
        nearestWhiteVMin = getTrackbarPos("White VMin", NEAREST_COLOR_WINDOW);
        nearestColoredMinS = getTrackbarPos("Color MinS", NEAREST_COLOR_WINDOW);
        nearestColoredMinV = getTrackbarPos("Color MinV", NEAREST_COLOR_WINDOW);
        nearestBlackSMax = getTrackbarPos("Black SMax", NEAREST_COLOR_WINDOW);
        nearestBlackVMax = getTrackbarPos("Black VMax", NEAREST_COLOR_WINDOW);

        if (nearestSelectedColorIndex != nearestLastSelectedColorIndex)
        {
            setTrackbarPos("Proto H", NEAREST_COLOR_WINDOW, colorPrototypes[nearestSelectedColorIndex].h);
            setTrackbarPos("Proto S", NEAREST_COLOR_WINDOW, colorPrototypes[nearestSelectedColorIndex].s);
            setTrackbarPos("Proto V", NEAREST_COLOR_WINDOW, colorPrototypes[nearestSelectedColorIndex].v);
            nearestLastSelectedColorIndex = nearestSelectedColorIndex;
            return;
        }

        colorPrototypes[nearestSelectedColorIndex].h = getTrackbarPos("Proto H", NEAREST_COLOR_WINDOW);
        colorPrototypes[nearestSelectedColorIndex].s = getTrackbarPos("Proto S", NEAREST_COLOR_WINDOW);
        colorPrototypes[nearestSelectedColorIndex].v = getTrackbarPos("Proto V", NEAREST_COLOR_WINDOW);
    }
#endif
}

void updateColorFilterTrackbars()
{
#if COLOR_DETECTION && COLOR_FILTER && COLOR_FILTER_TUNING
    if (getWindowProperty(COLOR_FILTER_WINDOW, WND_PROP_VISIBLE) < 0)
        return;

    colorAlphaSlider = getTrackbarPos("C_Contrast", COLOR_FILTER_WINDOW);
    colorBetaSlider = getTrackbarPos("C_Brightness", COLOR_FILTER_WINDOW);
#endif
}

vector<TunedConfigValue> getColorTunedValues()
{
    vector<TunedConfigValue> values;

#if COLOR_DETECTION
    // colorPrototypes[] (and the tolerance/threshold values below) are live
    // at all times regardless of whether the Nearest Color Tuning window is
    // open - they can also be changed by click-to-teach calibration - so
    // this always saves them, not just while COLOR_NEAREST_TUNING is on.
    // Only the sliders themselves need that window; the values do not.
    static const char* protoMacroPrefix[BALL_COLOR_COUNT] =
    {
        "COLOR_PROTO_YELLOW", "COLOR_PROTO_BLUE", "COLOR_PROTO_RED", "COLOR_PROTO_PURPLE",
        "COLOR_PROTO_ORANGE", "COLOR_PROTO_GREEN", "COLOR_PROTO_MAROON", "COLOR_PROTO_BLACK"
    };

    for (int i = 0; i < BALL_COLOR_COUNT; i++)
    {
        string prefix = protoMacroPrefix[i];
        values.push_back({ prefix + "_H", to_string(colorPrototypes[i].h) });
        values.push_back({ prefix + "_S", to_string(colorPrototypes[i].s) });
        values.push_back({ prefix + "_V", to_string(colorPrototypes[i].v) });
    }

    values.push_back({ "COLOR_MASK_COLOR_INDEX", to_string(clampColorIndex(nearestSelectedColorIndex)) });
    values.push_back({ "COLOR_NEAREST_HUE_TOLERANCE", to_string(nearestHueTolerance) });
    values.push_back({ "COLOR_NEAREST_SAT_TOLERANCE", to_string(nearestSatTolerance) });
    values.push_back({ "COLOR_NEAREST_VAL_TOLERANCE", to_string(nearestValTolerance) });
    values.push_back({ "COLOR_NEAREST_WHITE_S_MAX", to_string(nearestWhiteSMax) });
    values.push_back({ "COLOR_NEAREST_WHITE_V_MIN", to_string(nearestWhiteVMin) });
    values.push_back({ "COLOR_NEAREST_COLORED_MIN_S", to_string(nearestColoredMinS) });
    values.push_back({ "COLOR_NEAREST_COLORED_MIN_V", to_string(nearestColoredMinV) });
    values.push_back({ "COLOR_NEAREST_BLACK_S_MAX", to_string(nearestBlackSMax) });
    values.push_back({ "COLOR_NEAREST_BLACK_V_MAX", to_string(nearestBlackVMax) });
#endif

#if COLOR_DETECTION && COLOR_FILTER && COLOR_FILTER_TUNING
    values.push_back({ "COLOR_ALPHA", to_string(colorAlphaSlider) });
    values.push_back({ "COLOR_BETA", to_string(colorBetaSlider - 100) });
#endif

    return values;
}

void applyColorFilter(const Mat& inputFrame, Mat& colorFrame)
{
#if COLOR_DETECTION && COLOR_FILTER
    double alpha = colorAlphaSlider / 100.0;
    int beta = colorBetaSlider - 100;

    inputFrame.convertTo(
        colorFrame,
        -1,
        alpha,
        beta
    );
#else
    colorFrame = inputFrame;
#endif
}

void drawColorTuningStatus(Mat& frame)
{
#if COLOR_DETECTION && DISPLAY_COLOR_TUNING_TEXT && COLOR_NEAREST_TUNING
    nearestSelectedColorIndex = clampColorIndex(nearestSelectedColorIndex);
    const ColorPrototype& prototype = colorPrototypes[nearestSelectedColorIndex];
    string text = "Nearest color tuning: " + string(ballColors[nearestSelectedColorIndex].name) +
                  " H=" + to_string(prototype.h) +
                  " S=" + to_string(prototype.s) +
                  " V=" + to_string(prototype.v);

    putText(
        frame,
        text,
        Point(20, frame.rows - 70),
        FONT_HERSHEY_SIMPLEX,
        0.8,
        Scalar(255, 0, 255),
        2
    );
#else
    (void)frame;
#endif
}

static void createHueToleranceMask(const Mat& hueChannel, int center, int tolerance, Mat& hueMask)
{
    center = max(0, min(179, center));
    tolerance = max(0, min(90, tolerance));

    int low = center - tolerance;
    int high = center + tolerance;

    if (low >= 0 && high <= 179)
    {
        inRange(hueChannel, Scalar(low), Scalar(high), hueMask);
        return;
    }

    Mat maskA;
    Mat maskB;

    if (low < 0)
    {
        inRange(hueChannel, Scalar(0), Scalar(high), maskA);
        inRange(hueChannel, Scalar(180 + low), Scalar(179), maskB);
    }
    else
    {
        inRange(hueChannel, Scalar(low), Scalar(179), maskA);
        inRange(hueChannel, Scalar(0), Scalar(high - 180), maskB);
    }

    bitwise_or(maskA, maskB, hueMask);
}

void showHSVMaskPreview(const Mat& frame)
{
#if COLOR_DETECTION && COLOR_NEAREST_MASK_PREVIEW
    if (frame.empty())
        return;

    nearestSelectedColorIndex = clampColorIndex(nearestSelectedColorIndex);
    const ColorPrototype& prototype = colorPrototypes[nearestSelectedColorIndex];

    Mat hsv;
    cvtColor(frame, hsv, COLOR_BGR2HSV);

    Mat mask;

    if (prototype.color == BallColor::Black)
    {
        inRange(
            hsv,
            Scalar(0, 0, 0),
            Scalar(179, nearestBlackSMax, nearestBlackVMax),
            mask
        );
    }
    else
    {
        vector<Mat> channels;
        split(hsv, channels);

        Mat hueMask;
        Mat satMask;
        Mat valMask;
        Mat whiteMask;
        Mat nonWhiteMask;

        createHueToleranceMask(channels[0], prototype.h, nearestHueTolerance, hueMask);

        int sLow = max(nearestColoredMinS, prototype.s - nearestSatTolerance);
        int sHigh = min(255, prototype.s + nearestSatTolerance);
        int vLow = max(nearestColoredMinV, prototype.v - nearestValTolerance);
        int vHigh = min(255, prototype.v + nearestValTolerance);

        inRange(channels[1], Scalar(sLow), Scalar(sHigh), satMask);
        inRange(channels[2], Scalar(vLow), Scalar(vHigh), valMask);
        inRange(hsv, Scalar(0, 0, nearestWhiteVMin), Scalar(179, nearestWhiteSMax, 255), whiteMask);
        bitwise_not(whiteMask, nonWhiteMask);

        bitwise_and(hueMask, satMask, mask);
        bitwise_and(mask, valMask, mask);
        bitwise_and(mask, nonWhiteMask, mask);
    }

    imshow("Nearest Color Mask", mask);
#else
    (void)frame;
#endif
}

// ---------------------------------------------------------------------------
// Click-to-teach color calibration.
//
// While enabled and a color slot is selected, clicking a ball on the main
// "Ball Detection" window samples the HSV around the click and writes it
// directly into colorPrototypes[] - the same array the Nearest Color Tuning
// sliders already edit, so the result is immediately live and savable with
// the existing config-save keybinding. Disabled by default, and the click
// itself does nothing unless a slot was explicitly selected first, so normal
// mouse activity on the window can never accidentally change calibration.
// ---------------------------------------------------------------------------
static const char* MAIN_DISPLAY_WINDOW = "Ball Detection";

// Slot layout: 0..6 = the 7 normal colors (Yellow..Maroon), 7 = Black,
// 8 = White (the cue ball). Black and White are not scored by hue at all
// (see scoreBlackPixel() and getWhitePercentBGR()), so calibrating them
// updates different values than the normal-color prototypes.
static constexpr int CALIBRATION_SLOT_BLACK = 7;
static constexpr int CALIBRATION_SLOT_WHITE = 8;
static constexpr int CALIBRATION_SLOT_COUNT = 9;

static string calibrationSlotName(int slot)
{
    if (slot == CALIBRATION_SLOT_WHITE)
        return "White";

    if (slot >= 0 && slot < BALL_COLOR_COUNT)
        return ballColors[slot].name;

    return "Unknown";
}

static bool calibrationEnabled = false;
static int calibrationSelectedSlot = -1; // 0..6 = Yellow..Maroon, 7 = Black, 8 = White, -1 = none
static bool calibrationHasPendingClick = false;
static Point calibrationPendingClick(-1, -1);
static bool calibrationMouseCallbackInstalled = false;

static void onCalibrationMouseEvent(int event, int x, int y, int /*flags*/, void* /*userdata*/)
{
    if (event != EVENT_LBUTTONDOWN)
        return;

    if (!calibrationEnabled || calibrationSelectedSlot < 0)
        return;

    calibrationPendingClick = Point(x, y);
    calibrationHasPendingClick = true;
}

static void ensureCalibrationMouseCallback()
{
    if (calibrationMouseCallbackInstalled)
        return;

    namedWindow(MAIN_DISPLAY_WINDOW, WINDOW_NORMAL);
    setMouseCallback(MAIN_DISPLAY_WINDOW, onCalibrationMouseEvent, nullptr);
    calibrationMouseCallbackInstalled = true;
}

void setColorCalibrationEnabled(bool enabled)
{
    ensureCalibrationMouseCallback();
    calibrationEnabled = enabled;
    calibrationHasPendingClick = false;

    if (!enabled)
        calibrationSelectedSlot = -1;

#if TRACKING_CONSOLE_OUTPUT
    cout << "Color calibration " << (enabled ? "enabled. Press 1-7 to select a color, then click that ball." : "disabled.") << endl;
#endif
}

bool isColorCalibrationEnabled()
{
    return calibrationEnabled;
}

void selectColorCalibrationSlot(int index)
{
    if (!calibrationEnabled)
        return;

    if (index < 0 || index >= CALIBRATION_SLOT_COUNT)
        return;

    calibrationSelectedSlot = index;
    calibrationHasPendingClick = false;

#if TRACKING_CONSOLE_OUTPUT
    cout << "Calibration target: " << calibrationSlotName(index) << ". Click that ball on the Ball Detection window." << endl;
#endif
}

int getColorCalibrationSlot()
{
    return calibrationSelectedSlot;
}

void drawColorCalibrationStatus(Mat& frame)
{
    if (!calibrationEnabled || frame.empty())
        return;

    string text = (calibrationSelectedSlot >= 0)
        ? "CALIBRATION ON - target: " + calibrationSlotName(calibrationSelectedSlot) + " - click that ball (1-9 to change, K to exit)"
        : "CALIBRATION ON - press 1-9 to pick a color (7=Black 8=White), then click that ball (K to exit)";

    // Placed in the bottom-left status stack (alongside drawColorTuningStatus
    // / drawTypeTuningStatus below it) rather than the top-left, which is
    // already crowded with the tracked-ball-count, motion-status, and YOLO
    // debug overlays.
    putText(frame, text, Point(20, frame.rows - 100), FONT_HERSHEY_SIMPLEX, 0.65, Scalar(0, 255, 255), 2, LINE_AA);
}

// Finds the tracked ball closest to a click, accepting some slack past its
// own edge so a near-miss click still resolves to the intended ball. This is
// what lets a click just need to land near a ball rather than on an exact
// pixel of it, and what rejects clicks that land nowhere near any ball.
static const BallInfo* findTrackedBallNearClick(
    const array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    Point clickPoint
)
{
    const BallInfo* best = nullptr;
    double bestDistance = numeric_limits<double>::max();

    for (const BallInfo& ball : Ball_info)
    {
        if (!ball.tracked || ball.r <= 0)
            continue;

        double dx = clickPoint.x - ball.x;
        double dy = clickPoint.y - ball.y;
        double distance = sqrt(dx * dx + dy * dy);
        double allowedDistance = ball.r * 1.3;

        if (distance <= allowedDistance && distance < bestDistance)
        {
            bestDistance = distance;
            best = &ball;
        }
    }

    return best;
}

// Value at the given fraction through a sorted list (0 = minimum, 1 = maximum).
static int percentileOf(const vector<int>& sortedValues, double fraction)
{
    if (sortedValues.empty())
        return 0;

    size_t index = static_cast<size_t>(fraction * (sortedValues.size() - 1));
    return sortedValues[min(index, sortedValues.size() - 1)];
}

// Samples the ball's whole visible disk - its real tracked center and
// radius, the same geometry real-time classification samples - rather than a
// small fixed patch at the raw click point. That is what makes calibration
// insensitive to exactly where on the ball you click: the result is a
// statistic over the entire ball, not one small patch of it.
struct CalibrationSample
{
    bool valid = false;
    vector<int> sortedS;
    vector<int> sortedV;
    vector<int> sortedB;
    vector<int> sortedG;
    vector<int> sortedR;
    int peakHue = 0;
};

static CalibrationSample sampleBallDisk(const Mat& frame, Point center, int radius)
{
    CalibrationSample result;

    if (frame.empty() || radius <= 0)
        return result;

    int x = max(0, center.x - radius);
    int y = max(0, center.y - radius);
    int w = min(frame.cols - x, 2 * radius);
    int h = min(frame.rows - y, 2 * radius);

    if (w <= 0 || h <= 0)
        return result;

    Mat roi = frame(Rect(x, y, w, h));
    Mat hsv;
    cvtColor(roi, hsv, COLOR_BGR2HSV);

    Point localCenter(center.x - x, center.y - y);
    int radiusSquared = radius * radius;
    array<int, 36> hueHistogram{};

    for (int row = 0; row < roi.rows; row++)
    {
        const Vec3b* hsvRow = hsv.ptr<Vec3b>(row);
        const Vec3b* bgrRow = roi.ptr<Vec3b>(row);

        for (int col = 0; col < roi.cols; col++)
        {
            int dx = col - localCenter.x;
            int dy = row - localCenter.y;

            if (dx * dx + dy * dy > radiusSquared)
                continue;

            int hue = hsvRow[col][0];

            result.sortedS.push_back(hsvRow[col][1]);
            result.sortedV.push_back(hsvRow[col][2]);
            result.sortedB.push_back(bgrRow[col][0]);
            result.sortedG.push_back(bgrRow[col][1]);
            result.sortedR.push_back(bgrRow[col][2]);
            hueHistogram[min(35, hue / 5)]++;
        }
    }

    if (result.sortedS.empty())
        return result;

    sort(result.sortedS.begin(), result.sortedS.end());
    sort(result.sortedV.begin(), result.sortedV.end());
    sort(result.sortedB.begin(), result.sortedB.end());
    sort(result.sortedG.begin(), result.sortedG.end());
    sort(result.sortedR.begin(), result.sortedR.end());

    int peakBin = 0;
    int peakCount = -1;

    for (int bin = 0; bin < 36; bin++)
    {
        if (hueHistogram[bin] > peakCount)
        {
            peakCount = hueHistogram[bin];
            peakBin = bin;
        }
    }

    result.peakHue = min(179, peakBin * 5 + 2);
    result.valid = true;
    return result;
}

static void calibrateNormalColorFromClick(const Mat& frame, Point center, int radius, int slot)
{
    CalibrationSample sample = sampleBallDisk(frame, center, radius);

    if (!sample.valid)
        return;

    int medianS = percentileOf(sample.sortedS, 0.5);
    int medianV = percentileOf(sample.sortedV, 0.5);

    colorPrototypes[slot].h = sample.peakHue;
    colorPrototypes[slot].s = medianS;
    colorPrototypes[slot].v = medianV;

    cout << "Calibrated " << calibrationSlotName(slot)
         << " -> H=" << sample.peakHue << " S=" << medianS << " V=" << medianV << endl;
}

// Black is scored purely by saturation/brightness ceilings (scoreBlackPixel),
// not hue. Calibration sets those ceilings to the 90th percentile of the
// sampled ball's own saturation/value, so ~90% of the ball's own pixels
// (all but its brightest glare outliers) fall under them - a statistic
// grounded in the ball's actual pixel spread rather than a guessed margin.
static void calibrateBlackFromClick(const Mat& frame, Point center, int radius)
{
    CalibrationSample sample = sampleBallDisk(frame, center, radius);

    if (!sample.valid)
        return;

    int sCeiling = percentileOf(sample.sortedS, 0.90);
    int vCeiling = percentileOf(sample.sortedV, 0.90);

    nearestBlackSMax = min(255, sCeiling);
    nearestBlackVMax = min(255, vCeiling);
    colorPrototypes[CALIBRATION_SLOT_BLACK].s = percentileOf(sample.sortedS, 0.5);
    colorPrototypes[CALIBRATION_SLOT_BLACK].v = percentileOf(sample.sortedV, 0.5);

    cout << "Calibrated Black -> Black SMax=" << nearestBlackSMax << " Black VMax=" << nearestBlackVMax << endl;
}

// The cue ball is scored by getWhitePercentBGR() in type_tracking.cpp: a
// pixel counts as white only if all three raw BGR channels clear
// WHITE_BRIGHTNESS_THRESHOLD and its saturation stays below
// CUE_WHITE_MAX_SATURATION. Calibration sets the brightness threshold to the
// 15th percentile (per channel, then the dimmest of the three) of the sampled
// ball; the saturation ceiling remains independently tunable.
static void calibrateWhiteFromClick(const Mat& frame, Point center, int radius)
{
    CalibrationSample sample = sampleBallDisk(frame, center, radius);

    if (!sample.valid)
        return;

    int bFloor = percentileOf(sample.sortedB, 0.15);
    int gFloor = percentileOf(sample.sortedG, 0.15);
    int rFloor = percentileOf(sample.sortedR, 0.15);
    int newThreshold = max(0, min({ bFloor, gFloor, rFloor }) - 1);

    setWhiteBrightnessThreshold(newThreshold);

    cout << "Calibrated White -> White Brightness Threshold=" << newThreshold << endl;
}

void processColorCalibrationClick(
    const Mat& frame,
    const array<BallInfo, MAX_BALL_NUMBER>& Ball_info
)
{
    if (!calibrationHasPendingClick)
        return;

    Point clickPoint = calibrationPendingClick;
    calibrationHasPendingClick = false;

    if (!calibrationEnabled || calibrationSelectedSlot < 0)
        return;

    const BallInfo* ball = findTrackedBallNearClick(Ball_info, clickPoint);

    if (!ball)
    {
        cout << "Calibration click ignored: no tracked ball near that point." << endl;
        return;
    }

    Point center(ball->x, ball->y);
    int radius = ball->r;

    if (calibrationSelectedSlot == CALIBRATION_SLOT_BLACK)
        calibrateBlackFromClick(frame, center, radius);
    else if (calibrationSelectedSlot == CALIBRATION_SLOT_WHITE)
        calibrateWhiteFromClick(frame, center, radius);
    else
        calibrateNormalColorFromClick(frame, center, radius, calibrationSelectedSlot);
}
