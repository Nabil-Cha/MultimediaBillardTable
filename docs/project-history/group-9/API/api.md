# Interfaces and Communication

## Reasoning
Previously the project had been split into two separate programs. "Tracking" to manage the Video stream and extract relevant Data and "Project" to implement the game logic and display the values.
Unfortunately there was no clearly defined way in which these two programs would communicate. Before starting the program, a complicated Shell Script would have to be run,
building the applicable files in a simulated project and copying the compiled files into the Unity Project.
Then the CSharp native serialize() and deserialize() functions would be called to convert the data into a string and back to an object. Copying class definitions through scripts between projects seemed
unnecessarily complicated and unsafe while it also severely impacted the project modularity and expandibility. Doing it that way would force any future components or programs to use CSharp since natively 
serialized CSharp Objects obviously can't easily be parsed into Java or C++ ones.  

Our plan to further split up the "Project" Program into separate "Processing" and "Frontend" programs, written in different languages further created a need to standardize the information that would be
passed between all 3 programs. 

## Goal
The Goal therefore was to find a way to generally define Interfaces in a way that was independent on a specific programming language. These interfaces should define what kind of data would be sent between
the programs and how it would be structured. Ideally there would be preexistig libraries to automatically generate corresponding source code in the most popular languages. That way, should a future group
decide they wanted to send more or less data, they would only have to change the Interface defintion, generate the new sources, and insert them into their project. Should they want to replace any of the 3
programs with a different one, written in another language, they could just generate the code in that language and keep receiving the same data as before.

## The interfaces
Currently, there are 4 places, where data is sent between programs and therefore an interface is needed. Those are:

#### Tracking -> Processing
The position and event information of each frame need to be sent from the tracking program to the processing program so the game logic can be processed there.

#### Tracking -> Frontend
The ball positions are continually sent directly to the frontend to minimize delay

#### Processing -> Frontend
After processing the game logic, if needed, the processing program needs to notify the frontend of any relevant events that have happened, so they can display them in the user interface

#### Frontend -> Processing
Since the User Interaction is managed by the Frontend, events like starting a game need to be communicated to processing.

## Requirements
Obviously, when sending the data of each frame from tracking to processing, performance is the most relevant goal. We wont as little delay as possible throughout the whole process, so when choosing
protocols and serialization methods, speed will be our main criteria. At the same time, things like security or reliability are not as relevant to us at this point. The complete application
will run locally on a single device, so we have no fear of any malicious attacks. Since we are only sending between different ports on localhost, we do not expect any packages to be lost either.

## Chosen Techstack

### Protobuf
We decided to use googles data serializing protocoll Protobuf for sending the tracking data of each frame to the processing application. Protobuff is an incredibly fast way of serializing and 
deserializing object while remaining independent of any specific programming language. It is on average 2.7 times faster than JSON for serializing and almost 5 times as fast when
deserializing. [Source](https://mnwa.medium.com/what-the-hell-is-protobuf-4aff084c5db4) It provides very advanced compressing algorithms in the background to vastly lower the amount of data being transmitted, further improving performance. Protobuf Interfaces are
defined through .proto files, and from there compiled into most relevant programming languages.

### JSON
Since the data being sent back and forth between Processing and Frontend is much less and will probably be subject to frequent change whenever new features are added, we decided to use JSON for this. 
This will allow us to easily change the interface whenever needed. There are libraries for serializing and deserializing Objects to and from JSON for any major programming language. e.g.: [Jackson](https://github.com/FasterXML/jackson) for Java
And even writing manual serializers would not be a problem since JSON syntax is very simple and the data is transmitted in plain text.

### UDP
For our Network Protocol we decided to use UDP. It provides many advantages to TCP in our case and its disadvantages will not be relevant in our case. Using UDP lets us start, run and test applications
completely independent of each other. We can fully run the processing application, including sending out packages to the frontend, without having to start up a frontend process to receive said data.
UPD is also undeniably faster than tcp when running it locally. Many of the features tcp provides, like acknowledgments or flow/congestion control are simply irrelevant in our case. 

### WebSockets / Socket-IO
Since we are using a Web Application for our frontend this Semester, we had to add a way to send and receive Data between a Java Programm and a Web Application. 
Pure UDP sockets are unfortunately not an option for this. As a result we added an option in our Processing Programm to send and receive Data over Websockets.
The Processing Application will start up a SocketIO server, that the Frontend will connect to. Communications in both ways will be done through this server. 
This also provides the possibility of attaching multiple Frontend Clients to the Processing and show the live game on each of them. 

For the sake of simplicity we are using Socket-IO on top of Websockets which makes it much easier to establish and manage connections.

# Using the Interfaces
The interface definitions can be found [here](../../../src/API)

- [tracking_processing.proto](../../../src/API/tracking_processing.proto) defines the protobuf interface between tracking and processing
- [processing_frontend.json](../../../src/API/processing_fontend.json) provides an example of the JSON structs sent from processing to the frontend
- [processing_frontend.json](../../../src/API/processing_fontend.json) **is also used for tracking->frontend communication**
- [frontend_processing.json](../../../src/API/frontend_processing.json) provides an example of the JSON structs sent from the frontend to processing

Actual Java implementations of the interfaces along with implementations of the corresponding UDP servers can be found [here](../../../src/API_testing/src/main/java/org)
Each of the subpackages in this package implements classes and enums to abstract the underlying interface. The programmer will only have to work with those classes 
while calling the corresponding functions in the UDP Server / Client. The serialization and deserialization will be done internally in the server / client classes and should be
of no concern to the programmer. Each of the packages also includes a main class, providing an example and further documentation on how to use that specific interface.

- [Main Class Tracking->Processing](../../../src/API_testing/src/main/java/org/trackingAPI/Main.java)
- [Main Class Processing->Frontend](../../../src/API_testing/src/main/java/org/processingFrontendAPI/Main.java)
- [Main Class Tracking->Frontend](../../../src/API_testing/src/main/java/org/processingFrontendAPI/Main.java)
- [Main Class Frontend->Processing](../../../src/API_testing/src/main/java/org/frontendProcessingAPI/Main.java)
- 
## Websocket testing
The Websocket Connection can be tested through [this link](https://www.piesocket.com/socketio-tester?v=2)
Insert he correct url (http://localhost:8003) and click "connect" while the webserver is open (aka. the programm is running).
You should now see the incoming messages along with their topics.

You can also send out messages towards the server from here. Eg.
- Topic: frontendEvent
- Message: { "optionalData":[ "Hello", "There"],"event":"GAMESTART" }

The messages should be received by the processing programm and printed in the console.

# Changing the Interfaces
**Please** make sure, to always keep an up-to-Date, working version of each interface in the [API_testing](../../../src/API_testing) Project. I know this is more work,
but it is vital, for the Interfaces to fulfill their purpose of keeping the application Flexible, Extendable and Reusable

## Proto Interface
Editing the proto Interface is quite complex and should only be done if needed.

1. Edit the .proto file
2. Compile the .proto file to the desired languages. Check out the official [Documentation](https://developers.google.com/protocol-buffers/docs/javatutorial) for Details.
3. Save the current versions of the generated file in the corresponding directory [here](../../../src/API).
4. Replace the generated file in [API_testing](../../../src/API_testing/src/main/java/org/trackingAPI/proto) with the new version.
5. Update the edited Classes in the [Classes Package](../../../src/API_testing/src/main/java/org/trackingAPI/Classes). Specifically update the class variables and the
constructor and transformToProto() method.
6. Either make the same changes in your actual program, or copy the updated files, if you havent made changes to your own version yet like adding fuctions etc

## JSON Interface
1. Directly edit the Classes in the Classes Package in the [API_Testing Project](../../../src/API_testing). You do NOT have to change the underlying serialization.
2. Create an example JSON output, using the corresponding main method.
3. Paste that example output to the json file in [API](../../../src/API) and describe the changes you have made at the top of the file
4. Update the Classes / Structs whereever else you have used the JSON.

# Constants
## Ports
- Processing is using port **8002** to receive the frames from tracking over Protobuf/UDP
- Frontend is using port **8003** to receive the events from processing over Websockets/JSON
- Frontend is using port **8005** to receive the events from tracking over Websockets/JSON
- Processing is using port **8004** to receive the events from frontend over Websockets/JSON

## Socket-IO topics
- Communication to the Frontend is done with the topic `billard`
- Communication from the Frontend is done with the topic `frontendEvent`

