#include "yolo_detector.h"
#include "table_mask.h"
#include "yolo_controls.h"
#include "pocket_detection.h"

#include <opencv2/imgproc.hpp>
#include <opencv2/dnn.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <mutex>

using namespace cv;
using namespace std;

static std::mutex gYoloDebugMutex;
static vector<YoloDetection> gLastAccepted;
static vector<YoloDetection> gLastRejected;
static double gLastInferenceMs = 0.0;
static bool gLastUsingCuda = false;
static int gLastConfidencePercent = YOLO_CONFIDENCE_PERCENT;
static string gLastRunReason = "none";

vector<Point> getYoloTablePolygon()
{
    return getTableMaskPolygon();
}

vector<YoloDetection> getLastYoloAcceptedDetections()
{
    lock_guard<mutex> lock(gYoloDebugMutex);
    return gLastAccepted;
}

vector<YoloDetection> getLastYoloRejectedDetections()
{
    lock_guard<mutex> lock(gYoloDebugMutex);
    return gLastRejected;
}

double getLastYoloInferenceMs()
{
    lock_guard<mutex> lock(gYoloDebugMutex);
    return gLastInferenceMs;
}

bool getLastYoloUsingCuda()
{
    lock_guard<mutex> lock(gYoloDebugMutex);
    return gLastUsingCuda;
}

int getLastYoloConfidencePercent()
{
    lock_guard<mutex> lock(gYoloDebugMutex);
    return gLastConfidencePercent;
}

void setLastYoloConfidencePercent(int confidencePercent)
{
    lock_guard<mutex> lock(gYoloDebugMutex);
    gLastConfidencePercent = max(0, min(100, confidencePercent));
}

string getLastYoloRunReason()
{
    lock_guard<mutex> lock(gYoloDebugMutex);
    return gLastRunReason;
}

vector<YoloDetection> mergeYoloDetections(const vector<YoloDetection>& input, int mergeDistancePx)
{
    if (input.empty() || mergeDistancePx <= 0)
        return input;

    vector<YoloDetection> sorted = input;
    sort(sorted.begin(), sorted.end(), [](const YoloDetection& a, const YoloDetection& b)
    {
        return a.confidence > b.confidence;
    });

    // Two genuinely distinct balls jammed together at a pocket mouth can have
    // centers closer than the normal same-ball duplicate-merge distance,
    // which would otherwise fuse them into a single detection and silently
    // drop one ball. Tighten the merge distance only for a candidate pair
    // where BOTH centers sit inside the same pocket zone; every other pair
    // anywhere else on the table keeps the exact original distance.
    int pocketMergeDistancePx = mergeDistancePx;
    int mergePercent = getPocketClusterMergeDistancePercent();
    if (mergePercent < 100)
        pocketMergeDistancePx = max(1, cvRound(mergeDistancePx * (mergePercent / 100.0)));

    vector<YoloDetection> merged;
    vector<bool> used(sorted.size(), false);

    for (size_t i = 0; i < sorted.size(); ++i)
    {
        if (used[i])
            continue;

        used[i] = true;

        int sumX = sorted[i].center.x;
        int sumY = sorted[i].center.y;
        int count = 1;
        float bestConf = sorted[i].confidence;
        Rect unionBox = sorted[i].box;

        bool iInPocketZone = pocketMergeDistancePx < mergeDistancePx && isPointInsideAnyPocketZone(sorted[i].center);

        for (size_t j = i + 1; j < sorted.size(); ++j)
        {
            if (used[j])
                continue;

            int dx = sorted[j].center.x - sorted[i].center.x;
            int dy = sorted[j].center.y - sorted[i].center.y;
            double distance = sqrt(static_cast<double>(dx * dx + dy * dy));

            int allowedDistance = mergeDistancePx;
            if (iInPocketZone && isPointInsideAnyPocketZone(sorted[j].center))
                allowedDistance = pocketMergeDistancePx;

            if (distance <= allowedDistance)
            {
                used[j] = true;
                sumX += sorted[j].center.x;
                sumY += sorted[j].center.y;
                count++;
                bestConf = max(bestConf, sorted[j].confidence);
                unionBox |= sorted[j].box;
            }
        }

        YoloDetection out;
        out.center = Point(cvRound(static_cast<double>(sumX) / count), cvRound(static_cast<double>(sumY) / count));
        out.box = unionBox;
        out.confidence = bestConf;
        merged.push_back(out);
    }

    return merged;
}

#if DETECTION_MODE != 0 && HAVE_ONNXRUNTIME

YoloDetector::YoloDetector()
    : env_(ORT_LOGGING_LEVEL_WARNING, "YOLODetector"),
      memoryInfo_(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault))
{
}

static bool hasCudaProvider()
{
    vector<string> providers = Ort::GetAvailableProviders();
    return find(providers.begin(), providers.end(), "CUDAExecutionProvider") != providers.end();
}

bool YoloDetector::createSession(const string& modelPath, bool requestCuda)
{
    sessionOptions_ = Ort::SessionOptions{};
    sessionOptions_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    sessionOptions_.SetIntraOpNumThreads(1);
    sessionOptions_.SetInterOpNumThreads(1);

    usingCuda_ = false;

    if (requestCuda)
    {
        if (!hasCudaProvider())
        {
#if YOLO_CONSOLE_OUTPUT
            cerr << "ONNX Runtime CUDAExecutionProvider is not available." << endl;
#endif
        }
        else
        {
            try
            {
                OrtCUDAProviderOptions cudaOptions{};
                cudaOptions.device_id = 0;
                sessionOptions_.AppendExecutionProvider_CUDA(cudaOptions);
                usingCuda_ = true;
#if YOLO_CONSOLE_OUTPUT
                cout << "Using ONNX Runtime CUDAExecutionProvider." << endl;
#endif
            }
            catch (const Ort::Exception& e)
            {
                usingCuda_ = false;
#if YOLO_CONSOLE_OUTPUT
                cerr << "Failed to enable ONNX Runtime CUDA: " << e.what() << endl;
#endif
            }
        }
    }

    if (!usingCuda_ && !YOLO_ALLOW_CPU_FALLBACK)
        return false;

    try
    {
#ifdef _WIN32
        wstring widePath(modelPath.begin(), modelPath.end());
        session_ = make_unique<Ort::Session>(env_, widePath.c_str(), sessionOptions_);
#else
        session_ = make_unique<Ort::Session>(env_, modelPath.c_str(), sessionOptions_);
#endif
    }
    catch (const Ort::Exception& e)
    {
        if (usingCuda_ && YOLO_ALLOW_CPU_FALLBACK)
        {
#if YOLO_CONSOLE_OUTPUT
            cerr << "CUDA session creation failed. Retrying CPU: " << e.what() << endl;
#endif
            return createSession(modelPath, false);
        }

#if YOLO_CONSOLE_OUTPUT
        cerr << "Failed to create ONNX Runtime session: " << e.what() << endl;
#endif
        return false;
    }

#if YOLO_CONSOLE_OUTPUT
    if (!usingCuda_)
        cout << "Using ONNX Runtime CPUExecutionProvider." << endl;
#endif

    return true;
}

void YoloDetector::cacheInputOutputNames()
{
    inputNameStorage_.clear();
    outputNameStorage_.clear();
    inputNames_.clear();
    outputNames_.clear();

    Ort::AllocatorWithDefaultOptions allocator;

    size_t inputCount = session_->GetInputCount();
    size_t outputCount = session_->GetOutputCount();

    for (size_t i = 0; i < inputCount; ++i)
    {
        auto name = session_->GetInputNameAllocated(i, allocator);
        inputNameStorage_.push_back(name.get());
    }

    for (size_t i = 0; i < outputCount; ++i)
    {
        auto name = session_->GetOutputNameAllocated(i, allocator);
        outputNameStorage_.push_back(name.get());
    }

    for (const string& name : inputNameStorage_)
        inputNames_.push_back(name.c_str());

    for (const string& name : outputNameStorage_)
        outputNames_.push_back(name.c_str());
}

bool YoloDetector::load(const string& modelPath)
{
    if (!createSession(modelPath, USE_ONNXRUNTIME_CUDA != 0))
        return false;

    cacheInputOutputNames();

    if (inputNames_.empty() || outputNames_.empty())
        return false;

#if YOLO_CONSOLE_OUTPUT
    cout << "Loaded ONNX model: " << modelPath << endl;
#endif
    return true;
}

vector<YoloDetection> YoloDetector::detect(const Mat& frame, float confThreshold)
{
    vector<YoloDetection> result;

    if (!session_ || frame.empty())
        return result;

    Rect inferenceRect(0, 0, frame.cols, frame.rows);
    Mat inferenceFrame = frame;

    Mat resized;
    resize(inferenceFrame, resized, Size(YOLO_INPUT_SIZE, YOLO_INPUT_SIZE), 0, 0, INTER_LINEAR);
    cvtColor(resized, resized, COLOR_BGR2RGB);
    resized.convertTo(resized, CV_32F, 1.0 / 255.0);

    vector<float> inputTensorValues(3 * YOLO_INPUT_SIZE * YOLO_INPUT_SIZE);
    const int planeSize = YOLO_INPUT_SIZE * YOLO_INPUT_SIZE;

    for (int y = 0; y < YOLO_INPUT_SIZE; ++y)
    {
        const Vec3f* row = resized.ptr<Vec3f>(y);
        for (int x = 0; x < YOLO_INPUT_SIZE; ++x)
        {
            int idx = y * YOLO_INPUT_SIZE + x;
            inputTensorValues[idx] = row[x][0];
            inputTensorValues[planeSize + idx] = row[x][1];
            inputTensorValues[2 * planeSize + idx] = row[x][2];
        }
    }

    array<int64_t, 4> inputShape = {1, 3, YOLO_INPUT_SIZE, YOLO_INPUT_SIZE};

    Ort::Value inputTensor = Ort::Value::CreateTensor<float>(
        memoryInfo_,
        inputTensorValues.data(),
        inputTensorValues.size(),
        inputShape.data(),
        inputShape.size());

    auto t0 = chrono::high_resolution_clock::now();

    vector<Ort::Value> outputTensors;
    try
    {
        outputTensors = session_->Run(
            Ort::RunOptions{nullptr},
            inputNames_.data(),
            &inputTensor,
            1,
            outputNames_.data(),
            outputNames_.size());
    }
    catch (const Ort::Exception& e)
    {
#if YOLO_CONSOLE_OUTPUT
        cerr << "ONNX Runtime inference failed: " << e.what() << endl;
#endif
        return result;
    }

    auto t1 = chrono::high_resolution_clock::now();
    lastInferenceMs_ = chrono::duration<double, milli>(t1 - t0).count();
    {
        lock_guard<mutex> lock(gYoloDebugMutex);
        gLastInferenceMs = lastInferenceMs_;
        gLastUsingCuda = usingCuda_;
        gLastConfidencePercent = cvRound(confThreshold * 100.0f);
    }

    if (outputTensors.empty() || !outputTensors[0].IsTensor())
        return result;

    float* outputData = outputTensors[0].GetTensorMutableData<float>();
    vector<int64_t> shape = outputTensors[0].GetTensorTypeAndShapeInfo().GetShape();

    if (shape.size() != 3)
        return result;

    int d1 = static_cast<int>(shape[1]);
    int d2 = static_cast<int>(shape[2]);
    bool channelFirst = d1 < d2;
    int rows = channelFirst ? d2 : d1;
    int cols = channelFirst ? d1 : d2;

    if (cols < 5)
        return result;

    vector<Rect> boxes;
    vector<float> scores;

    float xScale = static_cast<float>(inferenceFrame.cols) / YOLO_INPUT_SIZE;
    float yScale = static_cast<float>(inferenceFrame.rows) / YOLO_INPUT_SIZE;

    for (int i = 0; i < rows; ++i)
    {
        float cx = 0.0f;
        float cy = 0.0f;
        float w = 0.0f;
        float h = 0.0f;
        float conf = 0.0f;

        if (channelFirst)
        {
            cx = outputData[0 * rows + i];
            cy = outputData[1 * rows + i];
            w = outputData[2 * rows + i];
            h = outputData[3 * rows + i];

            if (cols == 5)
                conf = outputData[4 * rows + i];
            else
            {
                for (int c = 4; c < cols; ++c)
                    conf = max(conf, outputData[c * rows + i]);
            }
        }
        else
        {
            const float* row = outputData + i * cols;
            cx = row[0];
            cy = row[1];
            w = row[2];
            h = row[3];

            if (cols == 5)
                conf = row[4];
            else
            {
                for (int c = 4; c < cols; ++c)
                    conf = max(conf, row[c]);
            }
        }

        if (conf < confThreshold)
            continue;

        int boxW = cvRound(w * xScale);
        int boxH = cvRound(h * yScale);
        int centerX = inferenceRect.x + cvRound(cx * xScale);
        int centerY = inferenceRect.y + cvRound(cy * yScale);

        Rect box(centerX - boxW / 2, centerY - boxH / 2, boxW, boxH);
        box &= Rect(0, 0, frame.cols, frame.rows);

        if (box.width <= 0 || box.height <= 0)
            continue;

        boxes.push_back(box);
        scores.push_back(conf);
    }

    vector<int> keep;
    dnn::NMSBoxes(boxes, scores, confThreshold, getYoloNmsThreshold(), keep);

    vector<YoloDetection> accepted;
    vector<YoloDetection> rejected;

    for (int idx : keep)
    {
        Rect box = boxes[idx];
        Point center(box.x + box.width / 2, box.y + box.height / 2);
        float conf = scores[idx];
        int estimatedRadius = cvRound((box.width + box.height) / 4.0);

        YoloDetection det{center, box, conf, false, ""};

        // A ball partially hidden behind a pocket mouth's jaw/shadow produces a
        // smaller, non-square box than the same fully visible ball elsewhere on
        // the table. Scope the aspect/radius tolerance to detections centered
        // inside a pocket zone only, and only relax the bound that partial
        // visibility actually violates (aspect ceiling, radius floor). The
        // radius ceiling that rejects hands/cues is never touched, anywhere.
        const bool pocketZoneRecoveryEligible =
            isPocketClusterRecoveryEnabled() && isPointInsideAnyPocketZone(center);

        int shortSide = max(1, min(box.width, box.height));
        int longSide = max(box.width, box.height);
        int aspectPercent = cvRound(100.0 * static_cast<double>(longSide) / shortSide);

        int aspectLimitPercent = getYoloAspectRatioPercent();
        if (pocketZoneRecoveryEligible)
            aspectLimitPercent += getPocketClusterAspectRelaxPercent();

        if (aspectPercent > aspectLimitPercent)
        {
            det.rejected = true;
            det.rejectReason = "aspect";
            rejected.push_back(det);
            continue;
        }

        if (getYoloBoxRadiusFilterEnabled())
        {
            int minRadius = getYoloMinDetectedRadius();
            if (pocketZoneRecoveryEligible)
                minRadius = max(1, minRadius - getPocketClusterMinRadiusRelaxPx());

            if (estimatedRadius < minRadius || estimatedRadius > getYoloMaxDetectedRadius())
            {
                det.rejected = true;
                det.rejectReason = "radius";
                rejected.push_back(det);
                continue;
            }
        }

        if (!isBallAcceptedByTableMaskWithPocketRecovery(center, getYoloBallRadius(), frame.size()))
        {
            det.rejected = true;
            det.rejectReason = "polygon";
            rejected.push_back(det);
            continue;
        }

        accepted.push_back(det);
    }

    if (getYoloMergeDuplicatesEnabled())
        accepted = mergeYoloDetections(accepted, getYoloMergeDistancePx());

    sort(accepted.begin(), accepted.end(), [](const YoloDetection& a, const YoloDetection& b)
    {
        return a.confidence > b.confidence;
    });

    {
        lock_guard<mutex> lock(gYoloDebugMutex);
        gLastAccepted = accepted;
        gLastRejected = rejected;
    }

    return accepted;
}

#endif
