Note: Dies ist eine Kopie von derselben Datei in ..ProcessingJava/Docs
Bitte beide synchron halten

# Kommunikation mit dem Frontend

Dieses Dokument beschreibt welche Daten, wann an das Frontend geschickt werden. 
Die spezifische Struktur der JSON strings kann in der API Dokumentation nachgeschaut werden.

# Optionen
Das Programm bietet die Option, Daten entweder über pure UDP Sockets an das Frontend weiter zu schicken oder einen Websocket zu starten,
der die Daten jeden Frame an alle registrierten Clients schickt.

## Balls
Jeden Frame werden alle Bälle, die aktuell auf dem Tisch vorhanden sind geschickt. Ggf wird ein leeres Array geschickt

## CueStick
Wenn der Cue Stick momentan sichtbar ist, wird er geschickt. Ansonsten null

## SpecialEvents
Es wird eine Liste an [Special Events](../../../src/ProcessingJava/src/main/java/org/processingFrontendAPI/EnumManager/EnumEvent.java) geschickt. 

- FREE_MOVEMENT_START -> Anzeige, dass die weiße Kugel frei bewegt werden darf
  - Position leer
  - Strings leer
- FREE_MOVEMENT_END -> Anzeige, dass die weiße Kugel nicht mehr frei bewegt werden darf
  - Position leer
  - Strings leer
- BALL_COLLISION -> Anzeige einer Ballcollision
  - Position der collision
  - strings leer
- OWN_BALL_SCORED -> Anzeige eines positiven Pocket Events.
  - Position der Pocket
  - String 1: neue Anzahl verbleibender Kugeln des Teams. String 2: aktueller Streak des Teams
- OPPOSITE_BALL_SCORED -> Anzeige eines negativen Pocket Events.
  - Position der Pocket
  - strings leer
- WHITE_BALL_SCORED -> Anzeige eines negativen Pocket Events.
  - Position der Pocket
  - strings leer
- TEAM_WON -> Anzeige des Win Screen für das gewonnene Team
  - Position leer
  - string an erster Stelle der Name des gewonnenen Team
- TEAM_TURN -> Anzeige des jetzt aktiven Teams
  - Position leer
  - string an erster Stelle der Name des jetzt neu aktiven Teams