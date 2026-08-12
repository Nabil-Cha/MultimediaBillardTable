# Types

- [Types](../../../src/Frontend/src/types/ITypes.ts)

The code defines a set of interfaces and enums that are used for creating a billiard game using **sockets**.

The **AppRoute** enum defines the different routes that the application can take, such as the default route and the route to the game.

The **SocketTopic** enum defines the different topics that can be used in socket communication, such as connecting, disconnecting, and sending billiard and event messages.

The **SocketBilliardMessageBallTeam** enum defines the different teams that a billiard ball can belong to, such as Half and Full.

The **ISocketBilliardMessageBall** interface defines the properties of a billiard ball that are sent through sockets, including its position, color, and team.

The **ISocketBilliardMessageCue** interface defines the properties of the billiard cue that are sent through sockets, including its properties and color and team.

The **ISocketBilliardMessageEvent** interface defines the properties of an event message sent through sockets, including its position, event type, and any associated data.

The **ISocketBilliardGameMessage** interface defines the properties of a game message sent through sockets, including the properties of the billiard balls and cue.

The **ISocketBilliardEventsMessage** interface defines the properties of an events message sent through sockets, including the properties of the events.