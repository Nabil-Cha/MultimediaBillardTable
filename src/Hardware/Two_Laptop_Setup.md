# Two-Laptop Setup — Godot on a Separate Laptop

## Architecture

```
Laptop A (main)                     Laptop B (game)
├── Mosquitto broker  ◄──Wi-Fi──►   └── Godot (game runs here)
├── USB cable to Pi
│
Raspberry Pi (192.168.137.2)
└── LedServer.py
```

Laptop A keeps the broker and the Pi connection.
Laptop B only runs Godot and connects to Laptop A's broker over Wi-Fi.

**Nothing changes on the Raspberry Pi.**

---

## Step 1 — Both Laptops on the Same Network

Connect Laptop A and Laptop B to the **same Wi-Fi network**.

---

## Step 2 — Find Laptop A's Wi-Fi IP

On **Laptop A**:
```powershell
ipconfig
```

Look under `Wireless LAN adapter Wi-Fi`:
```
IPv4 Address: 172.16.x.x    ← note this address
```

> ⚠️ This IP can change every time Laptop A reconnects to Wi-Fi.
> Always check it again after reconnecting.

---

## Step 3 — Point Godot on Laptop B to Laptop A

On **Laptop B**, edit:
```
src\Game_2.0\Gameboard\mqtt.gd
```

Change the broker address:
```gdscript
# Instead of:
mqtt.connect_to_broker("tcp://127.0.0.1:1883")

# Use Laptop A's Wi-Fi IP (example):
mqtt.connect_to_broker("tcp://172.16.205.168:1883")
```

---

## Step 4 — Firewall on Laptop A

The inbound rule must exist (usually already done):
```powershell
New-NetFirewallRule -DisplayName "Mosquitto MQTT" -Direction Inbound -Protocol TCP -LocalPort 1883 -Action Allow
```

The `mosquitto.conf` must contain (already the case):
```conf
listener 1883 0.0.0.0
allow_anonymous true
```
`0.0.0.0` means Mosquitto accepts connections from any network interface,
including Wi-Fi.

---

## Step 5 — Test the Connection from Laptop B

On **Laptop B**:
```powershell
Test-NetConnection -ComputerName <Laptop-A-IP> -Port 1883
```

Expected:
```
TcpTestSucceeded : True
```

If `True` → start the game on Laptop B, everything works.

---

## ⚠️ Known Problem: University Networks (eduroam)

**eduroam and similar university networks often block device-to-device
connections** (client isolation). If `Test-NetConnection` fails even though
everything is configured correctly, this is the reason.

### Workaround — Mobile Hotspot on Laptop A

1. On **Laptop A**: `Settings → Network & Internet → Mobile hotspot` → **On**
2. Connect **Laptop B** to this hotspot
3. Laptop A's hotspot IP is usually `192.168.137.1`

Then in Godot on Laptop B:
```gdscript
mqtt.connect_to_broker("tcp://192.168.137.1:1883")
```

> Note: Windows Mobile Hotspot uses the same `192.168.137.x` subnet as the
> Pi's USB connection. This normally works fine since they are separate
> adapters, but if there are conflicts, check `ipconfig` to see which
> adapter got which address.

---

## Startup Order (unchanged)

```
1. Laptop A: Start Mosquitto
   mosquitto -v -c <repo>\src\SimulationAssistant\mosquitto\mosquitto.conf

2. Pi: Start the LED server
   ssh pi@raspberrypi.local     (pw: raspberry)
   sudo python3 LedServer.py

3. Laptop B: Start Godot and run the game
```

---

## Verify Everything Is Connected

On **Laptop A**:
```powershell
netstat -an | findstr "1883"
```

Expected:
```
TCP  0.0.0.0:1883           LISTENING     ← Mosquitto running
TCP  172.16.x.x:1883        ESTABLISHED   ← Laptop B (Godot) connected
TCP  192.168.137.1:1883     ESTABLISHED   ← Pi connected
```

---

## Troubleshooting

| Problem | Cause | Fix |
|---------|-------|-----|
| `TcpTestSucceeded : False` | eduroam client isolation | Use mobile hotspot workaround |
| `TcpTestSucceeded : False` | Firewall on Laptop A | Add inbound rule for port 1883 |
| Godot: `MQTT not ready` | Wrong IP in mqtt.gd | Re-check Laptop A's current Wi-Fi IP |
| Worked yesterday, not today | Laptop A got a new Wi-Fi IP | `ipconfig` on Laptop A, update mqtt.gd |
| LEDs not reacting | Pi or broker down | Check `netstat` on Laptop A |
