# Raspberry-Pi Setup

## Anschluss PC

### Kabel PC

<img src="img/PC.jpg" width="600" height="600">

### Kabel RasPi

<img src="img/Raspi.jpg" width="600" height="600">

### Einstelungen

1. Kabel an PC anschließen
2. IP Prüfen: IP des RNDIS Gadget muss `192.168.137.1` sein

<img src="img/Device.jpg" width="600" height="600">

<img src="img/IP.jpg" width="600" height="600">

3. ssh auf den RasPi: `ssh pi@raspberrypi.local` pw `raspberry`  
4. Auf andere LED scrite prüfen -> siehe unten  
5. LedServer starten

## Software

# Raspberry Pi Setup — LED Server

## Hardware Connection

1. Connect the USB cable to the PC
2. Verify IP: the RNDIS Gadget adapter must be `192.168.137.1`
3. SSH into the RasPi: `ssh pi@raspberrypi.local` — password: `raspberry`
4. Check for other running LED scripts → see below
5. Start the LedServer

---

## Startup Order (IMPORTANT!)

1. Start Mosquitto on Windows:
   ```
   mosquitto -v -c <path>\mosquitto.conf
   ```
2. Start the LedServer on the Pi:
   ```
   sudo python3 LedServer.py
   ```
3. Start Godot

Mosquitto MUST be running first, otherwise the LedServer crashes with
`Connection refused` and Godot gets a `TCP socket error`.

---

## One-Time Setup (only needed once per PC)

Windows Firewall rules (run PowerShell as Administrator):
```powershell
New-NetFirewallRule -DisplayName "Mosquitto MQTT" -Direction Inbound -Protocol TCP -LocalPort 1883 -Action Allow
New-NetFirewallRule -DisplayName "Godot MQTT" -Direction Outbound -Protocol TCP -LocalPort 1883 -Action Allow
```
These rules are stored permanently and survive reboots.

Disable Mosquitto on the Pi (otherwise two brokers run in parallel and
messages never reach the other side):
```bash
sudo systemctl stop mosquitto
sudo systemctl disable mosquitto
```

---

## Software

### LedServer

* Start command: `sudo python3 LedServer.py`
* Before starting, check that no other server instances are running: `ps aux`
* If other Python LED scripts are running, kill them: `sudo kill -9 <pid>`
* Requires root privileges (hardware access to the LED strip)
* Receives semantic events via MQTT, topic: `game/lights`
  * Payload is a JSON object per `LED_Message_Contract.md` (schema v1)
  * NOT the old `[R, G, B]` array format anymore!
  * All color/animation mapping happens inside the LedServer
* Note: the LED strip is driven as GRB (not RGB)

### Python

* WARNING: very outdated Python version (v3.5), upgrading is difficult
* NO f-strings allowed (Python 3.6+ only)! Always use `.format()`:
  ```python
  print("Value: {}".format(x))
  ```
* Installing libs is tricky: install with `sudo pip`, then copy to the
  correct folder under `/usr/local/lib/[...]`
* When copying code from documentation, watch out for the Python version

### Linux (general)

* Potentially very old software versions; `vi` and `vim` do not work —
  use `nano` for editing
* Updates do not work (`apt update && apt upgrade`), no time to fix it
* For the Raspberry to have internet access, the Wi-Fi card's internet
  connection may need to be shared (same place as the IP settings)

---

## Known Network Problems

* **Windows sometimes loses the static IP of the RNDIS Gadget**
  * Symptom: `ping 192.168.137.2` fails; `ipconfig` shows `169.254.x.x`
    instead of `192.168.137.1`
  * Fix: reset the IP in `ncpa.cpl` → Ethernet adapter → IPv4 Properties:
    ```
    IP address:  192.168.137.1
    Subnet mask: 255.255.255.0
    Gateway:     (leave empty)
    ```

* **Godot: NEVER use `localhost` as the broker address!**
  * `localhost` resolves to IPv6 (`::1`) on Windows, but Mosquitto only
    listens on IPv4 → connection hangs forever in state `SYN_SENT`
  * Always use `tcp://127.0.0.1:1883`

* **Two brokers running in parallel**
  * If Mosquitto also runs on the Pi, Godot and the LedServer connect to
    different brokers and never see each other's messages
  * Fix: disable Mosquitto on the Pi (see One-Time Setup)

---

## Quick Test Without Godot

Send an LED event manually (PowerShell):
```powershell
mosquitto_pub -h 127.0.0.1 -p 1883 -t "game/lights" -m '{"schema":1,"type":"turn_changed","player":{"name":"Test","group":"NONE"}}'
```

Check connections:
```powershell
netstat -an | findstr "1883"
```
* `LISTENING` → Mosquitto is running
* `127.0.0.1:xxxx ESTABLISHED` → Godot is connected
* `192.168.137.2 ESTABLISHED` → Pi is connected

### Test all events

```powershell
# turn_changed — color wipe in player color
mosquitto_pub -h 127.0.0.1 -p 1883 -t "game/lights" -m '{"schema":1,"type":"turn_changed","player":{"name":"Alice","group":"NONE"}}'

# group_assigned — pulse in group color, then hold
mosquitto_pub -h 127.0.0.1 -p 1883 -t "game/lights" -m '{"schema":1,"type":"group_assigned","player":{"name":"Alice","group":"FULL"}}'

# ball_potted — white flashes, then player color
mosquitto_pub -h 127.0.0.1 -p 1883 -t "game/lights" -m '{"schema":1,"type":"ball_potted","player":{"name":"Alice","group":"FULL"},"ball":{"color":"YELLOW","pocket":2}}'

# foul — red blinking
mosquitto_pub -h 127.0.0.1 -p 1883 -t "game/lights" -m '{"schema":1,"type":"foul","player":{"name":"Alice","group":"FULL"},"foul":"CUE_BALL_POCKETED"}'

# player_won — rainbow celebration
mosquitto_pub -h 127.0.0.1 -p 1883 -t "game/lights" -m '{"schema":1,"type":"player_won","player":{"name":"Alice"},"score":42}'

# player_lost — slow fade to black
mosquitto_pub -h 127.0.0.1 -p 1883 -t "game/lights" -m '{"schema":1,"type":"player_lost","player":{"name":"Bob"},"score":0}'
```

---

