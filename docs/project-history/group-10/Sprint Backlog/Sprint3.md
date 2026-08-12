# Sprint 3 17.05.23 - 07.06.23

For this sprint, we decided to extend it to last 3 weeks instead of the normal 2. This is because of 2 reasons. The 1st reason being that our targets are a bit more ambitious and require the extended time to complete. The 2nd reason is that we need to be realistic about the amount of time people currently have to spend on this project. The professor also gave the following feedback based on our Sprint 2 backlog:
Show milestones, show what things are getting carried over, set realistic goals (want to have mostly compelted tasks).

### Milestones
1. Pi hardware set up, connected to MQTT server and code implemented into processing
2. Brand new Java frontend including a new board, and effects for pocket events
3. Implement new calibration
4. Python and Java code fully optimized

<br>

We created three teams for this Sprint based on the goals of our team currently. These teams include the following members:

*Optimization team*: Markus, Jan, Christian, Ben, Gabriel\
<br>
Reduce tracking latency - Markus, Jan\
Implement new calibration into our project, taking inspiration from other billiard projects - Christian, Ben, Gabriel\
Investigate API communication, GPU usage (threads and processing), reinstall windows - Jan, Markus

<br>

*Raspberry Pi team*: Alexsis, Aziz, Csongor, Zeryaab, Moiz, Dylan\
<br>
MQTT connected to processing code - Aziz\
Mounting the hardware - Csongor, Alexis, Zeryaab\
Network setup - Aziz

<br>

*Frontend team*: Sara, Milo, Garcia\
<br>
Pocket event effects - Sara\
Connect frontend to processing - Sara, Milo\
Draw triangle with ball placements - Garcia

 Below our the tasks that each team aimed to complete.


 ### OPTIMIZATION TEAM:

  -Reduce the tracking latency to at least 0.5 seconds\
  -New calibration code that allows the user to set the size of the board at the beginning of the game\
  -Investigate API usage\
  -Investigate GPU usage\
  -Reinstall Windows


   ### RASPBERRY PI TEAM:

  -Implement raspberry pi for pocket events\
  -Implement MQTT\
  -Mount all Pi hardware and sensors\
  -Set up the network\
  -Connect MQTT to processing code


   ### FRONTEND TEAM:

  -Create callbacks for the pocket event effects\
  -Connect to processing in order to get infor on pocket events form the MQTT server\
  -Draw a green board with a triangle and circles to represent where you set up the balls
