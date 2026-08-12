#pragma once

#include "config.h"

enum class BallColor
{
    Unknown,
    Yellow,
    Blue,
    Red,
    Purple,
    Orange,
    Green,
    Maroon,
    Black,
    White
};

enum class BallType
{
    Unknown,
    Solid,
    Striped
};

struct BallInfo
{
    int x = 0;
    int y = 0;
    int r = 0;
    int prevX = 0;
    int prevY = 0;
    bool hasPreviousPosition = false;
    int lastDetectionX = 0;
    int lastDetectionY = 0;
    bool hasDetectionPosition = false;
    float velocityX = 0.0f;
    float velocityY = 0.0f;
    int framesSinceDetection = 0;
    int predictionFrames = 0;
    int seenFrames = 0;
    int lostFrames = 0;
    int pendingCenterX = 0;
    int pendingCenterY = 0;
    int pendingCenterFrames = 0;
    float yoloConfidence = 0.0f;
    bool roiChanged = true;
    bool roiChangedSinceLastDetection = true;
    bool occlusionHeld = false;
    int occlusionFrames = 0;
    int occlusionRecoveryFrames = 0;
    double occlusionRecoveryStartSec = -1.0;

    BallColor color = BallColor::Unknown;
    BallColor backupColor = BallColor::Unknown;
    BallType type = BallType::Unknown;

    bool tracked = false;
    bool needsInfoUpdate = false;

    double whitePercent = 0.0;
    double cueWhitePercent = 0.0;
    double outerWhitePercent = 0.0;
    double colorPercent = 0.0;

#if ENHANCED_VISUALS
    bool locked = false;
#endif
};

inline void setBallColor(BallInfo& ball, BallColor color)
{
    ball.color = color;

    // Keep the last real object color as backup. This prevents a temporary
    // failed/white-only sample from wiping useful color information.
    if (color != BallColor::Unknown && color != BallColor::White)
        ball.backupColor = color;
}

inline void clearBallColor(BallInfo& ball)
{
    ball.color = BallColor::Unknown;
    ball.backupColor = BallColor::Unknown;
}
