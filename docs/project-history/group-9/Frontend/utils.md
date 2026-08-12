# Utils

- [Utils](../../../src/Frontend/src/utils/utils.ts)

The code is defining several utility functions related to formatting data for use in a billiard game.

The **translatePosition function** takes in a position object and billiard dimensions, and it returns a new position object where the x and y values have been scaled by the dimensions' width and height, respectively.

The **translateTeam function** takes in a SocketBilliardMessageBallTeam enumeration value, and it returns the corresponding BilliardBallType enumeration value.

The **formatSocketGameMessage function** takes in a ISocketBilliardGameMessage object and billiard dimensions, and it returns an object that contains a balls property that is an array of IBilliardBall objects, and a cue property that is an IBilliardCue or null. Each ball object is created by mapping through the original message's balls array, translating the position and team and adding the color property.

The **formatSocketEventsMessage function** takes in a ISocketBilliardEventsMessage object and billiard dimensions, and it returns an object that contains a events property that is an array of IBilliardEvent objects. Each event object is created by mapping through the original message's events array, translating the position and adding the type property by casting the event property as BilliardEvent.