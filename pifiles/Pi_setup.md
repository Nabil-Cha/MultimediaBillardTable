# Raspberry Pi Setup
## Introduction 
The Raspberry Pi will be used to detect pocket events with better accuracy and reliability than the version with the cameras. 2 Raspberry Pis are mounted on the table, each connected to 3 Infrared proximity sensors (1 in each hole). 2 Other Pis will be used for the communication between the Pis and the Lab PC.

## Setup
**4** Raspberry Pis are currently in use :

#### Hotspot
This acts as a WLAN access point.

Credentials :
- hostname : hotspotpi
- user : pi
- password : raspberry
- WLAN credentials: Access point : hotspot pi , Password : mmbt2023

#### MQTT Broker 
This board will be the MQTT Broker. Other Pis will publish on topics here, to which the Lab PC is subscribed

Credentials :
- hostname : mqttpi
- user : pi
- password : raspberry

MQTT Connection info :
- address : mqttpi.local
- port : 1882

#### 2x Clients
These will be the Pi that are connected to the sensors.

Credentials :
- hostname : client1pi & client2pi
- user : pi
- password : raspberry

## Startup
1. Power on the hotspot Pi and wait until its WiFi hotspot is visible (from the PC or a phone)
2. Power on the mqtt Pi
3. Plug in the other Pis

## Troubleshooting
Normally, you only have to plug in the raspberry pis, and the necessary python code on the clients starts running on its own, and the mqttpi subscribes to the mqtt topic by itself. If this doesn't happen, do the following:

### SSH into the clients
Connect to the hotspotpi (select it from Network and internet settings), then open cmd, and type `ssh pi@client1pi.local`, then type in the password (see above). Then, type `python3 sensor.py`. Type `exit` to stop the SSH session, and repeat for the other client pi.

### SSH into mqttpi
Connect to the hotspotpi (select it from Network and internet settings), then open cmd, and type `ssh pi@mqttpi.local`, then type in the password (see above). Then, type `./script.sh`. Alternatively, you can write `mosquitto_sub -t "Pocket_event"`.

### Connect monitor and keyboard
If using SSH is not possible, as last resort you can connect a spare monitor and keyboard in the lab to the Pi to access it. On the table next to the lab PC there are the needed USB and HDMI adapter cables.

## Example Scenario
```mermaid
sequenceDiagram
participant client1
participant client2
client1->>mqtt Broker: {hole: x}
mqtt Broker->> Lab PC : {hole: x}
Lab PC ->> Lab PC : Callback Function (animation + processing update)
```
