# Generelle Idee
Die Anwendung besteht aus 3 verschiedenen Programmen, die verschiedene Aufgaben übernehmen.

- Tracking
  - Empfängt die Videodaten der Kamera
  - Trackt Bälle und Events (zb Pocket Events)
  - Schickt Bälle direkt an das Frontend
  - Schickt Bälle und Events an das Processing

- Processing
  - Empfängt Bälle und Events vom Tracking
  - Empfängt Nutzereingaben vom Frontend
  - Setzt die Spielregeln / Logik um
  - Schickt entsprechende Events an das Frontend (zb Spielende, Score)

- Frontend
  - Empfängt Events vom Processing
  - Empfängt Bälle vom Tracking
  - Zeigt die entsprechenden Elemente an
  - Schickt Nutzereingaben an das Processing

<img src="../Images/Architektur.PNG" alt="Architektur" style="width:auto; height:auto;"/>  

[Das Diagramm online](https://lucid.app/lucidchart/7c6798c0-fcb5-4c0a-8781-29050c281f0b/edit?invitationId=inv_24b66535-db27-40fe-83fd-7e73e0cbbaf3)