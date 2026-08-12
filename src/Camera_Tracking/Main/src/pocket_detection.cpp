#include "pocket_detection.h"
#include "display.h"
#include "table_mask.h"

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

using namespace cv;
using namespace std;

static constexpr int POCKET_COUNT = 6;
static constexpr int POCKET_SHAPE_CIRCLE = 0;
static constexpr int POCKET_SHAPE_SQUARE = 1;

static int pocketShapeMode = POCKET_SHAPE_MODE;
static int pocketX[POCKET_COUNT] =
{
    POCKET_0_X,
    POCKET_1_X,
    POCKET_2_X,
    POCKET_3_X,
    POCKET_4_X,
    POCKET_5_X
};

static int pocketY[POCKET_COUNT] =
{
    POCKET_0_Y,
    POCKET_1_Y,
    POCKET_2_Y,
    POCKET_3_Y,
    POCKET_4_Y,
    POCKET_5_Y
};

static int pocketSize[POCKET_COUNT] =
{
    POCKET_0_SIZE,
    POCKET_1_SIZE,
    POCKET_2_SIZE,
    POCKET_3_SIZE,
    POCKET_4_SIZE,
    POCKET_5_SIZE
};

static bool candidateActive[POCKET_COUNT][MAX_BALL_NUMBER] = {};
static int candidateMissingFrames[POCKET_COUNT][MAX_BALL_NUMBER] = {};
static BallColor candidateColor[POCKET_COUNT][MAX_BALL_NUMBER] = {};
static BallType candidateType[POCKET_COUNT][MAX_BALL_NUMBER] = {};
static bool candidateFast[POCKET_COUNT][MAX_BALL_NUMBER] = {};
static bool candidateCountDropObserved[POCKET_COUNT][MAX_BALL_NUMBER] = {};
static string candidateLabel[POCKET_COUNT][MAX_BALL_NUMBER];
static int lastPocketTrackedCount = -1;
struct LostPocketCandidate
{
    int pocketIndex = -1;
    int ballIndex = -1;
    int missingFrames = 0;
    int threshold = POCKET_FAST_MISSING_FRAME_THRESHOLD;
    Point2f lastPosition = Point2f(0.0f, 0.0f);
    BallColor color = BallColor::Unknown;
    BallType type = BallType::Unknown;
    string label = "Unknown";
    bool countDropObserved = false;
};

static vector<LostPocketCandidate> lostPocketCandidates;

static int countTrackedPocketBalls(const array<BallInfo, MAX_BALL_NUMBER>& Ball_info)
{
    int count = 0;
    for (const BallInfo& ball : Ball_info)
    {
        if (ball.tracked)
            count++;
    }
    return count;
}

static bool pocketCountGateSatisfied(bool countDropObserved)
{
#if POCKET_REQUIRE_TRACKED_COUNT_DROP
    return countDropObserved;
#else
    (void)countDropObserved;
    return true;
#endif
}

struct PocketDisplayMessage
{
    string text;
    int countdown = 0;
};

static vector<PocketDisplayMessage> pocketDisplayMessages;

static void addPocketDisplayMessage(int pocketIndex, const string& label)
{
    if (pocketIndex < 0 || pocketIndex >= POCKET_COUNT)
        return;

    PocketDisplayMessage message;
    message.text = label + " pocketed -> P" + to_string(pocketIndex);
    message.countdown = 90;

    pocketDisplayMessages.push_back(message);

    const size_t maxVisibleMessages = 6;
    while (pocketDisplayMessages.size() > maxVisibleMessages)
        pocketDisplayMessages.erase(pocketDisplayMessages.begin());
}

static int clampPocketShape(int shape)
{
    return shape == POCKET_SHAPE_SQUARE ? POCKET_SHAPE_SQUARE : POCKET_SHAPE_CIRCLE;
}

static int getPocketSize(int pocketIndex)
{
    return max(1, pocketSize[pocketIndex]);
}

static Point2f getPocketCenter(int pocketIndex)
{
    return Point2f(
        static_cast<float>(pocketX[pocketIndex]),
        static_cast<float>(pocketY[pocketIndex])
    );
}

static float pocketDistanceMetricPoint(Point2f point, int pocketIndex)
{
    Point2f pocket = getPocketCenter(pocketIndex);

    float dx = point.x - pocket.x;
    float dy = point.y - pocket.y;

    if (clampPocketShape(pocketShapeMode) == POCKET_SHAPE_SQUARE)
        return max(fabsf(dx), fabsf(dy));

    return sqrtf(dx * dx + dy * dy);
}

static float pocketDistanceMetric(const BallInfo& ball, int pocketIndex)
{
    return pocketDistanceMetricPoint(Point2f(static_cast<float>(ball.x), static_cast<float>(ball.y)), pocketIndex);
}

static bool isPointInsidePocket(Point2f point, int pocketIndex, float extraMargin)
{
    return pocketDistanceMetricPoint(point, pocketIndex) < static_cast<float>(getPocketSize(pocketIndex)) + extraMargin;
}

static bool isBallInsidePocket(const BallInfo& ball, int pocketIndex)
{
    return isPointInsidePocket(Point2f(static_cast<float>(ball.x), static_cast<float>(ball.y)), pocketIndex, 0.0f);
}

#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY
// Runtime-tunable mirror of the config.h defaults; adjustable live from the
// dedicated Pocket Cluster Recovery window when POCKET_CLUSTER_TUNING_WINDOW
// is enabled.
static int gPocketClusterRecovery = POCKET_CLUSTER_RECOVERY;
static int gPocketClusterOverhangMarginPx = POCKET_CLUSTER_OVERHANG_MARGIN_PX;
static int gPocketClusterMinRadiusRelaxPx = POCKET_CLUSTER_MIN_RADIUS_RELAX_PX;
static int gPocketClusterAspectRelaxPercent = POCKET_CLUSTER_ASPECT_RELAX_PERCENT;

#if POCKET_CLUSTER_TUNING_WINDOW
static const char* POCKET_CLUSTER_WINDOW = "Pocket Cluster Recovery";
#endif
#endif

bool isPocketClusterRecoveryEnabled()
{
#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY
    return gPocketClusterRecovery != 0;
#else
    return false;
#endif
}

static int getPocketClusterOverhangMarginPx()
{
#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY
    return max(0, gPocketClusterOverhangMarginPx);
#else
    return 0;
#endif
}

int getPocketClusterMinRadiusRelaxPx()
{
#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY
    return max(0, gPocketClusterMinRadiusRelaxPx);
#else
    return 0;
#endif
}

int getPocketClusterAspectRelaxPercent()
{
#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY
    return max(0, gPocketClusterAspectRelaxPercent);
#else
    return 0;
#endif
}

int getPocketClusterMergeDistancePercent()
{
#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY
    if (!isPocketClusterRecoveryEnabled())
        return 100;

    return max(0, min(100, static_cast<int>(POCKET_CLUSTER_MERGE_DISTANCE_PERCENT)));
#else
    return 100;
#endif
}

void createPocketClusterTrackbars()
{
#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY && POCKET_CLUSTER_TUNING_WINDOW
    namedWindow(POCKET_CLUSTER_WINDOW, WINDOW_NORMAL);
    resizeWindow(POCKET_CLUSTER_WINDOW, POCKET_CLUSTER_WINDOW_WIDTH, POCKET_CLUSTER_WINDOW_HEIGHT);

    createTrackbar("Enable", POCKET_CLUSTER_WINDOW, &gPocketClusterRecovery, 1);
    createTrackbar("Overhang MarginPx", POCKET_CLUSTER_WINDOW, &gPocketClusterOverhangMarginPx, 60);
    createTrackbar("MinRadius RelaxPx", POCKET_CLUSTER_WINDOW, &gPocketClusterMinRadiusRelaxPx, 40);
    createTrackbar("Aspect RelaxPercent", POCKET_CLUSTER_WINDOW, &gPocketClusterAspectRelaxPercent, 150);
#endif
}

void updatePocketClusterTrackbars()
{
#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY && POCKET_CLUSTER_TUNING_WINDOW
    gPocketClusterRecovery = gPocketClusterRecovery != 0 ? 1 : 0;
    gPocketClusterOverhangMarginPx = max(0, gPocketClusterOverhangMarginPx);
    gPocketClusterMinRadiusRelaxPx = max(0, gPocketClusterMinRadiusRelaxPx);
    gPocketClusterAspectRelaxPercent = max(0, gPocketClusterAspectRelaxPercent);
#endif
}

bool isPointInsideAnyPocketZone(Point center)
{
#if POCKET_DETECTION
    Point2f point(static_cast<float>(center.x), static_cast<float>(center.y));

    for (int pocketIndex = 0; pocketIndex < POCKET_COUNT; pocketIndex++)
    {
        if (isPointInsidePocket(point, pocketIndex, 0.0f))
            return true;
    }

    return false;
#else
    (void)center;
    return false;
#endif
}

bool isBallAcceptedByTableMaskWithPocketRecovery(Point center, int radius, const Size& frameSize)
{
    // Never stricter than before: any ball the existing full-ball-inside test
    // already accepts is accepted here unchanged.
    if (isBallInsideTableMask(center, radius, frameSize))
        return true;

#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY
    // isBallInsideTableMask() above already returns true whenever the table
    // mask is disabled, so reaching here means the mask is enabled and the
    // strict test genuinely failed.

    if (!isPocketClusterRecoveryEnabled())
        return false;

    // The overhang tolerance is local to pocket mouths: only a detection whose
    // center sits inside a pocket capture zone is eligible for the relaxed edge
    // test. Clustered balls jammed at the pocket are exactly this case.
    if (!isPointInsideAnyPocketZone(center))
        return false;

    const vector<Point> polygon = getScaledTableMaskPolygon(frameSize);
    const double distance = pointPolygonTest(polygon, center, true);

    // Hard ghost-ball guard: the center must remain on the playfield
    // (distance >= 0). Only up to the configured margin of the rim may
    // overhang the straight mask edge toward the pocket. A detection whose
    // center is off the table is always rejected, so balls that are not on the
    // table can never be invented by this relaxation.
    const double requiredInside = max(0.0, static_cast<double>(radius) - getPocketClusterOverhangMarginPx());
    return distance >= requiredInside;
#else
    return false;
#endif
}

static bool ballPathCrossesPocket(const BallInfo& ball, int pocketIndex)
{
#if POCKET_USE_TRAJECTORY_CATCH
    if (!ball.hasPreviousPosition)
        return false;

    Point2f start(static_cast<float>(ball.prevX), static_cast<float>(ball.prevY));
    Point2f end(static_cast<float>(ball.x), static_cast<float>(ball.y));

    float dx = end.x - start.x;
    float dy = end.y - start.y;
    float length = sqrtf(dx * dx + dy * dy);

    if (length <= 1.0f)
        return false;

    float margin = static_cast<float>(max(0, ball.r + POCKET_TRAJECTORY_MARGIN));
    int samples = max(3, static_cast<int>(ceil(length / max(1, ball.r))));

    for (int i = 0; i <= samples; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(samples);
        Point2f point(start.x + dx * t, start.y + dy * t);

        if (isPointInsidePocket(point, pocketIndex, margin))
            return true;
    }
#else
    (void)ball;
    (void)pocketIndex;
#endif

    return false;
}

static string buildPocketLabel(BallColor color, BallType type)
{
    BallInfo temp;

#if COLOR_DETECTION
    temp.color = color;
#endif

#if TYPE_DETECTION
    temp.type = type;
#endif

    string label = getBallLabel(temp);

    if (label.empty())
        label = "Unknown";

    return label;
}

static void clearPocketCandidate(int pocketIndex, int ballIndex)
{
    if (pocketIndex < 0 || pocketIndex >= POCKET_COUNT)
        return;

    if (ballIndex < 0 || ballIndex >= MAX_BALL_NUMBER)
        return;

    candidateActive[pocketIndex][ballIndex] = false;
    candidateMissingFrames[pocketIndex][ballIndex] = 0;
    candidateColor[pocketIndex][ballIndex] = BallColor::Unknown;
    candidateType[pocketIndex][ballIndex] = BallType::Unknown;
    candidateFast[pocketIndex][ballIndex] = false;
    candidateCountDropObserved[pocketIndex][ballIndex] = false;
    candidateLabel[pocketIndex][ballIndex] = "Unknown";
}

static void clearBallCandidatesEverywhere(int ballIndex)
{
    if (ballIndex < 0 || ballIndex >= MAX_BALL_NUMBER)
        return;

    for (int pocketIndex = 0; pocketIndex < POCKET_COUNT; pocketIndex++)
        clearPocketCandidate(pocketIndex, ballIndex);
}

static void clearPocketCandidates(int pocketIndex)
{
    for (int ballIndex = 0; ballIndex < MAX_BALL_NUMBER; ballIndex++)
        clearPocketCandidate(pocketIndex, ballIndex);
}

static bool hasPocketCandidateForBall(int ballIndex, int& pocketIndexOut, bool& fastOut)
{
    pocketIndexOut = -1;
    fastOut = false;

    if (ballIndex < 0 || ballIndex >= MAX_BALL_NUMBER)
        return false;

    for (int pocketIndex = 0; pocketIndex < POCKET_COUNT; pocketIndex++)
    {
        if (!candidateActive[pocketIndex][ballIndex])
            continue;

        pocketIndexOut = pocketIndex;
        fastOut = candidateFast[pocketIndex][ballIndex];
        return true;
    }

    return false;
}

bool hasActivePocketCandidateForBall(int ballIndex)
{
#if POCKET_DETECTION
    int pocketIndex = -1;
    bool fastCandidate = false;
    return hasPocketCandidateForBall(ballIndex, pocketIndex, fastCandidate);
#else
    (void)ballIndex;
    return false;
#endif
}

static bool colorTypeCompatibleWithLostCandidate(
    const LostPocketCandidate& candidate,
    const BallInfo& ball
)
{
#if POCKET_REAPPEAR_REQUIRE_COLOR_MATCH
#if COLOR_DETECTION
    if (candidate.color != BallColor::Unknown &&
        ball.color != BallColor::Unknown &&
        candidate.color != ball.color)
    {
        return false;
    }
#endif

#if TYPE_DETECTION
    if (candidate.type != BallType::Unknown &&
        ball.type != BallType::Unknown &&
        candidate.type != ball.type)
    {
        return false;
    }
#endif
#else
    (void)candidate;
    (void)ball;
#endif

    return true;
}

// A standard pool rack has only one ball for each color/type pair (for
// example Yellow+Solid and Yellow+Striped). If that same identity is visible
// anywhere on the table, a pending lost-ball candidate bounced out of the
// pocket or was temporarily re-indexed by the detector; it was not pocketed.
// Position-only cancellation is insufficient here because a moving ball can
// travel well beyond POCKET_REAPPEAR_*_DISTANCE during the 60-frame grace.
static bool hasTrackedMatchingIdentity(
    const LostPocketCandidate& candidate,
    const array<BallInfo, MAX_BALL_NUMBER>& Ball_info
)
{
#if COLOR_DETECTION
    if (candidate.color == BallColor::Unknown)
        return false;

    for (const BallInfo& ball : Ball_info)
    {
        if (!ball.tracked || ball.color != candidate.color)
            continue;

        // White and black are unique without a Solid/Striped type. Object
        // colors occur twice, so require the type as well to avoid cancelling
        // a solid candidate merely because its striped partner remains.
        if (candidate.color == BallColor::White || candidate.color == BallColor::Black)
            return true;

#if TYPE_DETECTION
        if (candidate.type != BallType::Unknown && ball.type == candidate.type)
            return true;
#endif
    }
#else
    (void)candidate;
    (void)Ball_info;
#endif

    return false;
}

static bool lostCandidateReappeared(
    const LostPocketCandidate& candidate,
    const array<BallInfo, MAX_BALL_NUMBER>& Ball_info
)
{
    if (hasTrackedMatchingIdentity(candidate, Ball_info))
        return true;

    if (candidate.ballIndex >= 0 && candidate.ballIndex < MAX_BALL_NUMBER)
    {
        const BallInfo& ball = Ball_info[candidate.ballIndex];

        if (ball.tracked)
        {
            Point2f current(static_cast<float>(ball.x), static_cast<float>(ball.y));
            float dx = current.x - candidate.lastPosition.x;
            float dy = current.y - candidate.lastPosition.y;
            float distance = sqrtf(dx * dx + dy * dy);

            if (distance <= static_cast<float>(POCKET_REAPPEAR_CANCEL_DISTANCE))
                return true;
        }
    }

    for (int i = 0; i < MAX_BALL_NUMBER; ++i)
    {
        if (i == candidate.ballIndex)
            continue;

        const BallInfo& ball = Ball_info[i];

        if (!ball.tracked)
            continue;

        if (!colorTypeCompatibleWithLostCandidate(candidate, ball))
            continue;

        Point2f current(static_cast<float>(ball.x), static_cast<float>(ball.y));
        float dx = current.x - candidate.lastPosition.x;
        float dy = current.y - candidate.lastPosition.y;
        float distance = sqrtf(dx * dx + dy * dy);

        if (distance <= static_cast<float>(POCKET_REAPPEAR_OTHER_BALL_DISTANCE))
            return true;
    }

    return false;
}

static void storePocketCandidate(
    const array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int pocketIndex,
    int ballIndex,
    bool fastCandidate
)
{
    if (pocketIndex < 0 || pocketIndex >= POCKET_COUNT)
        return;

    if (ballIndex < 0 || ballIndex >= MAX_BALL_NUMBER)
        return;

    const bool isNewCandidate = !candidateActive[pocketIndex][ballIndex];
    candidateActive[pocketIndex][ballIndex] = true;
    candidateMissingFrames[pocketIndex][ballIndex] = 0;
    candidateFast[pocketIndex][ballIndex] = candidateFast[pocketIndex][ballIndex] || fastCandidate;
    candidateCountDropObserved[pocketIndex][ballIndex] = false;

    // Preserve the identity from the first frame in the pocket zone. Color
    // and type sampling gets least reliable at the dark pocket edge; replacing
    // these fields on every frame made the helper show whichever noisy color
    // happened to be measured immediately before the ball disappeared.
    if (!isNewCandidate)
        return;

#if COLOR_DETECTION
    candidateColor[pocketIndex][ballIndex] = Ball_info[ballIndex].color;
#else
    candidateColor[pocketIndex][ballIndex] = BallColor::Unknown;
#endif

#if TYPE_DETECTION
    candidateType[pocketIndex][ballIndex] = Ball_info[ballIndex].type;
#else
    candidateType[pocketIndex][ballIndex] = BallType::Unknown;
#endif

    candidateLabel[pocketIndex][ballIndex] = buildPocketLabel(
        candidateColor[pocketIndex][ballIndex],
        candidateType[pocketIndex][ballIndex]
    );
}

static PocketEvent createPocketEvent(
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int& ballsInGame,
    int pocketIndex,
    int ballIndex
)
{
    BallColor finalColor = BallColor::Unknown;
    BallType finalType = BallType::Unknown;

    if (pocketIndex >= 0 && pocketIndex < POCKET_COUNT && ballIndex >= 0 && ballIndex < MAX_BALL_NUMBER)
    {
        finalColor = candidateColor[pocketIndex][ballIndex];
        finalType = candidateType[pocketIndex][ballIndex];
    }

    string finalLabel = buildPocketLabel(finalColor, finalType);

    PocketEvent event;
    event.pocketIndex = pocketIndex;
    event.color = finalColor;
    event.type = finalType;
    event.label = finalLabel;

    if (ballIndex >= 0 && ballIndex < MAX_BALL_NUMBER)
    {
        BallInfo& ball = Ball_info[ballIndex];

        ball.x = 0;
        ball.y = 0;
        ball.r = 0;
        ball.prevX = 0;
        ball.prevY = 0;
        ball.hasPreviousPosition = false;
        ball.seenFrames = 0;
        ball.lostFrames = 0;
        ball.yoloConfidence = 0.0f;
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

#if DECREASE_BALL_COUNT_ON_POCKET
    if (finalColor != BallColor::White)
    {
        if (ballsInGame > 0)
            ballsInGame--;
    }
#endif

#if POCKET_CONSOLE_OUTPUT
    cout << finalLabel << " pocketed in pocket " << pocketIndex << endl;
#endif

    addPocketDisplayMessage(pocketIndex, finalLabel);

    clearBallCandidatesEverywhere(ballIndex);

    return event;
}

static PocketEvent createPocketEventFromLostCandidate(
    int& ballsInGame,
    const LostPocketCandidate& candidate
)
{
    PocketEvent event;
    event.pocketIndex = candidate.pocketIndex;
    event.color = candidate.color;
    event.type = candidate.type;
    event.label = candidate.label.empty() ? "Unknown" : candidate.label;

#if DECREASE_BALL_COUNT_ON_POCKET
    if (event.color != BallColor::White)
    {
        if (ballsInGame > 0)
            ballsInGame--;
    }
#endif

#if POCKET_CONSOLE_OUTPUT
    cout << event.label << " pocketed in pocket " << event.pocketIndex << endl;
#endif

    addPocketDisplayMessage(event.pocketIndex, event.label);

    return event;
}

void registerLostBallPocketCandidate(const BallInfo& ball, int ballIndex)
{
#if POCKET_DETECTION && POCKET_SCORE_LOST_BALL_TRAJECTORY
    if (!ball.tracked)
        return;

    int bestPocket = -1;
    bool fastCandidate = false;

#if POCKET_REQUIRE_CANDIDATE_BEFORE_SCORE
    bool hadCandidate = hasPocketCandidateForBall(ballIndex, bestPocket, fastCandidate);
#else
    bool hadCandidate = false;
#endif

    bool crossedPocket = false;
    int crossedPocketIndex = -1;
    float crossedBestDistance = 1e30f;

    for (int pocketIndex = 0; pocketIndex < POCKET_COUNT; pocketIndex++)
    {
        bool crossed = ballPathCrossesPocket(ball, pocketIndex);
        if (!crossed)
            continue;

        float distance = pocketDistanceMetric(ball, pocketIndex);
        if (distance < crossedBestDistance)
        {
            crossedBestDistance = distance;
            crossedPocketIndex = pocketIndex;
            crossedPocket = true;
        }
    }

    if (crossedPocket)
    {
        bestPocket = crossedPocketIndex;
        fastCandidate = true;
    }

#if POCKET_LOST_USE_CLOSEST_ONLY
    if (bestPocket < 0)
    {
        float bestDistance = 1e30f;
        for (int pocketIndex = 0; pocketIndex < POCKET_COUNT; pocketIndex++)
        {
            float looseMargin = static_cast<float>(max(0, ball.r + POCKET_TRAJECTORY_MARGIN));
            bool inside = isPointInsidePocket(
                Point2f(static_cast<float>(ball.x), static_cast<float>(ball.y)),
                pocketIndex,
                looseMargin
            );

            if (!inside)
                continue;

            float distance = pocketDistanceMetric(ball, pocketIndex);
            if (distance < bestDistance)
            {
                bestDistance = distance;
                bestPocket = pocketIndex;
                fastCandidate = false;
            }
        }
    }
#endif

#if POCKET_REQUIRE_CANDIDATE_BEFORE_SCORE
    if (!hadCandidate && !crossedPocket)
        return;
#endif

    if (bestPocket < 0)
        return;

    clearBallCandidatesEverywhere(ballIndex);

    LostPocketCandidate candidate;
    candidate.pocketIndex = bestPocket;
    candidate.ballIndex = ballIndex;
    candidate.missingFrames = 0;
    candidate.threshold = fastCandidate ? POCKET_FAST_MISSING_FRAME_THRESHOLD : POCKET_MISSING_FRAME_THRESHOLD;
    candidate.lastPosition = Point2f(static_cast<float>(ball.x), static_cast<float>(ball.y));

#if COLOR_DETECTION
    candidate.color = ball.color;
#else
    candidate.color = BallColor::Unknown;
#endif

#if TYPE_DETECTION
    candidate.type = ball.type;
#else
    candidate.type = BallType::Unknown;
#endif

    candidate.label = buildPocketLabel(candidate.color, candidate.type);
    candidate.countDropObserved = false;

    for (const LostPocketCandidate& existing : lostPocketCandidates)
    {
        if (existing.ballIndex == candidate.ballIndex)
            return;
    }

    lostPocketCandidates.push_back(candidate);
#else
    (void)ball;
    (void)ballIndex;
#endif
}

void createPocketTrackbars()
{
#if POCKET_DETECTION && POCKET_TUNING_WINDOW
    namedWindow("Pocket Controls", WINDOW_NORMAL);
    resizeWindow("Pocket Controls", POCKET_WINDOW_WIDTH, POCKET_WINDOW_HEIGHT);

    createTrackbar("Shape 0Circle 1Square", "Pocket Controls", nullptr, 1);
    setTrackbarPos("Shape 0Circle 1Square", "Pocket Controls", clampPocketShape(pocketShapeMode));

    for (int i = 0; i < POCKET_COUNT; i++)
    {
        string prefix = "P" + to_string(i);

        createTrackbar(prefix + " X", "Pocket Controls", nullptr, CAMERA_WIDTH);
        createTrackbar(prefix + " Y", "Pocket Controls", nullptr, CAMERA_HEIGHT);
        createTrackbar(prefix + " Size", "Pocket Controls", nullptr, max(CAMERA_WIDTH, CAMERA_HEIGHT));

        setTrackbarPos(prefix + " X", "Pocket Controls", pocketX[i]);
        setTrackbarPos(prefix + " Y", "Pocket Controls", pocketY[i]);
        setTrackbarPos(prefix + " Size", "Pocket Controls", getPocketSize(i));
    }
#endif
}

static void readPocketTrackbars()
{
#if POCKET_DETECTION && POCKET_TUNING_WINDOW
    pocketShapeMode = clampPocketShape(getTrackbarPos("Shape 0Circle 1Square", "Pocket Controls"));

    for (int i = 0; i < POCKET_COUNT; i++)
    {
        string prefix = "P" + to_string(i);

        pocketX[i] = getTrackbarPos(prefix + " X", "Pocket Controls");
        pocketY[i] = getTrackbarPos(prefix + " Y", "Pocket Controls");
        pocketSize[i] = max(1, getTrackbarPos(prefix + " Size", "Pocket Controls"));
    }
#endif
}

vector<TunedConfigValue> getPocketTunedValues()
{
    vector<TunedConfigValue> values;

#if POCKET_DETECTION && POCKET_TUNING_WINDOW
    readPocketTrackbars();

    values.push_back({ "POCKET_SHAPE_MODE", to_string(clampPocketShape(pocketShapeMode)) });

    for (int i = 0; i < POCKET_COUNT; i++)
    {
        string macroPrefix = "POCKET_" + to_string(i);

        values.push_back({ macroPrefix + "_X", to_string(pocketX[i]) });
        values.push_back({ macroPrefix + "_Y", to_string(pocketY[i]) });
        values.push_back({ macroPrefix + "_SIZE", to_string(getPocketSize(i)) });
    }
#endif

#if POCKET_DETECTION && POCKET_CLUSTER_RECOVERY && POCKET_CLUSTER_TUNING_WINDOW
    updatePocketClusterTrackbars();

    values.push_back({ "POCKET_CLUSTER_RECOVERY", to_string(gPocketClusterRecovery) });
    values.push_back({ "POCKET_CLUSTER_OVERHANG_MARGIN_PX", to_string(gPocketClusterOverhangMarginPx) });
    values.push_back({ "POCKET_CLUSTER_MIN_RADIUS_RELAX_PX", to_string(gPocketClusterMinRadiusRelaxPx) });
    values.push_back({ "POCKET_CLUSTER_ASPECT_RELAX_PERCENT", to_string(gPocketClusterAspectRelaxPercent) });
#endif

    return values;
}

#if !POCKET_MULTI_CANDIDATES
static int findClosestBallInPocket(
    const array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int pocketIndex
)
{
    int bestBallIndex = -1;
    float bestDistance = static_cast<float>(getPocketSize(pocketIndex));

    for (int ballIndex = 0; ballIndex < MAX_BALL_NUMBER; ballIndex++)
    {
        const BallInfo& ball = Ball_info[ballIndex];

        if (!ball.tracked)
            continue;

        float distance = pocketDistanceMetric(ball, pocketIndex);

        if (distance < bestDistance)
        {
            bestDistance = distance;
            bestBallIndex = ballIndex;
        }
    }

    return bestBallIndex;
}
#endif

vector<PocketEvent> updatePockets(
    array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int& ballsInGame
)
{
    vector<PocketEvent> pocketedThisFrame;

#if POCKET_DETECTION
    readPocketTrackbars();

    int currentTrackedCount = countTrackedPocketBalls(Ball_info);
    bool trackedCountDropped = lastPocketTrackedCount >= 0 && currentTrackedCount < lastPocketTrackedCount;

    for (auto it = lostPocketCandidates.begin(); it != lostPocketCandidates.end(); )
    {
        if (lostCandidateReappeared(*it, Ball_info))
        {
            it = lostPocketCandidates.erase(it);
            continue;
        }

        if (trackedCountDropped)
            it->countDropObserved = true;

        it->missingFrames++;

        if (it->missingFrames >= max(1, it->threshold))
        {
            if (pocketCountGateSatisfied(it->countDropObserved))
                pocketedThisFrame.push_back(createPocketEventFromLostCandidate(ballsInGame, *it));

            it = lostPocketCandidates.erase(it);
        }
        else
        {
            ++it;
        }
    }

    for (int pocketIndex = 0; pocketIndex < POCKET_COUNT; pocketIndex++)
    {
#if POCKET_MULTI_CANDIDATES
        for (int ballIndex = 0; ballIndex < MAX_BALL_NUMBER; ballIndex++)
        {
            const BallInfo& ball = Ball_info[ballIndex];

            if (!ball.tracked)
                continue;

            if (isBallInsidePocket(ball, pocketIndex))
            {
                storePocketCandidate(Ball_info, pocketIndex, ballIndex, false);
            }
            else if (ballPathCrossesPocket(ball, pocketIndex))
            {
                storePocketCandidate(Ball_info, pocketIndex, ballIndex, true);
            }
        }
#else
        int closestBallIndex = findClosestBallInPocket(Ball_info, pocketIndex);

        if (closestBallIndex != -1)
        {
            clearPocketCandidates(pocketIndex);
            storePocketCandidate(Ball_info, pocketIndex, closestBallIndex, false);
        }
#endif

        for (int ballIndex = 0; ballIndex < MAX_BALL_NUMBER; ballIndex++)
        {
            if (!candidateActive[pocketIndex][ballIndex])
                continue;

            if (ballIndex >= MAX_BALL_NUMBER)
            {
                clearPocketCandidate(pocketIndex, ballIndex);
                continue;
            }

            BallInfo& candidateBall = Ball_info[ballIndex];

            if (candidateBall.tracked)
            {
                bool insidePocket = isBallInsidePocket(candidateBall, pocketIndex);
                bool stillCrossingPocket = candidateFast[pocketIndex][ballIndex] &&
                    ballPathCrossesPocket(candidateBall, pocketIndex);

                // A fast/trajectory candidate may be visible just outside the pocket
                // on the frame where its path crossed the pocket zone. Do not clear
                // it in the same update, otherwise trajectory catch is ineffective.
                if (!insidePocket && !stillCrossingPocket)
                    clearPocketCandidate(pocketIndex, ballIndex);
                else
                    candidateMissingFrames[pocketIndex][ballIndex] = 0;

                continue;
            }

            if (trackedCountDropped)
                candidateCountDropObserved[pocketIndex][ballIndex] = true;

            candidateMissingFrames[pocketIndex][ballIndex]++;

            int missingThreshold = candidateFast[pocketIndex][ballIndex]
                ? POCKET_FAST_MISSING_FRAME_THRESHOLD
                : POCKET_MISSING_FRAME_THRESHOLD;

            if (candidateMissingFrames[pocketIndex][ballIndex] >= missingThreshold)
            {
                if (pocketCountGateSatisfied(candidateCountDropObserved[pocketIndex][ballIndex]))
                {
                    PocketEvent event = createPocketEvent(Ball_info, ballsInGame, pocketIndex, ballIndex);
                    pocketedThisFrame.push_back(event);
                }
                else
                {
                    clearPocketCandidate(pocketIndex, ballIndex);
                }
            }
        }
    }
#endif

#if POCKET_DETECTION
    lastPocketTrackedCount = countTrackedPocketBalls(Ball_info);
#endif

    return pocketedThisFrame;
}

static int countPocketCandidates(int pocketIndex)
{
    int count = 0;

    if (pocketIndex < 0 || pocketIndex >= POCKET_COUNT)
        return 0;

    for (int ballIndex = 0; ballIndex < MAX_BALL_NUMBER; ballIndex++)
    {
        if (candidateActive[pocketIndex][ballIndex])
            count++;
    }

    return count;
}

static string firstPocketCandidateLabel(int pocketIndex)
{
    if (pocketIndex < 0 || pocketIndex >= POCKET_COUNT)
        return "Unknown";

    for (int ballIndex = 0; ballIndex < MAX_BALL_NUMBER; ballIndex++)
    {
        if (candidateActive[pocketIndex][ballIndex])
            return candidateLabel[pocketIndex][ballIndex];
    }

    return "Unknown";
}

void drawPockets(Mat& frame)
{
#if POCKET_DETECTION
#if POCKET_TUNING_WINDOW
    readPocketTrackbars();
#endif

    for (int i = 0; i < POCKET_COUNT; i++)
    {
        Point center(pocketX[i], pocketY[i]);
        int size = getPocketSize(i);
        Scalar pocketColor(0, 165, 255);

        if (clampPocketShape(pocketShapeMode) == POCKET_SHAPE_SQUARE)
        {
            Rect square(
                center.x - size,
                center.y - size,
                size * 2,
                size * 2
            );
            rectangle(frame, square, pocketColor, 2);
        }
        else
        {
            circle(frame, center, size, pocketColor, 2);
        }

        putText(
            frame,
            "P" + to_string(i),
            Point(center.x + 5, center.y - 5),
            FONT_HERSHEY_SIMPLEX,
            0.6,
            pocketColor,
            2
        );

        int candidateCount = countPocketCandidates(i);

        if (candidateCount > 0)
        {
            string text = candidateCount == 1
                ? "candidate: " + firstPocketCandidateLabel(i)
                : "candidates: " + to_string(candidateCount);

            putText(
                frame,
                text,
                Point(center.x - 65, center.y + 25),
                FONT_HERSHEY_SIMPLEX,
                0.45,
                Scalar(0, 80, 255),
                1
            );
        }

    }

    const int messageX = 20;
    const int messageStartY = max(40, frame.rows / 2);
    const int messageLineGap = 32;
    const Scalar messageColor(0, 165, 255);

    for (size_t i = 0; i < pocketDisplayMessages.size(); )
    {
        PocketDisplayMessage& message = pocketDisplayMessages[i];

        if (message.countdown <= 0)
        {
            pocketDisplayMessages.erase(pocketDisplayMessages.begin() + i);
            continue;
        }

        putText(
            frame,
            message.text,
            Point(messageX, messageStartY + static_cast<int>(i) * messageLineGap),
            FONT_HERSHEY_SIMPLEX,
            0.8,
            messageColor,
            2
        );

        message.countdown--;
        i++;
    }
#endif
}

void resetPockets()
{
    lostPocketCandidates.clear();

    for (int pocketIndex = 0; pocketIndex < POCKET_COUNT; pocketIndex++)
    {
        clearPocketCandidates(pocketIndex);
    }

    pocketDisplayMessages.clear();
    lastPocketTrackedCount = -1;
}
