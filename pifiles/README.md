# Codes
This file explains what kind of codes we have implemented on the different Raspberry Pis.

See also [`Pi_setup.md`](./Pi_setup.md) for additional information on how the Pis are set up.

## Wifi configuration
Both the client pis and the mqttpi should have a [`wpa_supplicant.conf`](./wpa_supplicant.conf) file in the `/etc/wpa_supplicant` directory.

## Client Pis
The client pis have two files in the `home/pi` directory: `pubtopic.sh` and `sensor.py`

### pubtopic.sh
[`pubtopic.sh`](./pubtopic.sh) contains a short bash script, which runs automatically when the pi is turned on (see `pubtopic.service` below), and it starts running `sensor.py`.

The executable permissions have been set with:
```bash
sudo chmod 755 pubtopic.sh
```

### sensor.py
`sensor.py` is responsible for sending a message to the mqtt topic, when one of the 3 IR sensors connected to the raspberry pi senses a ball. There are 6 pockets in total, numbered from 0 to 5. Client1pi is connected to pockets 0,1,2, while client2pi is connected to 3,4,5.

The code of `sensor.py` differs slightly between client1 and client2 due to the different pocket numbers they handle, that is why there is [`sensor(1).py`](./sensor(1).py) and [`sensor(2).py`](./sensor(2).py) in this directory for the client1, respectively client2. However, on the Pis this file is only called `sensor.py`.

### pubtopic.service
[`pubtopic.service`](./pubtopic.service) is located in `/etc/systemd/system/pubtopic.service`, and it ensures that `pubtopic.sh` runs on startup.

The service had been registered with:
```bash
sudo systemctl enable pubtopic.service
sudo systemctl daemon-reload
sudo systemctl start pubtopic.service
```

To view the log for the service, run the following (`-r` shows the latest events first):
```bash
sudo journalctl -r -u pubtopic.service
```

Note: The system time of the Pi might not match the real world time. Use `date` to get the current system time of the Pi, to compare it with the time of the journal entries.

## Mqttpi
### Startup directory
Mqttpi has a startup folder in its home directory, which contains [`script.sh`](./script.sh), a short bash script that runs automatically when the pi is turned on (`/startup/script.sh`).
This script makes the mqttpi subscribe to the mosquitto topic called 'Pocket_event' (this is where the clientpis publish which pocket event they detected).

### subtopic.service
[`subtopic.service`](./subtopic.service) is located in `/etc/systemd/system/subtopic.service`, and it ensures that `script.sh` runs on startup.
