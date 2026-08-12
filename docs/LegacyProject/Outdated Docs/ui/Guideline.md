# GuidlineOverlay.cs | Zielhilfslinie

  
Im Folgenden wir erläutert wie die Zielhilfslinie berechnet wird. Die Zielhilfsline ist die gelbe Linie (siehe Bild).

![guideline Beispiel](../resources/images/guideline/guidelineExample.png)

Pfad: Assets/Scripts/Logic/GuidlineOverlay.cs

**Achtung!**: die Kugeln folgen nicht der Hilfslinie, da ein BUG im Spiel ist. Der cueball rollt nicht in die Richtung, in die sie eigentlich rollen sollte. Dadurch wird die Hilfslinie ebenfalls falsch, weil diese davon ausgeht, dass der cueball der weißen Linie genau folgt. Den Bug kann man sehr gut beobachten, wenn man nur sehr leicht schlägt. Die Kugel driftet nach links oder rechts und rollen nicht genau geradeaus. Am echten Tisch sollte das natürlich nicht vorkommen, vorrausgesetzt der Spieler trifft die Kugel genau mittig und der Tisch ist eben.



## `LogicUpdate`:
- diese Methode wird für jeden Frame aufgerufen
- je nachdem ob der Simulationsmodus oder Trackingmodus aktiviert ist, werden als Parameter die Koordinaten der Kugeln übergeben
- der cue Richtungsvektor muss hier noch ergänzt werden (momentan stammt dieser immer aus der Simulation/dem Unityspiel)

momentaner cue Richtungsvektor:
```
Vector3 direction = shotPoint.transform.forward;
Vector2 cueVector2d = (cueBallPosition + new Vector2(direction.x, direction.z) * lineLength); 
```
- die direction wird über Unity transform.forward berechnet -> [Unity Transform Forward](https://docs.unity3d.com/ScriptReference/Transform-forward.html)
- da wir nur einen 2D Vektor brauchen, verwenden wir nur die x und z Koordinaten (x und z bilden die 2d Ebene nicht x und y!)
- cueVector2d = Startposition (cueBallPosition) + Richtungsvektor * Länge
- **Achtung**!: die Länge muss hier eine große Zahl sein -> 10.000.000.000F (wieso das so ist haben wir nicht verstanden)
  - wenn die Zahl aber nur beispielsweise 5000F ist dann zeigt die weiße Linie nicht mehr in die richtige Richtung und ist wie abgeknickt
- die _cueBallPathLine ist die weiße Linie -> die Linie die der cueball eben nimmt

### Berechnung der Guidline
#### Manueller Raycast
- als erstes muss manuell ein "RaycastHit" berechnet werden -> wir haben aus dem Tracking vom echten Tisch nur Koordinaten der Kugeln gegeben (vorher wurde das über Unity berechnet)
![Abstand Punkt-Gerade](../resources/images/guideline/abstandPunktGerade.png)
- im Bild: cueball ist blau, objectball ist lila
- um jetzt zu berechnen ob der cueball in einem Moment einen objectball trifft, reicht es den kürzesten Abstand zw. einem Punkt und einer Gerade zu berechnen
  - die Gerade ist die weiße Linie, der cueball Pfad
  - der Punkt sind die Koordinaten des objectballs
-  das Lotfußpunktverfahren kann angewendet werden
![Lotfußpunktverfahren](../resources/images/guideline/lotfusspunktverfahren.png)
- durch das Lotfußpunktverfahren erhält man den Abstand zw. dem objectball Mittelpunkt und dem dichtesten Punkt an dem objectball vorbei, wenn der cueball rollt
- wenn dieser Abstand < cueballRadius + objectballRadius => HIT!
- diese Berechnung muss man für jede Kugel außer dem cueball selber durchführen
- wichtig ist hierbei noch, das natürlich nur die Kugel die auch als erstes getroffen wird, erkannt wird -> Kugel mit der kleinsten Distanz zum cueball
- wenn wir die Distanz zum cueball berücksichtigen, kann es vorkommen, dass wir Kugeln als Hit erkennen, die hinter dem cue liegen, also entgegen der cueVektor Richtung
  - mit `checkIfPointIsInCueVectorDirection(...)` schauen wir, ob die Kugel auch in Richtug des Vektors liegt und nicht hinter dem cue

#### Berechnung objectball Pfad nach Anspielen durch cueball
![ghostball objectball Dreieck](../resources/images/guideline/objectballPfadWinkelDreieck.png)
- im Bild: blaue Kugel -> ghostball, lila Kugel -> objectball
- Punkt C haben wir gegeben durch das Lotfußpunktverfahren (kürzester Abstand Punkt-Gerade)
- Seite b haben wir ebenfalls aus der Berechnung davor (ist der Abstand)
- Punkt A sind die objectball Koordinaten
- Seite c ist 2 * Radius oder Radius Objectball + Radius cueball wenn die Kugeln unterschiedlich groß sind...
- wir haben ein rechtwinkeliges Dreieck
  - Lotfußpunkteverfahren -> Punkt C ist orthogonal zum objectball (Punkt A)
- nun kann über die Phytagoras Seite a berechent werden:
![Berechnung Seite a](../resources/images/guideline/phytagorasARechnung.png)
- jetzt wissen wir, dass wir von Punkt C die Länge von Seite a in Richtung B gehen müssen
- Unity bietet hierzu eine Methode an: `Vector2.MoveTowards`
  - diese Methode liefert einen Punkt, der von einem Punkt um die angegebene Distanz, in Richtung eines anderen Punktes liegt
- `Vector2 pointB = Vector2.MoveTowards(cueBallPosition, pointC, Vector2.Distance(cueBallPosition, pointC) - a);`
- die Blau Linie war der cueball Pfad -> wir haben noch die cueBallPosition als einen Punkt
- mit MoveTowards gehen wir von dem cueball in Richtung Punkt C, um die Distanz von Cueball nach (Punkt C - Seite a) = Punkt B
- jetzt muss wir aus Punkt B und Punkt A nur noch einen Vektor aufgestellen, damit wir den Richtungvektor in den der objectball, wenn der cueball in diesem Moment trifft, rollen würde, kennen

## `NearestPointOnLine(Vector2 origin, Vector2 direction, Vector2 point)`:
- Methode die einen Punkt auf einer Gerade berechnet, der den kürzesten Abstand zu einem anderen Punkt hat -> lotfußpunktverfahren
- returned wird der Punkt auf der Geraden
## `CheckGhostballHit(...)`
- prüft ob sich zwei Kugeln treffen
- berechnet den Abstand der zwei Kugeln
- wenn Abstand <= radius1 + radius2 => HIT!

## `checkIfPointIsInCueVectorDirection(...)`:
- prüft ob die eine Kugel in Richtug des cueVektors liegt
- vergleicht dazu die Vorzeichen der Vektoren
  - Vektor aus einem Punkt mit cueball wird aufgestellt und die Vorzeichen mit dem cueVektor verglichen
## `Init`:
- die Linien werden beim DynamicUIController angemeldet
- der cueball und der objectball Radius wird gesetzt -> der scale Faktor der gesetzt ist muss berücksichtig werden -> siehe Unity Doku
  - **Achtung!**: diese Werte stammen momentan noch aus dem Spiel und müssen wir den echten Tisch gehardcoded werden, da das Gameobject "whiteball" logischerweise nicht vorhanden ist!



**Doku erstellt im SS22**






