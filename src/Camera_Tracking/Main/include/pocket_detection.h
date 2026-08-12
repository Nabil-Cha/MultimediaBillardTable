#pragma once

#include <opencv2/core.hpp>
#include <array>
#include <string>
#include <vector>

#include "config.h"
#include "config_writer.h"
#include "tracking_info.h"

struct PocketEvent
{
    int pocketIndex = -1;
    BallColor color = BallColor::Unknown;
    BallType type = BallType::Unknown;
    std::string label = "Unknown";
};

std::vector<PocketEvent> updatePockets(
    std::array<BallInfo, MAX_BALL_NUMBER>& Ball_info,
    int& ballsInGame
);

void createPocketTrackbars();

void drawPockets(cv::Mat& frame);

void resetPockets();

void registerLostBallPocketCandidate(const BallInfo& ball, int ballIndex);

// Read-only helper used by lightweight occlusion so pocket candidates are not held alive.
bool hasActivePocketCandidateForBall(int ballIndex);

// True when POCKET_CLUSTER_RECOVERY is compiled in and currently enabled
// (compile-time default, live-toggleable from the dedicated Pocket Cluster
// Recovery window). Shared master switch for every pocket-mouth
// partial-visibility relaxation.
bool isPocketClusterRecoveryEnabled();

// True if a point (typically a detection center) lies inside any pocket
// capture zone. Used to scope all pocket-mouth relaxations so they never
// apply anywhere else on the table.
bool isPointInsideAnyPocketZone(cv::Point center);

// Table-mask acceptance test for a fresh detector candidate, extended with the
// optional near-pocket overhang tolerance (POCKET_CLUSTER_RECOVERY). It first
// honors the strict full-ball-inside table-mask test unchanged; only a
// detection whose center sits inside a pocket zone may keep a small configurable
// rim overhang past the mask edge, and only while its center remains on the
// table so off-table ghost balls can never be created.
bool isBallAcceptedByTableMaskWithPocketRecovery(cv::Point center, int radius, const cv::Size& frameSize);

// Pocket-zone-only YOLO box-radius floor relaxation (POCKET_CLUSTER_RECOVERY).
// Never affects the max-radius ceiling, so hand/cue rejection is unaffected.
int getPocketClusterMinRadiusRelaxPx();

// Pocket-zone-only YOLO aspect-ratio ceiling relaxation (POCKET_CLUSTER_RECOVERY).
int getPocketClusterAspectRelaxPercent();

// Percent (0..100) of the normal YOLO duplicate-merge distance to use for a
// candidate pair where both centers sit inside the same pocket zone; 100
// when POCKET_CLUSTER_RECOVERY is compiled out or currently disabled, which
// callers can use directly as "no tightening applied".
int getPocketClusterMergeDistancePercent();

// Standalone "Pocket Cluster Recovery" tuning window: enable toggle, overhang
// margin, min-radius relax, and aspect relax. Separate from Pocket Controls
// (POCKET_TUNING_WINDOW), which only calibrates pocket position/size/shape.
void createPocketClusterTrackbars();
void updatePocketClusterTrackbars();

// Current live values of Pocket Controls (shape/position/size) and Pocket
// Cluster Recovery sliders (empty for windows not compiled in). Used by the
// "save tuning to config.h" keybinding.
std::vector<TunedConfigValue> getPocketTunedValues();
