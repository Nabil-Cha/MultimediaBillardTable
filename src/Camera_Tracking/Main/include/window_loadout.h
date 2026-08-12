#pragma once

// Applies the WINDOW_LOADOUT_START_HIDDEN startup preference. Call once,
// after every create*Trackbars() call so the managed windows already exist
// and can be found and hidden if starting in the hidden state.
void initializeWindowLoadout();

// Hides every debug/tuning/preview window except the main "Ball Detection"
// window, or restores them if already hidden. Trackbar widgets and their
// live values are untouched either way; only window visibility changes.
void toggleWindowLoadout();

// True while the loadout is in its hidden state. Preview windows that are
// only ever shown via imshow() (not a persistent trackbar window) should
// skip that call while this is true, both so they do not silently reappear
// and so the frame is not spent rendering into a hidden window.
bool areDebugWindowsHidden();
