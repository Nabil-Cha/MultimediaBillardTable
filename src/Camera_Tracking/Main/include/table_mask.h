#pragma once

#include <opencv2/core.hpp>
#include <vector>

#include "config_writer.h"

void createTableMaskTrackbars();
std::vector<cv::Point> getTableMaskPolygon();
std::vector<cv::Point> getScaledTableMaskPolygon(const cv::Size& frameSize);
cv::Rect getTableMaskBoundingRectForFrame(const cv::Mat& frame);
bool isTableMaskEnabled();
bool isBallInsideTableMask(cv::Point center, int radius);
bool isBallInsideTableMask(cv::Point center, int radius, const cv::Size& frameSize);
void drawTableMaskPreview(cv::Mat& frame);

// Current live values of the Table Mask Controls sliders (empty if that
// window is not compiled in). Used by the "save tuning to config.h" keybinding.
std::vector<TunedConfigValue> getTableMaskTunedValues();
