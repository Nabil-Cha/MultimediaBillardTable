#include "table_mask.h"
#include "config.h"

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>

using namespace cv;
using namespace std;

static int gTableMaskX1 = TABLE_MASK_X1;
static int gTableMaskY1 = TABLE_MASK_Y1;
static int gTableMaskX2 = TABLE_MASK_X2;
static int gTableMaskY2 = TABLE_MASK_Y2;
static int gTableMaskX3 = TABLE_MASK_X3;
static int gTableMaskY3 = TABLE_MASK_Y3;
static int gTableMaskX4 = TABLE_MASK_X4;
static int gTableMaskY4 = TABLE_MASK_Y4;
static bool gTableMaskTrackbarsCreated = false;

static void syncTableMaskTrackbars()
{
#if TABLE_MASK_TUNING_WINDOW
    if (!gTableMaskTrackbarsCreated)
        return;

    if (getWindowProperty("Table Mask Controls", WND_PROP_VISIBLE) < 0)
        return;

    gTableMaskX1 = getTrackbarPos("P1 X", "Table Mask Controls");
    gTableMaskY1 = getTrackbarPos("P1 Y", "Table Mask Controls");
    gTableMaskX2 = getTrackbarPos("P2 X", "Table Mask Controls");
    gTableMaskY2 = getTrackbarPos("P2 Y", "Table Mask Controls");
    gTableMaskX3 = getTrackbarPos("P3 X", "Table Mask Controls");
    gTableMaskY3 = getTrackbarPos("P3 Y", "Table Mask Controls");
    gTableMaskX4 = getTrackbarPos("P4 X", "Table Mask Controls");
    gTableMaskY4 = getTrackbarPos("P4 Y", "Table Mask Controls");
#endif
}

bool isTableMaskEnabled()
{
    return TABLE_MASK_ENABLED != 0;
}

vector<Point> getTableMaskPolygon()
{
    syncTableMaskTrackbars();

    return {
        Point(gTableMaskX1, gTableMaskY1),
        Point(gTableMaskX2, gTableMaskY2),
        Point(gTableMaskX3, gTableMaskY3),
        Point(gTableMaskX4, gTableMaskY4)
    };
}

vector<Point> getScaledTableMaskPolygon(const Size& frameSize)
{
    vector<Point> polygon = getTableMaskPolygon();

    double sx = frameSize.width > 0 ? static_cast<double>(frameSize.width) / CAMERA_WIDTH : 1.0;
    double sy = frameSize.height > 0 ? static_cast<double>(frameSize.height) / CAMERA_HEIGHT : 1.0;

    for (Point& p : polygon)
    {
        p.x = cvRound(p.x * sx);
        p.y = cvRound(p.y * sy);
    }

    return polygon;
}

Rect getTableMaskBoundingRectForFrame(const Mat& frame)
{
    if (!isTableMaskEnabled() || frame.empty())
        return Rect(0, 0, frame.cols, frame.rows);

    vector<Point> polygon = getScaledTableMaskPolygon(frame.size());
    Rect rect = boundingRect(polygon);
    rect &= Rect(0, 0, frame.cols, frame.rows);

    if (rect.width <= 0 || rect.height <= 0)
        return Rect(0, 0, frame.cols, frame.rows);

    return rect;
}

bool isBallInsideTableMask(Point center, int radius, const Size& frameSize)
{
    if (!isTableMaskEnabled())
        return true;

    vector<Point> polygon = getScaledTableMaskPolygon(frameSize);
    double distance = pointPolygonTest(polygon, center, true);

#if TABLE_MASK_REQUIRE_FULL_BALL_INSIDE
    return distance >= radius;
#else
    return distance >= 0.0;
#endif
}

bool isBallInsideTableMask(Point center, int radius)
{
    return isBallInsideTableMask(center, radius, Size(CAMERA_WIDTH, CAMERA_HEIGHT));
}

void createTableMaskTrackbars()
{
#if TABLE_MASK_TUNING_WINDOW
    namedWindow("Table Mask Controls", WINDOW_NORMAL);
    resizeWindow("Table Mask Controls", TABLE_MASK_WINDOW_WIDTH, TABLE_MASK_WINDOW_HEIGHT);

    createTrackbar("P1 X", "Table Mask Controls", nullptr, CAMERA_WIDTH);
    createTrackbar("P1 Y", "Table Mask Controls", nullptr, CAMERA_HEIGHT);
    createTrackbar("P2 X", "Table Mask Controls", nullptr, CAMERA_WIDTH);
    createTrackbar("P2 Y", "Table Mask Controls", nullptr, CAMERA_HEIGHT);
    createTrackbar("P3 X", "Table Mask Controls", nullptr, CAMERA_WIDTH);
    createTrackbar("P3 Y", "Table Mask Controls", nullptr, CAMERA_HEIGHT);
    createTrackbar("P4 X", "Table Mask Controls", nullptr, CAMERA_WIDTH);
    createTrackbar("P4 Y", "Table Mask Controls", nullptr, CAMERA_HEIGHT);

    setTrackbarPos("P1 X", "Table Mask Controls", gTableMaskX1);
    setTrackbarPos("P1 Y", "Table Mask Controls", gTableMaskY1);
    setTrackbarPos("P2 X", "Table Mask Controls", gTableMaskX2);
    setTrackbarPos("P2 Y", "Table Mask Controls", gTableMaskY2);
    setTrackbarPos("P3 X", "Table Mask Controls", gTableMaskX3);
    setTrackbarPos("P3 Y", "Table Mask Controls", gTableMaskY3);
    setTrackbarPos("P4 X", "Table Mask Controls", gTableMaskX4);
    setTrackbarPos("P4 Y", "Table Mask Controls", gTableMaskY4);

    gTableMaskTrackbarsCreated = true;
#endif
}

void drawTableMaskPreview(Mat& frame)
{
#if TABLE_MASK_PREVIEW
    if (!isTableMaskEnabled() || frame.empty())
        return;

    vector<Point> polygon = getScaledTableMaskPolygon(frame.size());
    vector<vector<Point>> polygons = { polygon };
    polylines(frame, polygons, true, Scalar(255, 255, 0), 2);
#endif
}

vector<TunedConfigValue> getTableMaskTunedValues()
{
    vector<TunedConfigValue> values;

#if TABLE_MASK_TUNING_WINDOW
    syncTableMaskTrackbars();

    values.push_back({ "TABLE_MASK_X1", to_string(gTableMaskX1) });
    values.push_back({ "TABLE_MASK_Y1", to_string(gTableMaskY1) });
    values.push_back({ "TABLE_MASK_X2", to_string(gTableMaskX2) });
    values.push_back({ "TABLE_MASK_Y2", to_string(gTableMaskY2) });
    values.push_back({ "TABLE_MASK_X3", to_string(gTableMaskX3) });
    values.push_back({ "TABLE_MASK_Y3", to_string(gTableMaskY3) });
    values.push_back({ "TABLE_MASK_X4", to_string(gTableMaskX4) });
    values.push_back({ "TABLE_MASK_Y4", to_string(gTableMaskY4) });
#endif

    return values;
}
