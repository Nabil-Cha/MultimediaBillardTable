# Documentation for changing the height of the billard-table

	Requirements:
		- either Linux OS (Ubuntu) or VM on Windows with Ubuntu-Image (Oracle VM)
		- USB 2.0 to 4x Rs232 cable (USB A to 4x VGA)
		- plus-minus green cable
		
		
# Preparation

	# in the VM:
		- add the Ubuntu-Image
		- activate the port serial ports in the settings of the VM
		
	# in Ubuntu:
		- open terminal and put these commands in:
			-	"sudo apt install gtkterm"
			
		- bottom-right of the VM window -> click on the usb cable icon -> check the box for the Rs232-cable.
			(you can check via command: "lsusb", if the cable is connected to the VM)
			
			
# How to
	
	- connect the one of the VGA-cables (i.e. VGA A) with the FMTronic Rs232
	- put in the "plus-minus" green cable for power into the FMTronic Rs232
		
	# GTKTerm
		- console command: "sudo gtkterm"
		- configuration -> port -> select ttyUSB0 for Port; Baud rate: 9600
		- view -> send hexadecimal data
		
	# Rs232 Relay:
		- there are (essential) 7 ports that can be communicated to via GTKTerm
		- port 01 is the "main" port that always needs to be activated to change the leg height
		- port 2 and 3 are for increasing and decreasing the height.
		- port 4 to 7 represent each a leg
		
		
		
			  ff 06 0----3 ff 07
					|    |
					|	 |
					|	 |			
					|	 |
			  ff 05 2----5 ff 04
		
		# ommands:
			- "ff port-nr activate/deactivate"
			i.e.: ff 04 01 -> 01 activation | 00 deactivation
			- ff 0a 00 -> deactivate all
			
			CAUTION! Don't change the height of more than 2 legs at the same time! Best would be only one leg a time!
			If you want to change the height of two legs at a time, activate ff 01 last.
			
		
		