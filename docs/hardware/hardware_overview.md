# Hardware overview


***Disclaimer:** Please edit this file when anything is changed.*

## General Overview

<img src="images/table.jpeg" alt="table"  >

The billardtable consists of the table itself, with the playing field projected from below by 3 beamers. In the rails of the table there are 12V LED-strips with 180 individually programmable LEDs and 18 5V LED-spots.
The LED-strips are controlled by a raspberryPi which is under the table.
Above the table are 2 Cameras for ball-tracking and a 100W 230V LED-spotlight to illuminate the table for the tracking.

Additionally the table has height control via a 12V KMTronic RS232 Relais box.

## Power supply

Below the table on the center strut is a 230V AC to 12V DC and 5V DC converter with a total max current of 8,5A.

<img src="images/power_supply.jpeg" alt="power supply" width="500" >

## Beamer projection

The 3 beamers are virtually configured to work as one on the OS, using Nvidia Surround. In casethis configuration gets reset or lost, please see [NvidiaSurround Setup Guide](../NVidiaSrround/NVIDIA_Surround_Setup_Guide.md).

## Tracking System

The ball-tracking system has 2 Cameras atop the table for ball tracking:
- A Xbox Kinect camera with 30fps and a rolling shutter and color vision
- A 100fps grasycale camera with global shutter

Additionally a 230V 100W LED spot light (Brennenstuhl JARO 7060) is installed tp illuminate the table for the cameras.


## LED strips and spots

Around the table railing 6 in series parts of 12V LED-Strips with 180 individual LEDs and 18 single 5V LED-Spots.

LED-strip segment:

<img src="images/led_strip.jpeg" alt="led strip segment" width="300">

LED-spot:

<img src="images/led_spot.jpeg" alt="led spot" width="300">

As the whole LED-strip is to long for a single 12V power feed, on below at hole 5 and one at hole 2 is installed to support the whole strip.

![cable lables](images/power_connection.jpeg)

![led strip connection](images/led_strip_connection.jpeg)

This displays the whole 12V circuit:
![circuit_diagram](images/BilliardRaspi_bb.jpg)

## Table height control

The table's legs' height can be controlled viathis KMTronic RS232 Relaisbox:
<img src="images/height_control_box.jpeg" alt="relaisbox" width="300">

## Current Problems

### Power supply
The current DC power supply cannot deliver enough current to control all 4 legs of the table simultaneously. Therefore this feature is not in use at the moment. Talk to Prof. Rapp about this.

### Beamers
The beamers are working together and cover almost the whole playing field, but mechanical as well as software adjustment is needed to align them perfectly to the field without casting shadows due to blocking the projection themselves.

### LEDs
The 5V LED-spots don't work at the moment and need checking. Either they are burned out or have got bad soldering (like the LED-strips had before).

### Tracking system
Only the Kinect camera is used for tracking, even though the smaller cam has a higher frame-rate and a global shutter. This is due to the color image sensor of the connect, which is used for identifying the balls. Changing the tracking to use both cams could lead to better motion tracking.

