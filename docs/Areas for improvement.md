# Areas for improvement

This describes some areas for improvement for the current implementation. Don't consider this a "task list", just consider it to be recommendations and pick whatever you like or find interesting, or just ignore them if you want to set different priorities.

Most items here are for things of the current implementation which don't work that great yet. For ideas for completely new features, see the presentations of the previous groups.

## Hardware 

- Improve pipe system for ball transport below billiard table  
  Sometimes balls get stuck in the pipes.
- Fix billiard table being tilted  
  Note that you have to perform depth map calibration for the Python tracking afterwards again.
- Improve mounting of projectors below billiard table  
  They don't seem to be perfectly aligned. Also, the projector closest to the door is only mounted on a metal plate and wiggles when you accidentally bump against that plate.  
  Additionally they can't cover the whole play area without casting shadows through them selfs. The Mounting has to be changed and be more flexible (calibratable).
- Improve mounting and cabling
  Everything just hangs there or is fixated by cable fixers.
- Use a proper WiFi adapter on the lab PC  
  The current adapter doesn't have a proper casing and also no official website to download drivers (only third party sites).
- The cameras capture the flickering of the lights  
  This doesn't seem to interfere with tracking anymore, but if there is nothing elso to improve, find a better light source.
- Change power supply for light
  At the moment you have to climb on the table to plug in the top light and are not allowed to change the 230V supply.
- Change power and data cables for cameras  
  All cables for the cameras are hanging straight down on the table side, as we were not allowed to go through the ceiling. This obstrucs play and work. Talk to the lab engineer

## Python tracking

- Try adjusting ball detection to reduce false positives (accuracy is already pretty decent though)
  - Experiment with different OpenCV circle detection mode `HOUGH_GRADIENT_ALT` (see [this GitHub pull request for more information](https://github.com/opencv/opencv/pull/16561))
  - Try performing pre-processing to remove visual artifacts before performing OpenCV circle detection, for example by performing erosion or blurring (?)
- Add UIs for recording and replaying mode (see `TODO` comments in respective source files)
- Add integration test for the Python project  
  For example let it process a recording and make sure it sends the expected Protobuf messages (with some leeway for position information).
- Properly fix distortion for color image and depth map  
  The video data received from the Kinect seems to be slightly distorted, try to fix that to get better ball positions (and to remove current workaround code for distortion in `BallDepthCalibrationData`), see for example <https://docs.opencv.org/4.7.0/d4/d94/tutorial_camera_calibration.html>. Note that the risk with this is that it might decrease performance too much to justify the advantage it provides.

## Java processing

Note: Make sure to perform any game logic processing in a thread other than the JavaFX UI thread to avoid freezes or bad user experience.

- Clean up code & properly integrate with existing game logic code  
  Due to time constraints we (group 10) only added the Java front-end, but weren't able to integrate it with the existing game logic code from group 9 in the Java processing project. That code has to be refactored and possibly cleaned up because it still refers to the old deprecated Protobuf message format which included unused things like the cue position.
- Identify balls  
  The Python tracking only sends a list of balls without identifying them in any way, so it is currently not possible to say for example "this yellow ball moved to there", it is only possible to say "a yellow ball was previously there and a yellow ball is now there". The Java processing code should determine this by comparing the previous ball positions with the current positions.
- Track movement vectors of balls to detect collisions
- Detect which ball fell into a pocket  
  The data from the Python tracking only informs that a pocket event occurred, the Java processing should determine for which ball this happened, for example by checking which ball was previously closest to the pocket.

## General


