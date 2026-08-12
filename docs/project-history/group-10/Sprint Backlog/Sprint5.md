# Sprint 5 21.06.23 - 05.07.23

For Sprint 5 we revisited our initial goals of the project to see how close to completion we have really come. This is the final sprint of the project so we are eager to complete as many of our initial goals as we can.

### Milestones
1. Pi hardware set up ✅ connected to MQTT server ✅ code implemented into processing 🚧
2. Brand new Java frontend including a new board ✅ and effects for pocket events 🚧
3. Implement new calibration 🚧
4. Python and Java code fully optimized ✅

### Goals
These goals were objectives we wanted to achieve from the beginning of the project. It shows what has been completed, what is still in progress and what we have abandoned.

1. Improve the reliability of pocket events✅ 
2. Improve the general perfomance of the game to less than a 1sec delay through python and java code optimization ✅ 
3. Move all data from start to finish, where the frontend receives data from processing and displays it on the screen and combine with an api call 🚧
4. Game logic ❌

<br>

We created four teams for this sprint based on the goals of our team currently. The teams and members involved can be seen below:

*Functionality Team*: Markus, Jan\
<br>
Connect to the frontend - Markus, Jan\
Calibration where you can crop the screen must be tested - Markus\
Calibration where you can do depth calibration (potential goal) - Jan, Markus

<br>

*Raspberry Pi Team*:Aziz, Csongor\
<br>
Callback function - Aziz, Csongor\

<br>

*Frontend Team*: Sara, Milo, Garcia, Dylan, Gabriel, Zeryaab\
<br>
Each pocket will have an id that comes from processing. The frontend must have assigned a location to each pocket id. When you receive an index, create a pocket effect at that pocket id location - Sara\
Change the ball colours to match those of our game - Dylan\
Make a seperate thread, thats a listening socket to receive data. Need a function to convert those frames into actual coordinates - Markus
Write callback that if data received succesfully, clears group of children and rerenders in new position - Zeryaab and Gabriel
-Curently all objects on the screen are displayed in one group, we want all balls in a sub group/ a new seperate group so that when children are cleared the triangle and white object doesnt reappear - Milo

*Documentation Team*:Moiz, Alexis, Christian, Ben\
<br>
Weekly log - Moiz\
Documentation of Pi team - Alexis\
Optimization documentation - Christian\
Functionality documentation - Ben\
