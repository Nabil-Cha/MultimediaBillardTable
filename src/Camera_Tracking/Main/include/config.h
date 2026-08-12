#pragma once

#ifndef HAVE_ONNXRUNTIME
#define HAVE_ONNXRUNTIME 0
#endif

// ============================================================================
// USER CONFIGURATION FILE
// Change values here only. The rest of the code should not need editing.
// ============================================================================

// ---------------------------------------------------------------------------
// Main detection mode
// Change only this value to switch detection backend.
// 0 = Hough only, 1 = YOLO only.
// ---------------------------------------------------------------------------
#define DETECTION_MODE 1     // Active detection mode: 0 = Hough, 1 = YOLO
#define COLOR_DETECTION 1    // Enable color detection
#define TYPE_DETECTION 1     // Enable type detection: Solid / Striped
#define POCKET_DETECTION 1   // Enable pocket detection
#define CUE_DETECTION 1      // Enable cue detection by default
#define TRACKING_PUBLISHER 0 // Enable UDP tracking data sender
#define COLOR_FILTER 0       // Enable brightness/contrast filter for color frame

// ---------------------------------------------------------------------------
// Static-processing optimizations
// ---------------------------------------------------------------------------
#define SKIP_COLOR_IF_STATIC 0  // 1 = update color only after new/moved ball
#define SKIP_TYPE_IF_STATIC 0   // Keep cue-ball/type resolution in step with continuous color updates
#define SKIP_POCKET_IF_STATIC 0 // 1 = update pockets only while active/missing
#define USE_ROI_FRAME_CHANGE 1  // 1 = faster per-ball ROI motion check

// ---------------------------------------------------------------------------
// Tuning windows and previews
// ---------------------------------------------------------------------------
#define TYPE_TUNING 1                   // Show type tuning trackbars
#define COLOR_FILTER_TUNING 1           // Show color filter trackbars if COLOR_FILTER=1
#define COLOR_MASK_COLOR_INDEX 0        // Nearest-color preview/tuning color index
#define COLOR_NEAREST_TUNING 0          // Show nearest-color prototype tuning trackbars
#define COLOR_NEAREST_MASK_PREVIEW 0    // Show selected nearest-color prototype mask
#define COLOR_NEAREST_HUE_TOLERANCE 15  // Nearest-color hue tolerance, HSV hue units 0..179
#define COLOR_NEAREST_SAT_TOLERANCE 170 // Nearest-color saturation tolerance
#define COLOR_NEAREST_VAL_TOLERANCE 170 // Nearest-color value/brightness tolerance
#define COLOR_NEAREST_WHITE_S_MAX 55    // Ignore white-like pixels below this saturation
#define COLOR_NEAREST_WHITE_V_MIN 140   // Ignore white-like pixels above this brightness
#define COLOR_NEAREST_COLORED_MIN_S 45  // Ignore weakly saturated pixels for colored balls
#define COLOR_NEAREST_COLORED_MIN_V 15  // Ignore very dark pixels for colored balls
#define COLOR_NEAREST_BLACK_S_MAX 180   // Tinted-black candidate saturation ceiling
#define COLOR_NEAREST_BLACK_V_MAX 85    // Tinted-black candidate brightness ceiling
#define COLOR_NEAREST_BLACK_EXCLUSIVE_S_MAX 132 // Definitely-black pixels do not also vote Blue/Green
#define COLOR_NEAREST_BLACK_EXCLUSIVE_V_MAX 64  // Brighter tinted-black pixels may vote both ways

// Nearest-color prototype defaults, HSV values. Runtime sliders can adjust them while the program is open.
#define COLOR_PROTO_YELLOW_H 22
#define COLOR_PROTO_YELLOW_S 230
#define COLOR_PROTO_YELLOW_V 213
#define COLOR_PROTO_BLUE_H 112
#define COLOR_PROTO_BLUE_S 216
#define COLOR_PROTO_BLUE_V 84
#define COLOR_PROTO_RED_H 2
#define COLOR_PROTO_RED_S 220
#define COLOR_PROTO_RED_V 190
#define COLOR_PROTO_PURPLE_H 122
#define COLOR_PROTO_PURPLE_S 151
#define COLOR_PROTO_PURPLE_V 74
#define COLOR_PROTO_ORANGE_H 7
#define COLOR_PROTO_ORANGE_S 228
#define COLOR_PROTO_ORANGE_V 223
#define COLOR_PROTO_GREEN_H 92
#define COLOR_PROTO_GREEN_S 141
#define COLOR_PROTO_GREEN_V 46
#define COLOR_PROTO_MAROON_H 2
#define COLOR_PROTO_MAROON_S 122
#define COLOR_PROTO_MAROON_V 120
#define COLOR_PROTO_BLACK_H 0
#define COLOR_PROTO_BLACK_S 64
#define COLOR_PROTO_BLACK_V 22
#define TYPE_MASK_PREVIEW 0 // Show type-detection white mask

// Type detection tuning defaults. Values ending in x0.1% use 0..1000 sliders: 325 = 32.5%.
#define TYPE_DUPLICATE_COLOR_RESOLVE 1 // 1 = same-color pair correction: whiter ball becomes striped
#define OCCLUSION_TUNING_WINDOW 1      // Show occlusion protection sliders
#define OCCLUSION_MASK_PREVIEW 1       // Runtime default for simple black/white occlusion mask preview
#define OCCLUSION_WINDOW_WIDTH 520     // Occlusion controls window width
#define OCCLUSION_WINDOW_HEIGHT 170    // Occlusion controls window height

// ---------------------------------------------------------------------------
// Shared table mask
// Applies to Hough as detection crop and to YOLO as post-detection rejection.
// Points are full-camera coordinates in clockwise or counter-clockwise order.
// ---------------------------------------------------------------------------
#define TABLE_MASK_ENABLED 1                  // 1 = use table mask for both Hough and YOLO
#define TABLE_MASK_TUNING_WINDOW 1            // 1 = show separate table mask calibration trackbars
#define TABLE_MASK_PREVIEW 1                  // 1 = draw cyan table mask outline on final frame
#define TABLE_MASK_REQUIRE_FULL_BALL_INSIDE 1 // 1 = whole ball must fit inside mask
#define TABLE_MASK_WINDOW_WIDTH 900           // Table mask trackbar window width
#define TABLE_MASK_WINDOW_HEIGHT 500          // Table mask trackbar window height
#define TABLE_MASK_X1 28                      // Table mask point 1 x
#define TABLE_MASK_Y1 74                      // Table mask point 1 y
#define TABLE_MASK_X2 1902                    // Table mask point 2 x
#define TABLE_MASK_Y2 94                      // Table mask point 2 y
#define TABLE_MASK_X3 1822                    // Table mask point 3 x
#define TABLE_MASK_Y3 1000                    // Table mask point 3 y
#define TABLE_MASK_X4 80                      // Table mask point 4 x
#define TABLE_MASK_Y4 1000                    // Table mask point 4 y

// ---------------------------------------------------------------------------
// Pocket detection
// ---------------------------------------------------------------------------
#define POCKET_REMOVE_POCKETED_FROM_GAME 0 // 1 = pocketed object balls reduce active count. 0 = report pocket only.
#define DECREASE_BALL_COUNT_ON_POCKET POCKET_REMOVE_POCKETED_FROM_GAME
#define COLOR_REMOVE_POCKETED_FROM_POOL POCKET_REMOVE_POCKETED_FROM_GAME
#define POCKET_MARKERS_DEFAULT 1                  // Show pocket zones at startup
#define POCKET_CONSOLE_OUTPUT 0                   // Print pocket events
#define POCKET_TUNING_WINDOW 1                    // 1 = show separate pocket calibration trackbars
#define POCKET_SHAPE_MODE 1                       // 0 = circle pockets, 1 = square pockets
#define POCKET_MULTI_CANDIDATES 1                 // 1 = track every ball inside each pocket zone
#define POCKET_MISSING_FRAME_THRESHOLD 60         // Missing frames before normal pocket candidate is scored
#define POCKET_FAST_MISSING_FRAME_THRESHOLD 8     // Missing frames before scoring a fast trajectory pocket candidate
#define POCKET_USE_TRAJECTORY_CATCH 1             // 1 = catch balls that cross pocket zone between frames
#define POCKET_TRAJECTORY_MARGIN 40               // Extra pixels around pocket path catch area. Wider than the strict pocket radius so a fast-moving ball (large jump between two consecutive detected positions) is still caught by the straight-line path-crossing test even if neither sampled position landed exactly inside the pocket zone.
#define POCKET_SCORE_LOST_BALL_TRAJECTORY 1       // 1 = score balls that vanish after pocket-zone evidence
#define POCKET_REQUIRE_CANDIDATE_BEFORE_SCORE 1   // 1 = disappeared balls score only if they first entered/crossed pocket zone
#define POCKET_REAPPEAR_CANCEL_DISTANCE 80        // Same ball reappearing within this distance cancels a pending pocket event
#define POCKET_REAPPEAR_OTHER_BALL_DISTANCE 24    // Other balls cancel a lost-pocket event only if extremely close; helps clusters near pockets
#define POCKET_REAPPEAR_REQUIRE_COLOR_MATCH 1     // 1 = other-ball cancel also requires compatible color/type when known
#define POCKET_REQUIRE_TRACKED_COUNT_DROP 1       // 1 = pocket event fires only after total tracked-ball count drops
#define POCKET_LOST_USE_CLOSEST_ONLY 0            // 1 = allow closest-pocket fallback for lost balls; keep 0 to avoid hand-cover false pockets
#define POCKET_CLUSTER_RECOVERY 1                 // 1 = recover balls jammed at a pocket mouth whose rim overhangs the table-mask edge (fixes clustered-near-pocket misses). 0 = original strict behavior.
#define POCKET_CLUSTER_OVERHANG_MARGIN_PX 15      // Max ball-rim overhang (px) past the table-mask edge allowed only for a detection whose center sits inside a pocket zone. The center must still be on the table, so off-table ghost balls are never created. 0 = no relaxation.
#define POCKET_CLUSTER_MIN_RADIUS_RELAX_PX 6      // Pocket-zone-only: shrink the YOLO min-radius floor by this many px so a ball partially hidden behind the pocket mouth is not rejected as a too-small blob. Never affects the max-radius ceiling that rejects hands/cues. 0 = no relaxation.
#define POCKET_CLUSTER_ASPECT_RELAX_PERCENT 30    // Pocket-zone-only: raise the YOLO aspect-ratio ceiling by this many percentage points so a partially visible (non-circular) ball at a pocket mouth is not rejected as too elongated. 0 = no relaxation.
#define POCKET_CLUSTER_MERGE_DISTANCE_PERCENT 100 // Pocket-zone-only: use this percent of the normal YOLO duplicate-merge distance when BOTH candidates in a pair sit inside the same pocket zone. 100 = disabled/no tightening (default: pocket capture zones are wide enough that tightening here risked splitting one real ball into two duplicate tracks). Only lower this below 100 if you have confirmed two distinct balls are actually being fused together near a pocket; test carefully afterward, since this is the same mechanism that caused that regression. Never affects merge distance anywhere else on the table.
#define POCKET_CLUSTER_TUNING_WINDOW 1            // 1 = show separate Pocket Cluster Recovery calibration trackbars
#define POCKET_CLUSTER_WINDOW_WIDTH 520           // Pocket cluster recovery controls window width
#define POCKET_CLUSTER_WINDOW_HEIGHT 200          // Pocket cluster recovery controls window height
#define POCKET_WINDOW_WIDTH 900                   // Pocket trackbar window width
#define POCKET_WINDOW_HEIGHT 650                  // Pocket trackbar window height

// Pocket positions/sizes in full camera pixels. Size = circle radius or square half-size.
#define POCKET_0_X 1706   // Pocket 0 x: top-right
#define POCKET_0_Y 266    // Pocket 0 y: top-right
#define POCKET_0_SIZE 150 // Pocket 0 size
#define POCKET_1_X 987    // Pocket 1 x: top-middle
#define POCKET_1_Y 257    // Pocket 1 y: top-middle
#define POCKET_1_SIZE 150 // Pocket 1 size
#define POCKET_2_X 214    // Pocket 2 x: top-left
#define POCKET_2_Y 243    // Pocket 2 y: top-left
#define POCKET_2_SIZE 150 // Pocket 2 size
#define POCKET_3_X 1667   // Pocket 3 x: bottom-right
#define POCKET_3_Y 839    // Pocket 3 y: bottom-right
#define POCKET_3_SIZE 150 // Pocket 3 size
#define POCKET_4_X 954    // Pocket 4 x: bottom-middle
#define POCKET_4_Y 840    // Pocket 4 y: bottom-middle
#define POCKET_4_SIZE 150 // Pocket 4 size
#define POCKET_5_X 248    // Pocket 5 x: bottom-left
#define POCKET_5_Y 831    // Pocket 5 y: bottom-left
#define POCKET_5_SIZE 150 // Pocket 5 size

// ---------------------------------------------------------------------------
// Publisher / console output
// ---------------------------------------------------------------------------
#define PUBLISHER_CONSOLE_OUTPUT 0 // Print publisher status/errors
#define SETUP_CONSOLE_OUTPUT 1     // Print startup/camera messages
#define TRACKING_CONSOLE_OUTPUT 0  // Print tracking key/action messages
#define COLOR_CONSOLE_OUTPUT 0     // Print selected HSV color changes
#define YOLO_CONSOLE_OUTPUT 1      // Print YOLO load/fallback messages

// ---------------------------------------------------------------------------
// Cue detection
// Uses red/blue tape markers on the cue. Coordinates are normalized the same
// way as ball coordinates for publisher output.
// ---------------------------------------------------------------------------
#define CUE_PROCESS_EVERY_N_FRAMES 2 // Process cue every N frames; 1 = every frame
#define CUE_DRAW_CACHED_FRAMES 1     // Draw last cue overlay between cue processing frames
#define DISPLAY_CUE_STATUS_TEXT 1    // Show cue detected/not detected text

// ---------------------------------------------------------------------------
// Ball tracking / shared settings
// ---------------------------------------------------------------------------
#define MAX_BALL_NUMBER 16                                  // Maximum number of balls to track
#define MARGIN_IS_INSIDE_TRACKED_BALL 0.8                   // Duplicate candidate margin
#define DETECT_EVERY_N_FRAMES 2                             // Detection throttle
#define THRESHOLD 500                                       // Motion threshold
#define TRACKING_CONFIRM_FRAMES 2                           // Frames before a ball is considered confirmed/locked
#define TRACKING_UNCONFIRMED_LOST_REFRESHES_BEFORE_REMOVE 1 // Keep a new one-frame YOLO ball this many missed refreshes so flicker can re-match
#define TRACKING_LOCKED_LOST_REFRESHES_BEFORE_REMOVE 10     // Keep confirmed balls alive this many missed YOLO refreshes
#define TRACKING_FLASH_UNCONFIRMED_BALLS 1                  // 1 = draw newly found/unconfirmed balls as unlocked
#define TRACKING_AUTO_REFRESH_ENABLED 1                     // 1 = periodically request YOLO without clearing tracked balls
#define TRACKING_AUTO_REFRESH_FRAMES 2                      // Soft YOLO refresh interval in frames, 0 disables
#define TRACKING_HARD_RESET_EVERY_N_FRAMES 0                // Optional full tracking reset interval, 0 disables
#define TRACKING_POSITION_DEADZONE_PX 4                     // Default WigglePx slider value; ignores only very tiny YOLO center jitter
#define TRACKING_CENTER_UPDATE_MODE 0                       // 0 = WigglePx deadzone only, 1 = detection-frame ROI-gated tiny updates
#define TRACKING_BETWEEN_DETECTIONS_MODE 0                  // 0 = hold last detector position, 1 = predict between detector refreshes
#define TRACKING_PREDICTION_MAX_FRAMES 6                    // Max skipped/pending frames to predict after a detector update
#define TRACKING_PREDICTION_MIN_MOVE_PX 2                   // Ignore prediction velocity below this many pixels per frame
#define TRACKING_PREDICTION_MAX_STEP_PX 45                  // Cap predicted movement per frame
#define TRACKING_PREDICTION_DAMPING_X100 85                 // Velocity damping applied after each predicted frame
#define TRACKING_LOCKED_POSITION_HOLD_PX 5                  // Hold tiny locked-ball shifts, but allow consistent corrections
#define TRACKING_POSITION_SMOOTHING_ALPHA_X100 35           // Smoothing strength for locked balls, 35 = move 35% toward new center
#define TRACKING_FAST_MOVE_DISTANCE_PX 28                   // If movement is this large, update immediately instead of smoothing
#define TRACKING_RECENTER_CONFIRM_FRAMES 2                  // Snap a locked ball to a new YOLO center after this many consistent offset detections
#define TRACKING_RECENTER_CANDIDATE_TOLERANCE_PX 6          // Max distance between offset detections to count as the same correction
#define TRACKING_STATIC_CONFIRM_UNMATCHED 0                 // 1 = stable one-frame balls can become confirmed after a missed refresh

// ---------------------------------------------------------------------------
// Lightweight occlusion protection
// Preserves confirmed balls while their last known position is covered by the final occlusion/noise mask.
// New detections inside the final mask are rejected. After the mask clears, preserved balls wait
// for normal outside-mask YOLO detections and relink by closest position, or timeout after failsafe.
// ---------------------------------------------------------------------------
#define OCCLUSION_PROTECTION 1                                     // 1 = hold confirmed balls when their last position is covered by the final occlusion/noise mask
#define OCCLUSION_RECOVERY_GRACE_SECONDS 3.0                       // Failsafe: delete after this many real seconds continuously outside the mask
#define OCCLUSION_MIN_SEEN_FRAMES TRACKING_CONFIRM_FRAMES          // Only confirmed balls can be occlusion-held
#define OCCLUSION_NOISE_MASK_MODE 1                                // 0 = previous-detector-frame diff, 1 = saved/static background diff
#define OCCLUSION_BACKGROUND_IMAGE_PATH "occlusion_background.png" // Saved empty-table background for occlusion noise mask
#define OCCLUSION_BACKGROUND_AUTO_CAPTURE_IF_MISSING 1             // 1 = if PNG is missing, use first detector frame as temporary background
#define OCCLUSION_BACKGROUND_CONSOLE_OUTPUT 1                      // Print occlusion background load/capture/save status
#define OCCLUSION_EDGE_DIFF_THRESHOLD 35                           // Main threshold for the black/white occlusion mask preview
#define OCCLUSION_EDGE_DIFF_MIN_AREA 80                            // Minimum connected foreground/motion blob area to count as edge-entering noise
#define OCCLUSION_EDGE_FRAME_BORDER_PX 2                           // Use image/frame border, not table-mask border, for edge-entry noise
#define OCCLUSION_EDGE_DIFF_DILATE_PX 3                            // Small final-mask expansion after edge filtering; higher = more solid but slower
#define OCCLUSION_EDGE_MASK_STICKY_REFRESHES 1                     // Very short final-mask hold to reduce one-frame flicker

// ---------------------------------------------------------------------------
// Original Hough detection settings
// ---------------------------------------------------------------------------
#define USE_DOWNSCALED_HOUGH 1 // Hough only: run detection on downscaled frame
#define HOUGH_DOWNSCALE 0.8    // Hough downscale factor
#define MIN_DIST 30            // Minimum Hough center distance
#define EDGE 100               // Hough Canny edge threshold
#define ACCUM 30               // Hough accumulator threshold
#define MIN_RADIUS 19          // Hough minimum detected radius
#define MAX_RADIUS 25          // Hough maximum detected radius
#define ALPHA 123              // Hough contrast adjustment
#define BETA 65                // Hough brightness adjustment

// ---------------------------------------------------------------------------
// YOLO model / runtime
// ---------------------------------------------------------------------------
#define YOLO_MODEL_PATH "train-2.onnx" // ONNX model path beside executable
#define USE_ONNXRUNTIME_CUDA 1         // 1 = request NVIDIA GPU inference
#define YOLO_ALLOW_CPU_FALLBACK 1      // 1 = use CPU if CUDA fails
#define YOLO_ALLOW_HOUGH_FALLBACK 1    // 1 = use Hough if YOLO model cannot load
#define YOLO_INPUT_SIZE 960            // ONNX input size used during export

// ---------------------------------------------------------------------------
// YOLO confidence
// ---------------------------------------------------------------------------
#define YOLO_CONFIDENCE_PERCENT 5     // Manual confidence when auto mode is off
#define YOLO_AUTO_ADJUST_CONFIDENCE 0 // 1 = lower confidence until enough balls found; 0 = faster manual confidence

// ---------------------------------------------------------------------------
// YOLO false-positive filters
// These use the YOLO box only for filtering, not for drawing/tracking radius.
// ---------------------------------------------------------------------------
#define YOLO_USE_BOX_RADIUS_FILTER 1 // Reject too-small/large YOLO boxes; helps reject hand/cue false positives

// ---------------------------------------------------------------------------
// YOLO duplicate merge
// ---------------------------------------------------------------------------
#define YOLO_MERGE_DUPLICATES 1 // Merge duplicate detections of the same ball

// ---------------------------------------------------------------------------
// YOLO trigger policy
// ---------------------------------------------------------------------------
#define YOLO_RUN_ON_MOTION 1          // Run detector if tracked ball moved
#define YOLO_RUN_WHEN_BALLS_MISSING 1 // Run detector if tracked count below target

#define YOLO_ASYNC_DETECTION 0 // 1 = run YOLO without blocking main frame loop

// ---------------------------------------------------------------------------
// YOLO live tuning window
// ---------------------------------------------------------------------------
#define YOLO_TUNING_WINDOW 1                   // 1 = show separate YOLO Detection Controls window
#define YOLO_TUNING_WINDOW_WIDTH 900           // YOLO controls window width
#define YOLO_TUNING_WINDOW_HEIGHT 800          // YOLO controls window height
#define YOLO_LIVE_MAX_BALLS 16                 // Startup target count for YOLO mode
#define YOLO_LIVE_CONFIDENCE_PERCENT 5         // Startup manual confidence slider
#define YOLO_LIVE_BALL_RADIUS 22               // Startup fixed YOLO ball radius
#define YOLO_LIVE_MIN_DETECTED_RADIUS 12       // Startup min YOLO box radius filter
#define YOLO_LIVE_MAX_DETECTED_RADIUS 35       // Startup max YOLO box radius filter
#define YOLO_LIVE_MERGE_DISTANCE_RADIUS_X10 10 // Startup duplicate merge distance multiplier, x10. 10 = 1.0R
#define YOLO_LIVE_AUTO_CONF_START_PERCENT 50   // Startup auto confidence start
#define YOLO_LIVE_AUTO_CONF_MIN_PERCENT 5      // Startup auto confidence minimum
#define YOLO_LIVE_AUTO_CONF_STEP_PERCENT 5     // Startup auto confidence step
#define YOLO_LIVE_NMS_PERCENT 45               // Startup NMS threshold as percent
#define YOLO_LIVE_MOTION_THRESHOLD 500         // Startup frame-change threshold used by YOLO mode
#define YOLO_LIVE_COOLDOWN_FRAMES 0            // Startup YOLO cooldown frames
#define YOLO_LIVE_LOCAL_HOUGH_CONFIRM 0        // Startup local Hough confirm toggle
#define YOLO_LIVE_ASPECT_RATIO_PERCENT 220     // Startup YOLO box aspect filter

// ---------------------------------------------------------------------------
// Color/type thresholds
// ---------------------------------------------------------------------------
#define STRIPED_WHITE_PERCENT_THRESHOLD 325    // 32.5%, total-white striped threshold
#define WHITE_BALL_WHITE_PERCENT_THRESHOLD 700 // 70.0%, cue ball white threshold
#define WHITE_BALL_HYSTERESIS_MARGIN 40        // /10%. The ball already identified as the cue ball only needs to stay above (threshold - this margin) to keep that identity, instead of re-clearing the full threshold every single frame. Without this, a one-frame dip in whitePercent (shadow, glare, motion blur) drops White status entirely and it has to win it back from scratch, which read as the cue ball "getting confused" intermittently.
#define WHITE_BRIGHTNESS_THRESHOLD 55          // BGR minimum for white pixel
#define WHITE_BALL_MAX_SATURATION 55           // HSV saturation ceiling; rejects bright yellow/color pixels from the white count
#define CUE_WHITE_MAX_SATURATION 100            // Cue-only ceiling for warm/tinted lighting; does not affect Solid/Striped
#define COLOR_ALPHA 100                        // Color contrast, 100 = unchanged
#define COLOR_BETA 0                           // Color brightness offset

// ---------------------------------------------------------------------------
// Rack template controls
// ---------------------------------------------------------------------------
#define RACK_FRONT_X 500       // Rack template front point x
#define RACK_FRONT_Y 540       // Rack template front point y
#define RACK_BACK_CENTER_X 900 // Rack template back-center point x
#define RACK_BACK_CENTER_Y 540 // Rack template back-center point y
#define moveAmount 5           // Template move pixels per key press
#define resizeAmount 5         // Template resize pixels per key press

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------
#define CAMERA_WIDTH 1920  // Requested camera width
#define CAMERA_HEIGHT 1080 // Requested camera height
#define FPS 30             // Requested camera FPS

// ---------------------------------------------------------------------------
// Display / debug master switches
// ---------------------------------------------------------------------------
#define SHOW_DEBUG_OVERLAY 1               // Master switch for debug text/overlays
#define SHOW_GRAY_WINDOW 0                 // Show Hough processed grayscale window
#define ENHANCED_VISUALS 1                 // Locked/unlocked ball outline colors
#define SHOW_COLOR_FRAME 1                 // Show filtered color frame when enabled
#define DISPLAY_BALL_COUNT_TEXT 1          // Show tracked count
#define DISPLAY_MOTION_DETECTION 1         // Show motion status
#define DISPLAY_COLOR_TUNING_TEXT 1        // Show color tuning status
#define DISPLAY_TYPE_TUNING_TEXT 1         // Show type tuning status
#define DISPLAY_FPS 1                      // Show FPS counter
#define DISPLAY_YOLO_INFERENCE_TIME 1      // Show YOLO inference time
#define DISPLAY_YOLO_GPU_STATUS 1          // Show CUDA/CPU status
#define DISPLAY_YOLO_CONFIDENCE_LABELS 1   // Show confidence above balls
#define DISPLAY_YOLO_REJECTED_DETECTIONS 0 // Show rejected YOLO candidates
#define DISPLAY_YOLO_DETECTION_REASON 1    // Show why YOLO ran
#define DEFAULT_SHOW_YOLO_BOXES 0          // Startup state for orange YOLO boxes

// ---------------------------------------------------------------------------
// Window loadout
// Press L to hide every debug/tuning/preview window except the main "Ball
// Detection" window, and press L again to restore them. Trackbars and their
// live values are untouched while hidden; only window visibility changes.
// ---------------------------------------------------------------------------
#define WINDOW_LOADOUT_START_HIDDEN 1 // 1 = start with all debug/tuning windows hidden (press L to reveal). 0 = start with them shown as configured (press L to hide).

// ---------------------------------------------------------------------------
// Display style
// ---------------------------------------------------------------------------
#define MAIN_WINDOW_WIDTH 1600       // Display window width
#define MAIN_WINDOW_HEIGHT 900       // Display window height
#define MAIN_WINDOW_X 20             // Display window x position
#define MAIN_WINDOW_Y 20             // Display window y position
#define FPS_UPDATE_INTERVAL 10       // Update FPS every N frames
#define LABEL_FONT_SCALE 0.65        // Ball label font scale
#define LABEL_FONT_THICKNESS 2       // Ball label font thickness
#define OVERLAY_FONT_SCALE 0.9       // Debug overlay font scale
#define OVERLAY_FONT_THICKNESS 2     // Debug overlay font thickness
#define BALL_OUTLINE_THICKNESS 2     // Ball circle thickness
#define CONFIDENCE_LABEL_OFFSET_Y 30 // Confidence label height above ball
#define TYPE_COLOR_LABEL_OFFSET_Y 8  // Color/type label height above ball

/*
- Color detection permanently uses nearest-color prototypes configured above.
- Type detection permanently uses the original BGR white-percent detector.
*/

// ---------------------------------------------------------------------------
// Basic compile-time config validation
// ---------------------------------------------------------------------------
static_assert(MAX_BALL_NUMBER > 0, "MAX_BALL_NUMBER must be greater than 0");
static_assert(YOLO_LIVE_BALL_RADIUS > 0, "YOLO_LIVE_BALL_RADIUS must be greater than 0");
static_assert(YOLO_LIVE_MIN_DETECTED_RADIUS <= YOLO_LIVE_MAX_DETECTED_RADIUS, "YOLO min radius must be <= max radius");
static_assert(YOLO_LIVE_AUTO_CONF_MIN_PERCENT <= YOLO_LIVE_AUTO_CONF_START_PERCENT, "YOLO auto min confidence must be <= start confidence");
static_assert(YOLO_INPUT_SIZE > 0, "YOLO_INPUT_SIZE must be greater than 0");
static_assert(DETECTION_MODE == 0 || DETECTION_MODE == 1, "DETECTION_MODE must be 0 Hough or 1 YOLO");
static_assert(COLOR_DETECTION == 0 || COLOR_DETECTION == 1, "COLOR_DETECTION must be 0 or 1");
static_assert(COLOR_NEAREST_TUNING == 0 || COLOR_NEAREST_TUNING == 1, "COLOR_NEAREST_TUNING must be 0 or 1");
static_assert(COLOR_NEAREST_MASK_PREVIEW == 0 || COLOR_NEAREST_MASK_PREVIEW == 1, "COLOR_NEAREST_MASK_PREVIEW must be 0 or 1");
static_assert(COLOR_NEAREST_HUE_TOLERANCE >= 1 && COLOR_NEAREST_HUE_TOLERANCE <= 90, "COLOR_NEAREST_HUE_TOLERANCE must be 1..90");
static_assert(COLOR_NEAREST_SAT_TOLERANCE >= 1 && COLOR_NEAREST_SAT_TOLERANCE <= 255, "COLOR_NEAREST_SAT_TOLERANCE must be 1..255");
static_assert(COLOR_NEAREST_BLACK_EXCLUSIVE_S_MAX >= 0 && COLOR_NEAREST_BLACK_EXCLUSIVE_S_MAX <= COLOR_NEAREST_BLACK_S_MAX, "Exclusive black saturation must be within the black candidate ceiling");
static_assert(COLOR_NEAREST_BLACK_EXCLUSIVE_V_MAX >= 0 && COLOR_NEAREST_BLACK_EXCLUSIVE_V_MAX <= COLOR_NEAREST_BLACK_V_MAX, "Exclusive black brightness must be within the black candidate ceiling");
static_assert(WHITE_BALL_MAX_SATURATION >= 0 && WHITE_BALL_MAX_SATURATION <= 255, "WHITE_BALL_MAX_SATURATION must be 0..255");
static_assert(CUE_WHITE_MAX_SATURATION >= 0 && CUE_WHITE_MAX_SATURATION <= 255, "CUE_WHITE_MAX_SATURATION must be 0..255");
static_assert(COLOR_NEAREST_VAL_TOLERANCE >= 1 && COLOR_NEAREST_VAL_TOLERANCE <= 255, "COLOR_NEAREST_VAL_TOLERANCE must be 1..255");
static_assert(WINDOW_LOADOUT_START_HIDDEN == 0 || WINDOW_LOADOUT_START_HIDDEN == 1, "WINDOW_LOADOUT_START_HIDDEN must be 0 or 1");
static_assert(COLOR_PROTO_YELLOW_H >= 0 && COLOR_PROTO_YELLOW_H <= 179, "Color prototype hue must be 0..179");
static_assert(COLOR_PROTO_BLUE_H >= 0 && COLOR_PROTO_BLUE_H <= 179, "Color prototype hue must be 0..179");
static_assert(COLOR_PROTO_RED_H >= 0 && COLOR_PROTO_RED_H <= 179, "Color prototype hue must be 0..179");
static_assert(COLOR_PROTO_PURPLE_H >= 0 && COLOR_PROTO_PURPLE_H <= 179, "Color prototype hue must be 0..179");
static_assert(COLOR_PROTO_ORANGE_H >= 0 && COLOR_PROTO_ORANGE_H <= 179, "Color prototype hue must be 0..179");
static_assert(COLOR_PROTO_GREEN_H >= 0 && COLOR_PROTO_GREEN_H <= 179, "Color prototype hue must be 0..179");
static_assert(COLOR_PROTO_MAROON_H >= 0 && COLOR_PROTO_MAROON_H <= 179, "Color prototype hue must be 0..179");
static_assert(COLOR_PROTO_BLACK_H >= 0 && COLOR_PROTO_BLACK_H <= 179, "Color prototype hue must be 0..179");
static_assert(TYPE_DETECTION == 0 || TYPE_DETECTION == 1, "TYPE_DETECTION must be 0 or 1");
static_assert(WHITE_BALL_HYSTERESIS_MARGIN >= 0 && WHITE_BALL_HYSTERESIS_MARGIN <= WHITE_BALL_WHITE_PERCENT_THRESHOLD, "WHITE_BALL_HYSTERESIS_MARGIN must be >= 0 and not exceed WHITE_BALL_WHITE_PERCENT_THRESHOLD");
static_assert(TRACKING_CONFIRM_FRAMES > 0, "TRACKING_CONFIRM_FRAMES must be greater than 0");
static_assert(TRACKING_AUTO_REFRESH_FRAMES >= 0, "TRACKING_AUTO_REFRESH_FRAMES must be >= 0");
static_assert(TRACKING_HARD_RESET_EVERY_N_FRAMES >= 0, "TRACKING_HARD_RESET_EVERY_N_FRAMES must be >= 0");
static_assert(TRACKING_POSITION_DEADZONE_PX >= 0, "TRACKING_POSITION_DEADZONE_PX must be >= 0");
static_assert(TRACKING_CENTER_UPDATE_MODE == 0 || TRACKING_CENTER_UPDATE_MODE == 1, "TRACKING_CENTER_UPDATE_MODE must be 0 WigglePx or 1 FrameChanged-gated");
static_assert(TRACKING_POSITION_SMOOTHING_ALPHA_X100 >= 0 && TRACKING_POSITION_SMOOTHING_ALPHA_X100 <= 100, "TRACKING_POSITION_SMOOTHING_ALPHA_X100 must be 0..100");
static_assert(TRACKING_FAST_MOVE_DISTANCE_PX >= TRACKING_POSITION_DEADZONE_PX, "TRACKING_FAST_MOVE_DISTANCE_PX must be >= deadzone");
static_assert(TRACKING_RECENTER_CONFIRM_FRAMES > 0, "TRACKING_RECENTER_CONFIRM_FRAMES must be greater than 0");
static_assert(TRACKING_RECENTER_CANDIDATE_TOLERANCE_PX >= 0, "TRACKING_RECENTER_CANDIDATE_TOLERANCE_PX must be >= 0");
static_assert(POCKET_FAST_MISSING_FRAME_THRESHOLD > 0, "POCKET_FAST_MISSING_FRAME_THRESHOLD must be greater than 0");
static_assert(YOLO_LIVE_ASPECT_RATIO_PERCENT >= 100, "YOLO aspect ratio percent must be >= 100");
static_assert(TABLE_MASK_WINDOW_WIDTH > 0, "TABLE_MASK_WINDOW_WIDTH must be greater than 0");
static_assert(TABLE_MASK_WINDOW_HEIGHT > 0, "TABLE_MASK_WINDOW_HEIGHT must be greater than 0");
static_assert(POCKET_SHAPE_MODE == 0 || POCKET_SHAPE_MODE == 1, "POCKET_SHAPE_MODE must be 0 circle or 1 square");
static_assert(CUE_DETECTION == 0 || CUE_DETECTION == 1, "CUE_DETECTION must be 0 or 1");
static_assert(CUE_PROCESS_EVERY_N_FRAMES > 0, "CUE_PROCESS_EVERY_N_FRAMES must be greater than 0");
static_assert(POCKET_REMOVE_POCKETED_FROM_GAME == 0 || POCKET_REMOVE_POCKETED_FROM_GAME == 1, "POCKET_REMOVE_POCKETED_FROM_GAME must be 0 or 1");
static_assert(POCKET_REAPPEAR_CANCEL_DISTANCE >= 0, "POCKET_REAPPEAR_CANCEL_DISTANCE must be >= 0");
static_assert(POCKET_REAPPEAR_OTHER_BALL_DISTANCE >= 0, "POCKET_REAPPEAR_OTHER_BALL_DISTANCE must be >= 0");
static_assert(POCKET_REAPPEAR_REQUIRE_COLOR_MATCH == 0 || POCKET_REAPPEAR_REQUIRE_COLOR_MATCH == 1, "POCKET_REAPPEAR_REQUIRE_COLOR_MATCH must be 0 or 1");
static_assert(POCKET_REQUIRE_TRACKED_COUNT_DROP == 0 || POCKET_REQUIRE_TRACKED_COUNT_DROP == 1, "POCKET_REQUIRE_TRACKED_COUNT_DROP must be 0 or 1");
static_assert(POCKET_CLUSTER_RECOVERY == 0 || POCKET_CLUSTER_RECOVERY == 1, "POCKET_CLUSTER_RECOVERY must be 0 or 1");
static_assert(POCKET_CLUSTER_OVERHANG_MARGIN_PX >= 0, "POCKET_CLUSTER_OVERHANG_MARGIN_PX must be >= 0");
static_assert(POCKET_CLUSTER_MIN_RADIUS_RELAX_PX >= 0, "POCKET_CLUSTER_MIN_RADIUS_RELAX_PX must be >= 0");
static_assert(POCKET_CLUSTER_ASPECT_RELAX_PERCENT >= 0, "POCKET_CLUSTER_ASPECT_RELAX_PERCENT must be >= 0");
static_assert(POCKET_CLUSTER_MERGE_DISTANCE_PERCENT >= 0 && POCKET_CLUSTER_MERGE_DISTANCE_PERCENT <= 100, "POCKET_CLUSTER_MERGE_DISTANCE_PERCENT must be 0..100");
static_assert(POCKET_CLUSTER_TUNING_WINDOW == 0 || POCKET_CLUSTER_TUNING_WINDOW == 1, "POCKET_CLUSTER_TUNING_WINDOW must be 0 or 1");
static_assert(POCKET_CLUSTER_WINDOW_WIDTH > 0, "POCKET_CLUSTER_WINDOW_WIDTH must be greater than 0");
static_assert(POCKET_CLUSTER_WINDOW_HEIGHT > 0, "POCKET_CLUSTER_WINDOW_HEIGHT must be greater than 0");
static_assert(YOLO_TUNING_WINDOW_WIDTH > 0, "YOLO_TUNING_WINDOW_WIDTH must be greater than 0");
static_assert(YOLO_TUNING_WINDOW_HEIGHT > 0, "YOLO_TUNING_WINDOW_HEIGHT must be greater than 0");

// ---------------------------------------------------------------------------
// Compile-time config validation
// ---------------------------------------------------------------------------
#if DETECTION_MODE != 0 && DETECTION_MODE != 1
#error "DETECTION_MODE must be 0 for Hough or 1 for YOLO."
#endif

#if COLOR_DETECTION != 0 && COLOR_DETECTION != 1
#error "COLOR_DETECTION must be 0 or 1."
#endif

#if COLOR_NEAREST_TUNING != 0 && COLOR_NEAREST_TUNING != 1
#error "COLOR_NEAREST_TUNING must be 0 or 1."
#endif

#if COLOR_NEAREST_MASK_PREVIEW != 0 && COLOR_NEAREST_MASK_PREVIEW != 1
#error "COLOR_NEAREST_MASK_PREVIEW must be 0 or 1."
#endif

#if TYPE_DETECTION != 0 && TYPE_DETECTION != 1
#error "TYPE_DETECTION must be 0 or 1."
#endif

#if POCKET_DETECTION != 0 && POCKET_DETECTION != 1
#error "POCKET_DETECTION must be 0 or 1."
#endif

#if CUE_DETECTION != 0 && CUE_DETECTION != 1
#error "CUE_DETECTION must be 0 or 1."
#endif

#if POCKET_REMOVE_POCKETED_FROM_GAME != 0 && POCKET_REMOVE_POCKETED_FROM_GAME != 1
#error "POCKET_REMOVE_POCKETED_FROM_GAME must be 0 or 1."
#endif
#if POCKET_REAPPEAR_REQUIRE_COLOR_MATCH != 0 && POCKET_REAPPEAR_REQUIRE_COLOR_MATCH != 1
#error "POCKET_REAPPEAR_REQUIRE_COLOR_MATCH must be 0 or 1."
#endif
#if POCKET_REQUIRE_TRACKED_COUNT_DROP != 0 && POCKET_REQUIRE_TRACKED_COUNT_DROP != 1
#error "POCKET_REQUIRE_TRACKED_COUNT_DROP must be 0 or 1."
#endif
#if POCKET_CLUSTER_RECOVERY != 0 && POCKET_CLUSTER_RECOVERY != 1
#error "POCKET_CLUSTER_RECOVERY must be 0 or 1."
#endif

#if DETECT_EVERY_N_FRAMES < 1
#error "DETECT_EVERY_N_FRAMES must be >= 1. Use 1 to detect every frame."
#endif

#if TRACKING_AUTO_REFRESH_FRAMES < 0
#error "TRACKING_AUTO_REFRESH_FRAMES must be >= 0. Use 0 to disable auto refresh."
#endif

#if TRACKING_HARD_RESET_EVERY_N_FRAMES < 0
#error "TRACKING_HARD_RESET_EVERY_N_FRAMES must be >= 0. Use 0 to disable hard reset."
#endif

#if YOLO_ASYNC_DETECTION != 0 && YOLO_ASYNC_DETECTION != 1
#error "YOLO_ASYNC_DETECTION must be 0 or 1."
#endif

#if TRACKING_CENTER_UPDATE_MODE != 0 && TRACKING_CENTER_UPDATE_MODE != 1
#error "TRACKING_CENTER_UPDATE_MODE must be 0 or 1."
#endif

#if TRACKING_BETWEEN_DETECTIONS_MODE != 0 && TRACKING_BETWEEN_DETECTIONS_MODE != 1
#error "TRACKING_BETWEEN_DETECTIONS_MODE must be 0 or 1."
#endif

#if TRACKING_PREDICTION_MAX_FRAMES < 0
#error "TRACKING_PREDICTION_MAX_FRAMES must be >= 0."
#endif

#if TRACKING_PREDICTION_MIN_MOVE_PX < 0
#error "TRACKING_PREDICTION_MIN_MOVE_PX must be >= 0."
#endif

#if TRACKING_PREDICTION_MAX_STEP_PX < 1
#error "TRACKING_PREDICTION_MAX_STEP_PX must be >= 1."
#endif

#if TRACKING_PREDICTION_DAMPING_X100 < 0 || TRACKING_PREDICTION_DAMPING_X100 > 100
#error "TRACKING_PREDICTION_DAMPING_X100 must be between 0 and 100."
#endif

#if MAX_BALL_NUMBER < 1
#error "MAX_BALL_NUMBER must be >= 1."
#endif
