# MQTT-Addon Documentation Sending

This document explains how the MQTT-Addon works in the Game.
**There are some small differences between the Addon in the Game and the Addon in the Simulation which matter!**

## Overview

Godot has little MQTT support, the best Addon we could find was https://github.com/goatchurchprime/godot-mqtt.
This is working fine, except when it comes to the speed of sending Messages, I will go into this in the **Can not send high Frame Rate** section below.

## Addon as child node

The script gets stored in the scene **Gameboard/Main.tscn** in the 2D-node **MQTT-Addon**, which is a child of the 2D-node **MQTT**. 

## MQTT

The **MQTT** Node refenrences the script **MQTT-Addon** :

``` 
mqtt = $MQTT_Addon
```

## binarymessages = true

Inside the Addon script the variable **binarymessages** is declared as true, this is important since we receive protobuff data.
But for publishing the json with the rgb values for the we need to change it. 
**This different to the simulation Addon**, since we set inside of the publish function in MQTT-Addon **binarymessages** to **false** during its execution.

It is to be considered to find a better solution for this problem, depending on how much more information the Game is supposed to send.
The simplest solution would be to just use binarymessages in general.  

## connect_to_broker()

Before connecting to the broker a client id needs to be assigned:

```
mqtt.client_id = "s%d" % randi()
```

Then we can connect:

```
mqtt.connect_to_broker("tcp://localhost:1883")
```

## subscribe()

It is recommended to wait 3 seconds between connecting and subcsribing to the broker.
The function takes 2 Parameter 
1. **Topic** ("tracking") 
2. **QoS** (0 = no QoS):

```
await get_tree().create_timer(3).timeout
mqtt.subscribe("game/updates", 0)
```

## publish()

The Function uses 4 Parameters
1. **Topic** 
2. **Message**
3. **Retain Flag** (bool)
4. **QoS** (0 = no QoS)

```
mqtt.publish("game/lights", jsn_rgb, false, 0)
```

## Can not send high Frame Rate

This error occurs when sending with more than 5 messages per second.
The Addons has its limitations when it comes to speed, it takes a while to execute the publish function (somewhat less than 0.2s).
Since its using global variable in the script which are relevatn for the publish function, an error occurs leading the game to crash if the publish function gets called before its previous call was finished.
We tried Threading, but the way we reference the **MQTT-Addon** in the **MQTT** section above makes it extremly unpractical.
We would have to find a better way, which we couldnt find. 

This problem occured to us in the later half of the project and since its only an issues during the simulation and not the real Application we decided to settle for the Script which is used and explained int the **Simulation-Assistant Folder**

## Current State of Simulation

Therefore in the Simulation the MQTT Addon is currently not beeing used to send the data. 
The besides the named differences the Simulation works as described above and is working if sending less than 6fps.
Make sure to have the publish to the same Topics in both projects if you want to enable it and set in Datasender the variable to following:

```
var send_rate := 5  # Nachrichten pro Sekunde (Hz)
var use_udp := false   # Wechsle hier zwischen MQTT (false) und UDP (true) 
```