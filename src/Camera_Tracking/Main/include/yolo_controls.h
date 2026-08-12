#pragma once

#include <vector>

#include "config_writer.h"

void createYoloTrackbars();
void updateYoloTrackbars();

int getYoloMaxBalls();
int getYoloConfidencePercent();
int getYoloBallRadius();
int getYoloMinDetectedRadius();
int getYoloMaxDetectedRadius();
int getYoloMergeDistancePx();
int getYoloMergeDistanceRadiusX10();
int getYoloAutoConfidenceStartPercent();
int getYoloAutoConfidenceMinPercent();
int getYoloAutoConfidenceStepPercent();
float getYoloNmsThreshold();
int getYoloAspectRatioPercent();
int getYoloMotionThreshold();
int getYoloCooldownFrames();
int getYoloTrackingDeadzonePx();

bool getYoloMergeDuplicatesEnabled();
bool getYoloAutoConfidenceEnabled();
bool getYoloBoxRadiusFilterEnabled();
bool getYoloRunOnMotionEnabled();
bool getYoloRunWhenBallsMissingEnabled();
bool getYoloLocalHoughConfirmEnabled();

bool isYoloBoxDebugVisible();
void setYoloBoxDebugVisible(bool value);
void toggleYoloBoxDebugVisible();
bool getYoloConfidenceLabelsEnabled();

// Current live values of the YOLO Detection Controls sliders (empty if not
// compiled in). Used by the "save tuning to config.h" keybinding.
std::vector<TunedConfigValue> getYoloTunedValues();
