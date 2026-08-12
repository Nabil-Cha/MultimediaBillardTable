# Week 2 19/04/23

This week we started by having a recap of what everyone did and what we learned.<br> We decided to start off by running the whole app ourselves.<br>We later decided to split into teams dividing the work into a research team, raspberry pi team and optimization team.<br>We figured out how to run the project in the lab. 

 
### How to run the project ###
***Windows user:*** BillardReloaded (default user) 

***Password:*** billard 

  

Source code is currently under E:\test\multimediabillardtable-9 

(there is also code under C:\Users\BillardReloaded\test\multimediabillardtable-9, that seems to be outdated) 

  

1. Place balls onto the table 

2. Go to src/tracking_2022_python 

3. Run python main.py 

  * If that fails with a Kinect timeout error, try to wiggle the Kinect USB cable plugged into the PC 

<br>

This opens a Python window with bright green background color tracking the ball positions. <br>
If no ball positions are shown, wait a bit. <br>
You can also run in debug mode with python main.py --debug debug (the second debug here probably does not matter, can be any text) 

  

*To additionally use the Java processing and React frontend do the following:* 

1. Start the Python tracking code as described above 

2. Minimize the Python window with the bright green background 

3. Open IntelliJ and run the Main class (should already be configured by default, just need to click the green triangle icon at the top right) 

4. Go to src/Frontend 

5. In PowerShell (cmd does not seem to work) run npm run start 

  (can also use the Terminal windows in VS Code or IntelliJ to run this; they use PowerShell) 

  If this fails saying that port 3000 is already used, open Task Manager and terminate any Node.js processes. 

*This should open an Edge browser window which shows the game*

6. Click on the Edge browser icon to give it focus, then press F11 to make it fullscreen 

  

***Note:*** If the game erroneously detects a pocket event, it will stop tracking one ball. Not sure if there is a way to "undo" this; in the worst case you have to restart everything. 

 

We think that by using raspberry Pi’s we can remove the issue of the pocket events. 

 
