/*
 Note: Technically this `module-info.java` file is not needed. However, without it you cannot directly
 launch the JavaFX application from within IntelliJ IDEA (maybe same as https://youtrack.jetbrains.com/issue/IDEA-232340),
 but would have to manually add `--add-modules` and `--module-path` JVM arguments. Or you would have
 to start from command line (`./mvnw clean javafx:run`).

 Therefore, for now add this `module-info.java` file which seems to solve that, and does not have
 any negative side effects (yet).
 */

module ProcessingJava {
    requires netty.socketio;
    requires com.google.gson;
    requires com.google.protobuf;
    // Allow ProtoBuf to use reflection on the generated classes
    opens org.trackingAPI.proto to com.google.protobuf;

    requires javafx.controls;
    requires org.json;
    requires java.desktop;
    // Export package to be accessible by JavaFX
    exports org.frontend;
    exports org.frontendStartup;
}
