Note: Dies ist eine Kope von derselben Datei in ..ProcessingJava/Docs
Bitte beide synchron halten

# Processing Programmstruktur

## [Main](../../../src/ProcessingJava/src/main/java/org/processing/Main.java)
Der Entry Point für die Applikation. Hier wird der Modus des Programmes festgelegt. Die Wahl des Modus erfolgt über
das Setzen von zwei Konstanten.

## [Modes](../../../src/ProcessingJava/src/main/java/org/processing/modes)
Es stehen für das Programm 3 Modi zur Verfügung. 
1. NormalGameMode startet ein ganz normales Spiel. Die Frames werden in jedem Frame von dem entsprechenden Socket abgefragt
und verarbeitet
2. FileWriteMode legt eine Datei mit einer Auszeichnung an. Die proto frames werden von dem normalen Socket abgefragt und
in einem File abgespeichert. Da sie vorher nicht deserialisiert werden, sind die in einem unlesbaren Format.
3. FileReadMode statt die Frames vom Socket zu lesen, werden hier die Daten aus der zuvor gespeicherten Datei genutzt.
Mit diesen kann ein Spiel simuliert werden, oder einfach Ausgaben getestet werden.

## [Classes](../../../src/ProcessingJava/src/main/java/org/processing/Classes)
Die Klassen die vom Processing selbst benutzt werden
- [Team](../../../src/ProcessingJava/src/main/java/org/processing/Classes/Team.java) repräsentiert ein spielendes Team.
Speichert Teamnamen, Farbe und verbleibende Bälle
- [TeamWrapper](../../../src/ProcessingJava/src/main/java/org/processing/Classes/TeamWrapper.java) verwaltet 2 Teams die aktuell gegeneinander spielen.
Speichert zb. wessen Zug es gerade ist und bietet Funktionen zum Zugriff auf die unterliegenden Team Objekte.
- [TurnHistory](../../../src/ProcessingJava/src/main/java/org/processing/Classes/TurnHistory.java) speichert für den aktuellen bzw letzten Zug die relevanten
Events in der richtigen Reihenfolge. Wird nach jedem Zug ausgelesen, um zb zu prüfen, ob ein Foul begangen wurde
- [Match](../../../src/ProcessingJava/src/main/java/org/processing/Classes/Match.java) verwaltet das Spiel an sich. Navigiert durch die Gamestates und 
zentralisiert die Kommunikation an das Frontend

## [Handlers](../../../src/ProcessingJava/src/main/java/org/processing/handlers)
Die verschiedenen Handler um die verschiedenen Gamestates zu behandeln. Sind in einem [anderen Markdown](GameStates.md) einzeln dokumeniert.
Alle Handler implementieren das [IStateHandler Interface](../../../src/ProcessingJava/src/main/java/org/processing/handlers/IStateHandler.java), um eine 
einheitliche Schnittstelle zu bieten.  
Die Handler sollten keine weiteren public Methoden implementieren!! Benötigte Objekte sollen im Konstruktor übergeben werden.