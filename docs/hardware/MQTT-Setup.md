# MQTT-Setup mit Raspberry Pi und PC

## Ausgangssituation
- Tisch ohne Lichtsensoren und ohne Raspberry Pis in den Taschen vorgefunden.  
- Der Raspberry Pi, der als MQTT-Broker dienen sollte, war defekt.  
- Konfiguration konnte nicht wiederhergestellt werden.  
- Aufgrund von Zeitdruck haben wir entschieden, einen Raspberry Pi direkt mit dem PC zu verbinden und Internet per USB zu teilen.  

---

## Architektur

### PC
- Installierter **Mosquitto Broker**.
- Gamesoftware **publisht** auf diesen Broker.
- Mosquitto-Config:
listener 1883
bind_address 0.0.0.0
allow_anonymous true

### Firewallregel erstellt:
**Eingehende Regeln** → **Neue Regel**
Typ: **Port**
**TCP**, Port: `1883`
Aktion: **Verbindung zulassen**
Profile: **Alle** (Domäne, Privat, Öffentlich)
Name: `MQTT 1883 Eingehend`

### Raspberry Pi
- Mosquitto installiert und Verbindung mit PC-Broker getestet.
- Script subscribed auf `game/lights` und empfängt Farbänderungen für die LEDs.

### Windows Netzwerkfreigabe einrichten
1. `Systemsteuerung` → `Netzwerk` → **Adaptereinstellungen ändern**
2. **USB-Ethernet-Adapter** des Raspberry Pi auswählen.  
3. Rechtsklick → **Eigenschaften** → **Sharing** → Haken setzen: "Anderen Benutzern im Netzwerk gestatten …"
4. Hinweis: Dieser Schritt muss nach jedem Neustart erneut durchgeführt werden, da Windows dem Device eine neue `gadgetid` zuweist.

### Netzwerktyp festlegen
1. `Win + R` → `gpedit.msc`
2. `Network List Manager Policies` → **Unidentified Networks**
3. **Location Type** auf **Private** setzen.

---

## Funktionsweise
- Gamesoftware auf dem PC sendet Farbänderungen an Topic `game/lights` über Mosquitto.
- Raspberry Pi empfängt die Nachrichten und steuert die LEDs entsprechend.