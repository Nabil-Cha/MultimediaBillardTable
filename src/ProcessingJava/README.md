# Processing Java

Java project which processes the Protobuf messages from the tracking project, handles the game logic and displays the
frontend.

## Building & tests

Requirements:

- JDK 17, for example from <https://adoptium.net/temurin/releases/?version=17>
- `JAVA_HOME` environment variable must point to JDK installation directory

To build the project run:

```sh
./mvnw clean verify
```

## Usage

(Also requires at least Java 17)

```sh
./mvnw clean javafx:run
```

This can be run independently of the building instructions above; it will recompile the code.
