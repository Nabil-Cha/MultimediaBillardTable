Note: Dies ist eine Kope von derselben Datei in ..ProcessingJava/Docs
Bitte beide synchron halten

# Dokumentation Processing
Das Processing ist, wie der Name schon sagt, der Bereich der Informationsverarbeitung. 
Das Processing erhält sowohl Daten vom Tracking als auch von dem User Interface und sendet ebenfalls Informationen über entsprechende Schnittstellen zurück. <br>

Hauptsächlich arbeitet das Processing mit Tracking Daten und wertet sämtliche Fouls, Spielstände, Spielzüge und Spielstatus aus. 
WICHTIG zu erwähnen ist hier, dass das Processing jedoch nicht entscheidet, ob bspw. ein Ball eingelocht wurde. 
Diese Aufgabe ist restlos dem Tracking überlassen. Ausgewertete und user-relevante Informationen werden an das User Interface geschickt, damit diese dem User kommuniziert werden können. <br>

Das Processing übernimmt somit die Rolle, das Billardspiel zu gliedern und in angemessenem Rahmen zu kontrollieren, 
um den Spielverlauf den Regeln entsprechend zu leiten. Dazu bedient sich das Processing dem Einsatz von Game States, die das Spiel erst in greifbare Status unterteilen. <br><br>


## Game States:
Das Programm arbeitet hierbei mit sogenannten "Game States". Diese kann man sich wie einen endlichen, deterministischen Automaten vorstellen, wobei die Zustandsmenge aus den Zuständen besteht, 
in denen sich das Billard Spiel befinden kann. Je nachdem, welcher Game State gerade aktiv ist, werden die ankommenden Frames anders behandelt bzw andere Berechnungen durchgeführt.
Jeder Game State ist dann selbst dafür zuständig, festzustellen wann der Gamestate wechseln soll und diesen Wechsel durchzuführen. <br>

Insgesamt sind die eingesetzen Game States erweiterbar und auch in der Anzahl variabel. Im Moment arbeitet das Processing mit 8 verschiedenen Game States, 
die alle klar definierte Aufgaben übernehmen und das Spiel so spielbar machen sollen. Ein Diagramm soll einen ersten Überblick der Spielstruktur geben: <br>

<img src="../Images/GameStates.png" alt="Game State Diagramm" style="width:auto; height:auto;"/>  

[Link zu Diagramm](https://lucid.app/lucidchart/179000ad-0a58-4f18-b915-2b8edd860b19/edit?viewport_loc=-83%2C-34%2C2535%2C1218%2C0_0&invitationId=inv_03b6abc7-374f-4744-b39d-1970def7bbf6)

Im konkreten Detail wird im Folgenden jeder einzele Gamestate erläutert. D.h. die Aufgaben, die Kommunikation über die Schnittstellen und die Übergänge zu anderen Game States werden nachfolgend veranschaulicht. <br><br>

### NULL
- Erreicht durch: Das Programm wurde gestartet oder das letzte Spiel wurde beendet.  
- Funktion: Prüft jeden Frame, ob das Spiel im Frontend gestartet wurde und vom Frontend ein entsprechendes Event geschickt wurde.  
- Nach: GAMESTART, wenn das Event empfangen wurde.

### GAMESTART
- Erreicht durch: Das Event zum Spielstart wurde empfangen.
- Funktion: Bereitet die Objekte auf das Spiel vor. zB: Erstes Team wählen
- Nach: BEFOREHIT, nachdem die Vorbereitung fertig ist

### BEFOREHIT
- Erreicht durch: Der erste Zug des Spiels oder der letzte Zug wurde beendet.
- Funktion: Prüft jeden Frame, ob die weiße Kugel angestoßen wurde
- Nach: BALLSMOVING, wenn die weiße Kugel anfängt sich zu bewegen

### BALLSMOVING
- Erreicht durch: Die weiße Kugel wurde angestoßen
- Funktionen:
  - Analysiert jeden Frame der ankommt und speichert relevante Events in der Turnhistory
  - Fügt entsprechende Events direkt zu der FrontendEventList hinzu die jeden Frame ans Frontend geschickt wird
  - Prüft, ob sich die Bälle noch immer bewegen
- Nach: EVALUATETURN, wenn alle Bälle still liegen oder wenn die schwarze Kugel eingelocht wurde


### EVALUTATETURN
- Erreicht durch: Die Bälle bewegen sich nicht mehr
- Funktion: Analysiert die Reihenfolge der Events im letzten Zug um festzustellen, welches Team als Nächstes dran ist, ob ein Foul begangen wurde und ob ein Team gewonnen hat.
- Nach:
  - TURNEND, wenn das nächste Team and der Reihe ist
  - FOULHAPPENED, wenn ein Foul begangen wurde
  - BEFOREHIT, wenn das selbe Team nochmal dran ist
  - GAMEOVER, wenn ein Team gewonnen hat

### TURNEND
- Erreicht durch: Das Team wechselt
- Funktion: Wechselt das Team und benachrichtigt das Frontend
- Nach: BEFOREHIT, sobald das Team gewechselt wurde

### FOULHAPPENED
- Erreicht durch: Es wurde ein Team begangen
- Funktion: 
  - Wechselt das Team
  - Gibt dem neuen Team die Möglichkeit, die weiße Kugel einmal frei zu bewegen
- Nach: BEFOREHIT, sobald die Kugel einmal bewegt wurde


### GAMEOVER
- Erreicht durch: Eines der Teams hat gewonnen
- Funktin: 
  - Schicke das gewonnene Team an das Frontend
  - Setze das Spiel zurück
- Nach: NULL, sobald das Spiel zurückgesetzt wurde