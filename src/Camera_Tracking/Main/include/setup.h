#pragma once

#include <opencv2/videoio.hpp>

void printControls();

bool setupCamera(cv::VideoCapture& cap);

void createTrackbars(
    int minDist,
    int edge,
    int accum,
    int minRadius,
    int maxRadius,
    int beta,
    int alpha,
    int threshold
);

void readTrackbars(
    int& minDist,
    int& edge,
    int& accum,
    int& minRadius,
    int& maxRadius,
    int& beta,
    int& alpha,
    int& threshold
);
