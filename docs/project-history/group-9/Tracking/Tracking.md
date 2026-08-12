
Tracking
=====================

## Goals

Our main goal was to implement the code according to the four our principles of object-oriented programming:

- **Encapsulation**
- **Abstraction**

Following the above-named OOP principles the **tracking problem** was decomposed into a set of different modules. Each of these modules has different tasks and could be easily replaced, if needed. In this way the code is more testable and flexible. Apart from that the overall complexity of the program is reduced.

## Main Tasks

The new tracking approach can be found **[here](../../../src/tracking_2022_python)**. It has currently three main tasks, which are:

- to receive the video data from the camera
- to identify all balls and the pocket events
- to send all coordinates of the balls and also the pocket events to the processing

## Options

To start the tracking code you have to use the following command:

```bash
 python main.py
```
To be able to debug the tracking code you can use the following command:

```bash
 python main.py --debug true  
```

If you want to play with the parameters which are use dby the position tracking module to identify the balls, you can use the following command:

```bash
 python main.py --calibrate true
```

## Modules

There are **six** modules, which are handling the whole tracking process:

- **[camera_module.py](../../../src/tracking_2022_python/camera_module.py)**
- **[calibration_module.py](../../../src/tracking_2022_python/calibration_module.py)**
- **[recording_module.py](../../../src/tracking_2022_python/recording_module.py)**
- **[ball_type_module.py](../../../src/tracking_2022_python/ball_type_module.py)**
- **[position_tracking_module.py](../../../src/tracking_2022_python/position_tracking_module.py)**
- **[pocket_tracking_module.py](../../../src/tracking_2022_python/pocket_tracking_module.py)**

### Camera Module

The camera module is used to create color, depth and infrared frames, additionally  which can be later used for the tracking of the balls and for the pocket events. It uses the libkinect2 library to get the frames from the kinect. Any other camera could be used in the future as long as it provides the needed frames (depth and color are currently used within the tracking code). 

The calibrate_frame method can technically be used to automatically crop the image of the camera to the playfield, but it is not used in the current version of the tracking code. The get get_cropped_frames method is used to get the color, depth and infrared frames, the color and depth frame are also available as "pre-cropped" frames which are already cropped to the playfield. The depth_map_to_image_custom method is used to "crop" the depth frame to a specific height, currently it drops all data less than 180cm and more than 190cm, as the Kinect has a Range of up to 8 meters this is needed because the depth frame only allows for 256 different values and without adjusting the interesting data (the balls) would be lost in the noise. One single frame can be created due to usage of the calibration data, which is stored in the calibration_data.json file. The calibration data stores the height, the width, the x- and y-axis of the table.  


### Calibration Module

The calibration module is used to store default settings needed for the recognition of single circles on the billiard table. All created settings are written in tracking_calibration_data.json.
The minDist value stands for the minium distance that the algorithm should keep between two circles. gradientForEdgeDetection is for the Canny Edge detection algorithm. The minRadius and maxRadius are used to find the circles. The minRadius is the minimum radius of the circle that should be found. The maxRadius is the maximum radius of the circle that should be found. If you want to close the calibration window without saving , you have to press the "esc" key on your keyboard. If you hit the "y" key on your keyboard, the calibration data will be saved in the tracking_calibration_data.json file.


### Recording Module

This module is implemented only for debugging reasons. It could be used for video recordings based on the color and the depth frames given from the camera module. It is preconfigured for the KinectV2 camera. The recording is done in the .avi format. The video is saved in the same directory where the tracking code is located. To record a video (perhaps for working on the tracking code from home) you just need to call the record() method and pass the frame dictionary as an argument. The frame dictionary contains the color and the depth frames.

### Position Tracking Module

This module is used for the tracking of the balls. It implements a big part of logic needed for the whole tracking process. Nearest neighbour algorithm is used to handle the pocket events (ball in pocket) and the tracking of the ball positions. Another main function here is track_balls, which process all incoming frames and identify the balls on the billiard table. First the color frame is used to identify any circles (balls) and then after these found balls are verified using the isanyballclose() method to check the depth image if any ball is actually there. This is done because the depth frame has very low resolution and also struggles with the black ball. The found balls are returned as tuples of x and y coordinates. Tracking will only start returning balls when 16 balls where found, for best results all 16 balls should be placed on the table before starting the tracking. After the initial 16 balls were found the balls of the next frame will be assigned using a simple nearest neighbor algorithm.

### Ball Type Module

This module is handling the color detection of the balls. It returns the color of each ball on the billiard table. To further configure the color recognition follow the instructions at the bottom of the file. The Ball Type Module takes the array of Ball x,y tuples and adds a third value to it signifying the color.

### Pocket Tracking Module

                0 ----- 3   Illustration for the pocket numbers
                |       |
                |       |
                1       4        _
                |       |       |-|  __
                |       |       |=| [Ll]  <- Computer
                2 ----- 5       "^" ====
    
    |   <- Door 
    |

This module is handling the pocket events. Based on color histogram each pocket event could be identified. At the beginning of the tracking process an average histogram value is calculated for every pocket over 100 frames. After Pocket events are detected, if the value of the histogram in the frame deviates more than 1% (held in the threshold variable) from the average value it is checked if any ball is close to the pocket (using the check_if_any_ball_near() if any ball is close in the frame a true pocket event is detected. As we had problems with Pocket events getting detected multiple times pocket events are buffered over FRAME_COUNT_AVERAGE frames to prevent this.

### Main Function
The Main function currently handles the network connection and through the draw_front_end_frame method has a builtin frontend which helps debugging. The runEveryFrame method calls all other modules and the data is passed to them accordingly. At the end the Frame which is sent to the Processing is created for this the ProtoBuf Classes have to be used. Before sending the Coordinates out they are normalized to prevent positioning errors between the tracking and the fronted.

