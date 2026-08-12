# Helper-Window Dokumentation

Dieses Dokument erklärt die Funktionsweise des Helper-Window, welcher die Spielinformationen und Benutzeroberfläche verwaltet.

## Übersicht
Die Benutzeroberfläche zeigt folgende Informationen in Echtzeit an:

1. Spielernamen
2. Zuganzeige (wessen Zug)
3. Pott-Anzeige für versenkte Bälle
4. Farbzuordnung (Voll / Halb)
5. Zeit und Zugzähler
6. Punktestand
7. Spielende-Popup mit Gewinneranzeige


Die gesamte Logik basiert auf einem Control-Node und reagiert auf verschiedene Signale aus dem Spiel (via _SignalBus_).

## Aufbau
Die wichtigsten Bestandteile des HUDs:

1. **nameLabel1, nameLabel2:** Namen der Spieler
2. **yourTurnLabel:** Zeigt an, welcher Spieler am Zug ist - verschiebt sich via alignment
3. **p1Balls, p2Balls:** Zeigen die versenkten Bälle der Spieler an
4. **p1Color, p2Color:** Zeigen die zugewiesenen Farben (Voll / Halb)
5. **p1Score, p2Score:** Zeigen den aktuellen Punktestand
6. **time_label, turns_label:** Zeigen verstrichene Spielzeit und Anzahl an Zügen 


## Initialisierung Ablauf

1. _Beim Start des Spiels:_
2. Verbindet sich der HUD mit allen relevanten Signalen (SignalBus)
3. Lädt Spielername aus PlayerNames-Singleton
4. Setzt Spielzeit und Zugzähler auf 0
5. Lädt Ballbilder aus dem Verzeichnis res://Textures/ball_assets


Signale & Verhalten
Signal	Reaktion des HUDs
- **activePlayer_changed(cp) / _on_turn_switched** :	Aktualisiert yourTurnLabel, hebt aktuellen Spieler hervor, erhöht Zähler
- **display_pottedball(ball) / _on_potted :**	Zeigt versenkte Bälle im UI an bzw. fügt diese dem UI-Element hinzu (inkl. Farbe & Zuordnung) 
- **player_color(player, color) / _on_color :**	Zeigt Farbe (Voll/Halb) für Spieler 1 oder 2 an
- **player_won(player) / _on_win :**	Pausiert Spiel, zeigt Gewinn-Nachricht
- **player_lost(player) / _on_lost :**	Zeigt Verlustmeldung + Gewinnername
- **send_turn_score(score) / _on_turn_score :**	Aktualisiert Punktezähler für aktuellen Spieler (Punktestand am Ende des Zugs)
- **send_final_score(score) / send_final_score :**	Zeigt Endpunktestand im Popup / Zeigt Finalpunktestand


### Bälle anzeigen

Versenkte Bälle werden über ein geladenes TextureRect-Objekt mit passendem Bild und Stretching dem jeweiligen Spielerbereich hinzugefügt. Schwarze Bälle werden unabhängig von der Farbzuteilung dem aktuellen Spieler angezeigt.

### Farbzuordnung
Wird ein Spieler einem Balltyp (VOLL oder HALB) zugewiesen, erscheinen entsprechende Icons bei den Spielern.

### Was das Helper-Window intern speichert und was nicht:
Die Namen der Spieler werden einmal auf die Label gesetzt und dann immer von diesen gereferenced.

Der aktuelle Spieler wird in current_player gespeichert und nicht direkt von der spiellogik geholt Popup-Fenster für Spielende mit Nachricht und Buttons (per default hidden, zum bearbeiten hidden ausschalten)



### Zeit und Züge
Die Spielzeit wird im _process(delta) getrackt und als "hh:mm:ss" angezeigt. Jeder Spielerwechsel erhöht den Zugzähler.

### Spielende
Das Spielende wird durch player_won oder player_lost ausgelöst:

Das Spiel wird pausiert (get_tree().paused = true)

Das Popup mit Nachricht und finalem Punktestand wird angezeigt

Das Popup kann durch den Quit-Button geschlossen 
