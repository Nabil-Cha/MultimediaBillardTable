#pragma once

#include "config.h"
#include "tracking_info.h"

#include <string>
#include <vector>

struct BallData
{
    std::string colour;
    std::string type;
    std::string label;
    float x = 0.0f;
    float y = 0.0f;
};

struct PocketEventData
{
    int pocketIndex = -1;
    std::string colour;
};

struct CueData
{
    bool detected = false;
    int player = 0; // 0 = none, 1 = Player 1, 2 = Player 2
    float back_x = 0.0f;
    float back_y = 0.0f;
    float front_x = 0.0f;
    float front_y = 0.0f;
    float tip_x = 0.0f;
    float tip_y = 0.0f;
    float direction_x = 0.0f;
    float direction_y = 0.0f;
    float angle = 0.0f;
    float offset = 29.0f;
};

class TrackingPublisher
{
public:
    TrackingPublisher();
    ~TrackingPublisher();

    bool isReady() const;

    void send(
        const std::vector<BallData>& balls,
        const std::vector<PocketEventData>& pocketEvents,
        bool moving,
        const CueData& cue = {}
    );

private:
    std::string buildJson(
        const std::vector<BallData>& balls,
        const std::vector<PocketEventData>& events,
        bool moving,
        const CueData& cue
    );

    bool ready = false;

#ifdef _WIN32
    void* socketHandle = nullptr;
#else
    int socketHandle = -1;
#endif

    void* destination = nullptr;
};
