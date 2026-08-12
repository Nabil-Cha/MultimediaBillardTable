#include "window_loadout.h"
#include "config.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#include <iostream>

using namespace std;

namespace
{
    bool gDebugWindowsHidden = WINDOW_LOADOUT_START_HIDDEN != 0;

    // Every debug/tuning/preview window this program can create, other than
    // the always-visible main "Ball Detection" window. Looked up by native OS
    // window title (the same string passed to namedWindow()/imshow()), so a
    // window that does not currently exist (feature disabled, or an
    // imshow-only preview never yet drawn) is simply skipped rather than
    // treated as an error.
    const char* const kManagedWindowNames[] =
    {
        "Pocket Cluster Recovery",
        "Pocket Controls",
        "Nearest Color Tuning",
        "Color Filter Tuning",
        "Table Mask Controls",
        "Hough Detection Controls",
        "YOLO Detection Controls",
        "Type Tuning",
        "Occlusion Controls",
        "Controls Help",
        "Color Detection Frame",
        "Nearest Color Mask",
        "Type White Mask",
        "Occlusion Mask Preview",
        "Gray",
        "Blue Mask",
        "Red Mask",
        "Green Mask",
        "1. Table & Cue Setup",
        "2. Blue Marker Tuning",
        "3. Red Marker Tuning",
        "4. Green Marker Tuning",
    };

    void applyVisibility(bool hidden)
    {
#ifdef _WIN32
        for (const char* name : kManagedWindowNames)
        {
            HWND hwnd = FindWindowA(nullptr, name);

            if (hwnd != nullptr)
                ShowWindow(hwnd, hidden ? SW_HIDE : SW_SHOW);
        }
#else
        (void)hidden;
#endif
    }
}

void initializeWindowLoadout()
{
    applyVisibility(gDebugWindowsHidden);
}

void toggleWindowLoadout()
{
    gDebugWindowsHidden = !gDebugWindowsHidden;
    applyVisibility(gDebugWindowsHidden);

#if TRACKING_CONSOLE_OUTPUT
    cout << "Debug windows " << (gDebugWindowsHidden ? "hidden." : "restored.") << endl;
#endif
}

bool areDebugWindowsHidden()
{
    return gDebugWindowsHidden;
}
