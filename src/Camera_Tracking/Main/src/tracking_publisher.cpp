#include "tracking_publisher.h"

// Sends ball tracking data over UDP to the Python bridge (udp_to_mqtt.py),
// which forwards it to the MQTT broker so the Godot simulation can read it.

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN  // stops Windows.h pulling in the older winsock.h
    #endif

    #ifndef _HAS_STD_BYTE
    #define _HAS_STD_BYTE 0      // stops std::byte clashing with the Windows SDK byte type
    #endif

    #include <winsock2.h>
    #ifdef ACCESS_MASK
    #undef ACCESS_MASK           // remove Windows' definition so OpenCV's version wins
    #endif
#else
    // Linux / Mac socket headers
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define INVALID_SOCKET -1
    #define closesocket close
    typedef int SOCKET;
    typedef struct sockaddr_in SOCKADDR_IN;
#endif

#include <cstring>
#include <iostream>

using namespace std;

#define PUBLISHER_IP   "127.0.0.1"
#define PUBLISHER_PORT  5005

TrackingPublisher::TrackingPublisher()
{
#if TRACKING_PUBLISHER
#ifdef _WIN32
    // Initialise Winsock on Windows (required before any socket calls).
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == INVALID_SOCKET)
    {
#if PUBLISHER_CONSOLE_OUTPUT
        cerr << "TrackingPublisher: failed to create socket." << endl;
#endif
        return;
    }

    sockaddr_in* dest = new sockaddr_in;
    memset(dest, 0, sizeof(sockaddr_in));

    dest->sin_family = AF_INET;
    dest->sin_port = htons(PUBLISHER_PORT);
    dest->sin_addr.s_addr = inet_addr(PUBLISHER_IP);

#ifdef _WIN32
    socketHandle = reinterpret_cast<void*>(sock);
#else
    socketHandle = sock;
#endif

    destination = dest;
    ready = true;

#if PUBLISHER_CONSOLE_OUTPUT
    cout << "TrackingPublisher ready — sending to "
         << PUBLISHER_IP << ":" << PUBLISHER_PORT << endl;
#endif
#endif
}

TrackingPublisher::~TrackingPublisher()
{
#if TRACKING_PUBLISHER
    if (ready)
    {
#ifdef _WIN32
        SOCKET sock = reinterpret_cast<SOCKET>(socketHandle);
#else
        SOCKET sock = socketHandle;
#endif
        closesocket(sock);
    }

    if (destination != nullptr)
    {
        sockaddr_in* dest = reinterpret_cast<sockaddr_in*>(destination);
        delete dest;
        destination = nullptr;
    }

#ifdef _WIN32
    WSACleanup();
#endif
#endif
}

bool TrackingPublisher::isReady() const
{
    return ready;
}

void TrackingPublisher::send(
    const vector<BallData>& balls,
    const vector<PocketEventData>& pocketEvents,
    bool moving,
    const CueData& cue
)
{
#if TRACKING_PUBLISHER
    if (!ready || destination == nullptr)
        return;

    string json = buildJson(balls, pocketEvents, moving, cue);

#if PUBLISHER_CONSOLE_OUTPUT
    cout << "UDP Sent JSON: " << json << endl;
#endif

#ifdef _WIN32
    SOCKET sock = reinterpret_cast<SOCKET>(socketHandle);
#else
    SOCKET sock = socketHandle;
#endif

    sockaddr_in* dest = reinterpret_cast<sockaddr_in*>(destination);

    sendto(
        sock,
        json.c_str(),
        static_cast<int>(json.size()),
        0,
        reinterpret_cast<struct sockaddr*>(dest),
        sizeof(sockaddr_in)
    );
#endif
}

string TrackingPublisher::buildJson(
    const vector<BallData>& balls,
    const vector<PocketEventData>& events,
    bool moving,
    const CueData& cue
)
{
    string json = "{";

    json += "\"moving\":" + string(moving ? "true" : "false") + ",";

    json += "\"balls\":[";
    for (size_t i = 0; i < balls.size(); i++)
    {
        if (i > 0)
            json += ",";

        json += "{";
        json += "\"ballColor\":\"" + balls[i].colour + "\",";
        json += "\"ballType\":\"" + balls[i].type + "\",";
        json += "\"ballLabel\":\"" + balls[i].label + "\",";
        json += "\"x\":" + to_string(balls[i].x) + ",";
        json += "\"y\":" + to_string(balls[i].y);
        json += "}";
    }
    json += "],";

    json += "\"pocketEvents\":[";
    for (size_t i = 0; i < events.size(); i++)
    {
        if (i > 0)
            json += ",";

        json += "{";
        json += "\"ballColor\":\"" + events[i].colour + "\",";
        json += "\"pocket\":" + to_string(events[i].pocketIndex);
        json += "}";
    }
    json += "],";

    json += "\"cue\":{";
    json += "\"detected\":" + string(cue.detected ? "true" : "false") + ",";
    json += "\"player\":" + to_string(cue.player) + ",";
    json += "\"back_x\":" + to_string(cue.back_x) + ",";
    json += "\"back_y\":" + to_string(cue.back_y) + ",";
    json += "\"front_x\":" + to_string(cue.front_x) + ",";
    json += "\"front_y\":" + to_string(cue.front_y) + ",";
    json += "\"tip_x\":" + to_string(cue.tip_x) + ",";
    json += "\"tip_y\":" + to_string(cue.tip_y) + ",";
    json += "\"direction_x\":" + to_string(cue.direction_x) + ",";
    json += "\"direction_y\":" + to_string(cue.direction_y) + ",";
    json += "\"angle\":" + to_string(cue.angle) + ",";
    json += "\"offset\":" + to_string(cue.offset);
    json += "}";

    json += "}";
    return json;
}
