# Starting the project

This document describes how to start the project in the lab room of the university. If you want to run the project at home, see the instructions for [replay mode](/src/tracking_2022_python/README.md#recording-and-replaying).

## Steps

For each specific Software, check Documentation in src folder!

1. Turn on the ceiling light, and optionally close the curtains; this leads to better ball detection results
2. Turn on the lab PC
3. Turn on Power Bar under Table
4. Turn on the 3 projectors below the billiard table; there is a single remote control on the table with the lab PC which can be used to turn on all of the projectors.  
Be a bit patient, it takes a few seconds until the projectors show the image.
5. Start the lab PC
6. Make sure MQTT is running (Task Manager `mosquitto.exe`), if not start with batch file on Desktop
7. Plug in Raspberry Pi and Camera
8. Start Godot Software and run tracking from git bash: `./gradlew run --args="--show --matrix 199,150;1774,121;171,962;1774,1010 --mqtt tcp://127.0.0.1:1883"`

⚠️ Before leaving the lab follow the steps [listed below](#leaving-the-lab-room).

## Leaving the lab room

1. Shut down the PC
2. Unplug the Raspberry Pi and Camera
3. Turn of the projectors
4. Unplug all Cables from PC
5. Turn Off Power Bar

The projectors will then turn off and start blinking green for a few seconds and eventually their power LED turns red.  
If one of the projectors is still blinking green after multiple minutes and you have to leave, inform the professor, or if necessary unplug and then re-plug the power cable (the projector power LED should then be red).

## Troubleshooting

Look in Documentation of specific Project Part (Tracking, Hardware, etc) under src folder
