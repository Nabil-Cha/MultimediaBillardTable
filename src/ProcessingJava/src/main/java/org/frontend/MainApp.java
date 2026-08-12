package org.frontend;

import javafx.animation.FadeTransition;
import javafx.animation.ScaleTransition;
import javafx.animation.TranslateTransition;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.geometry.Point2D;
import javafx.geometry.Point3D;
import javafx.geometry.Pos;
import javafx.geometry.Rectangle2D;
import javafx.scene.Group;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.scene.paint.Paint;
import javafx.scene.shape.Circle;
import javafx.scene.shape.Line;
import javafx.scene.shape.Polygon;
import javafx.scene.shape.StrokeType;
import javafx.scene.text.Font;
import javafx.scene.text.FontWeight;
import javafx.scene.text.Text;
import javafx.scene.text.TextAlignment;
import javafx.scene.transform.Rotate;
import javafx.stage.Screen;
import javafx.stage.Stage;
import javafx.util.Duration;

import org.json.JSONObject;
import org.processing.Classes.Player;
import org.processing.EnumManager.EnumGameState;
import org.trackingAPI.proto.TrackingProcessingApi;

import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.IOException;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.time.temporal.TemporalAccessor;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.TimeUnit;

import org.processing.GameLogic.GameLogic;

public class MainApp extends Application {
    private Group root;
    private static double width;
    private static double height;


    private Group setUp; // Declare the setup group as an instance variable
    private static Group playerOnTurn; // Contains the text-boxes of the player who is on turn

    public String player1;
    public String player2;

    public VBox joinedTop = new VBox();
    public VBox joinedBottom = new VBox();

    public static HBox scoreTop = new HBox();
    public static HBox scoreBottom = new HBox();

    public static HBox playerTop = new HBox(20);
    public static HBox playerBottom = new HBox(20);

    private static Line line = new Line();
    private static Text text = new Text();//Textfeld for all notifications for the players

    /**
     * @param position
     *      Position of the pocket on the screen
     * @param animationGroup
     *      Group containing all elements used for animating a pocket event
     */
    private record PocketData(Point2D position, Group animationGroup) {
    }

    private static PocketData pocket0; // Pocket 0 - bottom left corner of the board
    private static PocketData pocket1; // Pocket 1 - bottom middle of the board
    private static PocketData pocket2; // Pocket 2 - bottom right corner of the board
    private static PocketData pocket3; // Pocket 3 - top left corner of the board
    private static PocketData pocket4; // Pocket 4 - top middle of the board
    private static PocketData pocket5; // Pocket 5 - top right corner of the board

    /** Group containing all balls on the billiard table */
    private Group ballGroup;

    boolean startGameLogic = true;

    @Override
    public void start(Stage primaryStage) throws Exception {

        // Check screens, if two screens display on 2nd
        // This is for displaying it on the billiard table
        var screens = Screen.getScreens();
        Screen screen;
        if (screens.size() < 2) {
            screen = screens.get(0);
        } else {
            screen = screens.get(1);
        }
        // Get the screen dimensions
        Rectangle2D screenBounds = screen.getVisualBounds();
        width = screenBounds.getWidth();
        height = screenBounds.getHeight();

        // Move window to the screen
        primaryStage.setX(screenBounds.getMinX());
        primaryStage.setY(screenBounds.getMinY());

        // Set up dimensions based on screen size
        double quarterWidth = width / 4;
        double fieldCenter = height / 2;

        // Create a group for the balls
        root = new Group();

        // Create the pocket data with their screen coordinates
        pocket0 = createPocketData(new Point2D(width, 0));
        pocket1 = createPocketData(new Point2D(width / 2, 0));
        pocket2 = createPocketData(new Point2D(0, 0));
        pocket3 = createPocketData(new Point2D(width, height));
        pocket4 = createPocketData(new Point2D(width / 2, height));
        pocket5 = createPocketData(new Point2D(0, height));

        // Create a group for the triangle outline and the white ball
        setUp = new Group();

        // Create white ball
        Circle whiteBall = createBall(width - quarterWidth, fieldCenter, 10, Color.WHITE);
        setUp.getChildren().add(whiteBall);

        // Create the triangle outline
        double triangleSize = height / 4; // Adjust the size of the triangle as needed
        double triangleX = quarterWidth - triangleSize / 2;
        double triangleY = fieldCenter - triangleSize / 2;

        Polygon triangle = new Polygon();
        triangle.getPoints().addAll(
                triangleX, triangleY,
                triangleX + triangleSize, triangleY + triangleSize / 2,
                triangleX, triangleY + triangleSize);
        triangle.setStroke(Color.WHITE);
        triangle.setStrokeWidth(2);
        triangle.setFill(Color.TRANSPARENT);
        setUp.getChildren().add(triangle);

        //line for foul

        line.setStrokeWidth(4);
        line.setStroke(Color.WHITE);
        line.setVisible(false);
        line.setStartX(0.75 * width);
        line.setStartY(0);
        line.setEndX(0.75 * width);
        line.setEndY(height);
        root.getChildren().add(line);


        // Create black ball
        Circle blackBall = createBall(width - (width - quarterWidth), fieldCenter, 10, Color.BLACK);
        setUp.getChildren().add(blackBall);


         // Create a group for the text
        Group textGroup = new Group();

        String currentDir = System.getProperty("user.dir"); // ...\multimediabillardtable-11\src\ProcessingJava
        String rootPath = Paths.get(currentDir, "..", "..").toAbsolutePath().normalize().toString(); // ...\multimediabillardtable-11

        //Create the path to the teamnames
        String filePath = rootPath + "/teams.json";

        // Read file as a String
        String content = new String(Files.readAllBytes(Paths.get(filePath)));

        // Parse String to a JSONObject
        JSONObject json = new JSONObject(content);
        String team1 = json.getString("Team1");
        player1 = team1;
        String team2 = json.getString("Team2");
        player2 = team2;

        // Create the text nodes on top and bottom with the teamnames
        //Join name and score

        joinedTop.getChildren().addAll(playerTop, scoreTop);
        joinedBottom.getChildren().addAll(playerBottom, scoreBottom);

        //Generate one Text for each team on top of the screen and set the style
        Text playerOneTextTop = new Text(team1);
        Text playerTwoTextTop = new Text(team2);
        playerOneTextTop.setFont(Font.font("Verdana", FontWeight.BLACK, 50));
        playerOneTextTop.setFill(Color.WHITE);
        playerOneTextTop.setTextAlignment(TextAlignment.CENTER);
        playerTwoTextTop.setFont(Font.font("Verdana", FontWeight.BLACK, 50));
        playerTwoTextTop.setFill(Color.WHITE);
        playerTwoTextTop.setTextAlignment(TextAlignment.CENTER);

        //Generate one Text for each team on bottom of the screen and set the style
        Text playerOneTextBottom = new Text(team1);
        Text playerTwoTextBottom = new Text(team2);
        playerOneTextBottom.setFont(Font.font("Verdana", FontWeight.BOLD, 50));
        playerOneTextBottom.setFill(Color.WHITE);
        playerOneTextBottom.setTextAlignment(TextAlignment.CENTER);
        playerTwoTextBottom.setFont(Font.font("Verdana", FontWeight.BOLD, 50));
        playerTwoTextBottom.setFill(Color.WHITE);
        playerTwoTextBottom.setTextAlignment(TextAlignment.CENTER);

        playerTop.getChildren().addAll(playerOneTextTop, playerTwoTextTop);
        playerBottom.getChildren().addAll(playerOneTextBottom, playerTwoTextBottom);

        playerTop.setPadding(new javafx.geometry.Insets(0,0,15,0));

        playerBottom.setPadding(new javafx.geometry.Insets(0,0,15,0));

        // create score Texts and add to scoreHbox

        Text scorePlayerOneTop = new Text("-");
        scorePlayerOneTop.setFont(Font.font("Verdana", FontWeight.BOLD, 50));
        scorePlayerOneTop.setFill(Color.WHITE);
        scorePlayerOneTop.setTextAlignment(TextAlignment.CENTER);
        Text scoreDoppelpunktTop = new Text(":");
        scoreDoppelpunktTop.setFont(Font.font("Verdana", FontWeight.BOLD, 50));
        scoreDoppelpunktTop.setFill(Color.WHITE);
        scoreDoppelpunktTop.setTextAlignment(TextAlignment.CENTER);
        Text scorePlayerTwoTop = new Text("-");
        scorePlayerTwoTop.setFont(Font.font("Verdana", FontWeight.BOLD, 50));
        scorePlayerTwoTop.setFill(Color.WHITE);
        scorePlayerTwoTop.setTextAlignment(TextAlignment.CENTER);

        Text scorePlayerOneBottom = new Text("-");
        scorePlayerOneBottom.setFont(Font.font("Verdana", FontWeight.BOLD, 50));
        scorePlayerOneBottom.setFill(Color.WHITE);
        scorePlayerOneBottom.setTextAlignment(TextAlignment.CENTER);
        Text scoreDoppelpunktBottom = new Text(":");
        scoreDoppelpunktBottom.setFont(Font.font("Verdana", FontWeight.BOLD, 50));
        scoreDoppelpunktBottom.setFill(Color.WHITE);
        scoreDoppelpunktBottom.setTextAlignment(TextAlignment.CENTER);
        Text scorePlayerTwoBottom = new Text("-");
        scorePlayerTwoBottom.setFont(Font.font("Verdana", FontWeight.BOLD, 50));
        scorePlayerTwoBottom.setFill(Color.WHITE);
        scorePlayerTwoBottom.setTextAlignment(TextAlignment.CENTER);

        scoreTop.getChildren().addAll(scorePlayerOneTop, scoreDoppelpunktTop, scorePlayerTwoTop);
        scoreBottom.getChildren().addAll(scorePlayerOneBottom, scoreDoppelpunktBottom, scorePlayerTwoBottom);


        scoreTop.setAlignment(Pos.CENTER);
        scoreBottom.setAlignment(Pos.CENTER);

        //Set the positions of top and bottom text to the same
        double topTextX = (width - joinedTop.getLayoutBounds().getWidth()) / 2;
        double topTextY = 150;
        joinedTop.setLayoutX(topTextX);
        joinedTop.setLayoutY(topTextY);
        joinedBottom.setLayoutX(topTextX);
        joinedBottom.setLayoutY(height - 150);
        
        //Rotate the bottom text 180 degree around the center of the screen
        Rotate bottomRotate = new Rotate();
        bottomRotate.setAngle(180);
        bottomRotate.setPivotX(joinedBottom.getBoundsInLocal().getWidth() / 2); // Set to the center of the text
        bottomRotate.setPivotY(joinedBottom.getBoundsInLocal().getHeight() / 2); // Set to the center of the text
        joinedBottom.getTransforms().add(bottomRotate);

        playerOnTurn = new Group();
        playerOnTurn.getChildren().addAll(joinedTop, joinedBottom);

        // Create the text node
       /* + team1 + " begins.\n" + team2 + " is next.");*/
        text.setText("Welcome to our Billiard game.\nPlease place the balls inside the rack and the white ball over the white ball template.\nOnce ready to start, press 'V' on the keyboard.\n");
        text.setFont(Font.font("Arial", 35));
        text.setFill(Color.WHITE);
        text.setTextAlignment(TextAlignment.CENTER);

        // Position the text in the middle of the screen
        double textX = (width - text.getLayoutBounds().getWidth()) / 2;
        double textY = fieldCenter + 130;
        text.setLayoutX(textX);
        text.setLayoutY(textY);

        // Add the text to the text group
        textGroup.getChildren().add(text);

        // add text group to the root
        root.getChildren().add(textGroup);

        // Add the setup group to the root group
        root.getChildren().addAll(setUp, playerOnTurn);

        // Group used to store all balls received from Python tracking
        ballGroup = new Group();
        root.getChildren().add(ballGroup);

        // Create a Scene with the specified dimensions
        Scene scene = new Scene(root, width, height);

        // Set the background color of the scene
        Paint backgroundColor = Color.rgb(44, 130, 87);
        scene.setFill(backgroundColor);

        // Register key press event handler
        scene.setOnKeyPressed(event -> {
            if (event.getCode() == KeyCode.V) {
                toggleVisibility(); // Toggle the visibility of the triangle and whiteball by pressing 'v' on
                                    // keyboard
                startGameLogic = true;
                text.setText("");
                playerWon();
            }
        });

        // Set the stage properties
        primaryStage.setTitle("Billiard Table");
        primaryStage.setScene(scene);
        primaryStage.setFullScreen(true);

        // Show the stage
        primaryStage.show();

        // set frontend player names in GameLogic
        GameLogic.getInstance().setPlayerNames(player1, player2);

        Thread protobufHandlerThread = new Thread(() -> {
            try (DatagramSocket socket = new DatagramSocket(8002)) {
                byte[] receiveBuffer = new byte[3000];

                while (true) {
                    DatagramPacket receivePacket = new DatagramPacket(receiveBuffer, 0, receiveBuffer.length);
                    socket.receive(receivePacket);

                    int receivedLength = receivePacket.getLength();
                    // The provided buffer must be large enough, otherwise data is silently discarded
                    // So if received data fills buffer completely, assume it might have discarded data
                    // If this ever happens, adjust the code to use a larger buffer size
                    if (receivedLength == receiveBuffer.length) {
                        throw new IOException("Received too large packet");
                    }
                    byte[] data = Arrays.copyOfRange(receivePacket.getData(), 0, receivePacket.getLength());
                    TrackingProcessingApi.Frame frame = TrackingProcessingApi.Frame.parseFrom(data);

                    // On UI thread handle new data
                    // Game Logic starts here;
                    if(GameLogic.getInstance().getGameState() != EnumGameState.GAMEOVER) {
                        Platform.runLater(() -> handleProtobufData(frame.getBallsList(), frame.getPocketEventsList()));
                        if(startGameLogic) {
                            Platform.runLater(() -> GameLogic.getInstance().handleGameLogic(frame.getBallsList(), frame.getPocketEventsList()));
                        }
                    } else {
                        GameLogic.getInstance().askForRematch();
                    }
                }
            } catch (Throwable t) {
                // Print stack trace and exit
                // Do this instead of rethrowing because this is a separate thread and would otherwise
                // not terminate the application
                t.printStackTrace();
                System.exit(1);
            }
        }, "Protobuf handler thread");
        // Set as daemon to not prevent application exit
        protobufHandlerThread.setDaemon(true);
        protobufHandlerThread.start();
    }

    private PocketData createPocketData(Point2D position) {
        Group animationGroup = new Group();
        root.getChildren().add(animationGroup);
        return new PocketData(position, animationGroup);
    }

    private void handleProtobufData(List<TrackingProcessingApi.Ball> balls, List<TrackingProcessingApi.PocketEvent> pocketEvents) {
        // Clear all ball positions from previous message
        ballGroup.getChildren().clear();

        Color pocket_event_color;

        for (var ball : balls) {
            double x = width * ball.getX();
            double y = height * ball.getY();

            // Map Protobuf ball color to JavaFX drawing color
            var color = switch (ball.getBallColor()) {
                case BLACK -> Color.BLACK;
                case WHITE -> Color.WHITE;
                case BLUE -> Color.BLUE;
                case YELLOW -> Color.YELLOW;
                case UNKNOWN -> Color.RED;
                case UNRECOGNIZED -> throw new IllegalArgumentException("Received UNRECOGNIZED ball color");
            };

            var ballCircle = createBall(x, y, 15, color);
            ballGroup.getChildren().add(ballCircle);
        }

        for (var pocketEvent : pocketEvents) {
            var pocketData = switch (pocketEvent.getPocket()) {
                case TOP_RIGHT -> pocket0;
                case TOP_MID -> pocket1;
                case TOP_LEFT -> pocket2;
                case BOTTOM_RIGHT -> pocket3;
                case BOTTOM_MID -> pocket4;
                case BOTTOM_LEFT -> pocket5;
                case UNRECOGNIZED -> throw new IllegalArgumentException("Received UNRECOGNIZED pocket");
            };

            pocket_event_color = switch (pocketEvent.getBallColor()) {
                case BLACK -> Color.BLACK;
                case WHITE -> Color.WHITE;
                case BLUE -> Color.BLUE;
                case YELLOW -> Color.YELLOW;
                case UNKNOWN -> Color.RED;
                case UNRECOGNIZED -> throw new IllegalArgumentException("Received UNRECOGNIZED ball color");
            };

            var animationGroup = pocketData.animationGroup();
            // Clear elements of previous animation, if any
            animationGroup.getChildren().clear();

            createStarBurst(pocketData.position(), pocket_event_color, animationGroup);
        }
    }

    private static void createStarBurst(Point2D startPoint, Color PocketEventColor, Group animationGroup) {
        int numStars = 40;
        double starRadius = 10.0;

        for (int i = 0; i < numStars; i++) {
            Circle star = new Circle(starRadius);
            star.setStrokeType(StrokeType.OUTSIDE);
            star.setStroke(Color.WHITE);
            star.setStrokeWidth(0.5);

            double angle = 2.0 * Math.PI * i / numStars;
            double startX = startPoint.getX();
            double startY = startPoint.getY();
            double endX = startX + Math.cos(angle) * 200;
            double endY = startY + Math.sin(angle) * 200;

            Color color = Color.hsb(1.0, 1.0, 1.0);
            if(PocketEventColor == Color.YELLOW){
                color = Color.hsb(64, 1.0, 1.0);
            } else if(PocketEventColor == Color.BLUE){
                color = Color.hsb(240, 1.0, 1.0);
            }else if(PocketEventColor == Color.WHITE){
                color = Color.hsb(1.0, 0.0, 1.0);
            } else if(PocketEventColor == Color.BLACK){
                color = Color.hsb(0.67, 1.0, 0.0);
            } else if(PocketEventColor == Color.RED){
                double hue = (360.0 * i / numStars) % 360.0; // Calculate hue value based on position
                color = Color.hsb(hue, 1.0, 1.0); // Create color using hue value
            }

            star.setFill(color);

            ScaleTransition scaleTransition = new ScaleTransition(Duration.seconds(1.0), star);
            scaleTransition.setFromX(0.5);
            scaleTransition.setFromY(0.5);
            scaleTransition.setToX(1.5);
            scaleTransition.setToY(1.5);

            TranslateTransition translateTransition = new TranslateTransition(Duration.seconds(1.0), star);
            translateTransition.setFromX(startX);
            translateTransition.setFromY(startY);
            translateTransition.setToX(endX);
            translateTransition.setToY(endY);

            FadeTransition fadeTransition = new FadeTransition(Duration.seconds(2), star);
            fadeTransition.setFromValue(1.0);
            fadeTransition.setToValue(0.0);

            animationGroup.getChildren().add(star);

            scaleTransition.play();
            translateTransition.play();
            fadeTransition.play();
        }
    }

    //Creates starbursts in every pocket
    public static void playerWon(){
        createStarBurst(pocket0.position, Color.RED, pocket0.animationGroup);
        createStarBurst(pocket1.position, Color.RED, pocket1.animationGroup);
        createStarBurst(pocket2.position, Color.RED, pocket2.animationGroup);
        createStarBurst(pocket5.position, Color.RED, pocket5.animationGroup);
        createStarBurst(pocket4.position, Color.RED, pocket4.animationGroup);
        createStarBurst(pocket3.position, Color.RED, pocket3.animationGroup);
    }

    private Circle createBall(double centerX, double centerY, double radius, Color color) {
        Circle ball = new Circle(centerX, centerY, radius);
        ball.setFill(color);
        return ball;
    }
    public static void toggleWhiteLineVisibility(boolean status){
        line.setVisible(status);
    }

    public static void changeText(String t){
        text.setText(t);
        text.setVisible(true);
    }

    private void toggleVisibility() {
        setUp.setVisible(!setUp.isVisible()); // Toggle the visibility of the setup group
    }

    // Run this function, when the next player is on turn (only placeholder now)
    // also change team colour?
    // player1Turn = true -> player1/team1's turn

    /**
     * setTeamOnTurn changes the color of the team on turn to the color of the team that scored. It also sets the opposite color to the other team.
     * This function should be executed in the handleGameLogic function of GameLogic.
     *
     * @param player1Turn A boolean that indicates if it is player1's turn
     * @param color The color of the team that scored
     */
    public static void setTeamOnTurn(Boolean player1Turn, String color) {
        //TODO: First turn is not parsed through this function
        //      However, the second turn does
        String blue = "blue";
        String yellow = "yellow";

        /*
        String blueStyle = "-fx-underline: false; -fx-text-stroke: white; -fx-text-stroke-width: 10; -fx-text-fill: " + blue;
        String yellowStyle = "-fx-underline: false; -fx-text-stroke: white; -fx-text-stroke-width: 10; -fx-text-fill: " + yellow;

        String blueUnderlinedStyle = "-fx-underline: true; -fx-text-stroke: white; -fx-text-stroke-width: 10; -fx-text-fill: " + blue;
        String yellowUnderlinedStyle = "-fx-underline: true; -fx-text-stroke: white; -fx-text-stroke-width: 10; -fx-text-fill: " + yellow;

        String whiteStyle = "-fx-underline: false; -fx-text-stroke: black; -fx-text-stroke-width: 10; -fx-text-fill: white";
        String whiteUnderlineStyle = "-fx-underline: true; -fx-text-stroke: black; -fx-text-stroke-width: 10; -fx-text-fill: white";
*/

        String blueStyle = "-fx-underline: false; -fx-stroke: white; -fx-stroke-width: 1; -fx-fill: " + blue;
        String yellowStyle = "-fx-underline: false; -fx-stroke: white; -fx-stroke-width: 1; -fx-fill: " + yellow;

        String blueUnderlinedStyle = "-fx-underline: true; -fx-stroke: white; -fx-stroke-width: 1; -fx-fill: " + blue;
        String yellowUnderlinedStyle = "-fx-underline: true; -fx-stroke: white; -fx-stroke-width: 1; -fx-fill: " + yellow;

        String whiteStyle = "-fx-underline: false; -fx-stroke: black; -fx-stroke-width: 1; -fx-fill: white";
        String whiteUnderlineStyle = "-fx-underline: true; -fx-stroke: black; -fx-stroke-width: 1; -fx-fill: white";

        if(player1Turn) {
            if(color.toLowerCase().equals(blue)) {
                playerTop.getChildren().get(0).setStyle(blueUnderlinedStyle);
                playerTop.getChildren().get(1).setStyle(yellowStyle);

                playerBottom.getChildren().get(0).setStyle(blueUnderlinedStyle);
                playerBottom.getChildren().get(1).setStyle(yellowStyle);

                //System.out.println("Case 1: Team A scored blue and changed to blue");
            } else if (color.toLowerCase().equals(yellow)) {
                playerTop.getChildren().get(0).setStyle(yellowUnderlinedStyle);

                playerTop.getChildren().get(1).setStyle(blueStyle);

                playerBottom.getChildren().get(0).setStyle(yellowUnderlinedStyle);
                playerBottom.getChildren().get(1).setStyle(blueStyle);

                //System.out.println("Case 2: Team A scored yellow and changed to yellow");
            } else if (color.toLowerCase().equals("unknown")) {
                playerTop.getChildren().get(0).setStyle(whiteUnderlineStyle);
                playerTop.getChildren().get(1).setStyle(whiteStyle);

                playerBottom.getChildren().get(0).setStyle(whiteUnderlineStyle);
                playerBottom.getChildren().get(1).setStyle(whiteStyle);

                //System.out.println("Case 3: Team A has not scored yet and is white");
            }
            /*else {
                System.out.println("Color " + color.toLowerCase() + " did not match " + blue + ", " + yellow + " or white.");
            }*/
        } else {
            if(color.toLowerCase().equals(yellow)) {
                playerTop.getChildren().get(1).setStyle(blueUnderlinedStyle);

                playerTop.getChildren().get(0).setStyle(yellowStyle);

                playerBottom.getChildren().get(1).setStyle(blueUnderlinedStyle);
                playerBottom.getChildren().get(0).setStyle(yellowStyle);

                //System.out.println("Case 4: Team B scored blue and changed to blue");
            } else if (color.toLowerCase().equals(blue)) {
                playerTop.getChildren().get(1).setStyle(yellowUnderlinedStyle);

                playerTop.getChildren().get(0).setStyle(blueStyle);

                playerBottom.getChildren().get(1).setStyle(yellowUnderlinedStyle);
                playerBottom.getChildren().get(0).setStyle(blueStyle);

                //System.out.println("Case 5: Team B scored yellow and changed to yellow");
            } else if (!color.toLowerCase().equals("blue") || !color.toLowerCase().equals("yellow")) {
                playerTop.getChildren().get(1).setStyle(whiteUnderlineStyle);
                playerTop.getChildren().get(0).setStyle(whiteStyle);

                playerBottom.getChildren().get(1).setStyle(whiteUnderlineStyle);
                playerBottom.getChildren().get(0).setStyle(whiteStyle);

                //System.out.println("Case 6: Team B has not scored yet and is white");
            } /*else {
                System.out.println("Color " + color.toLowerCase() + " did not match " + blue + " or " + yellow);
            } */
        }

    }

    /**
     * setScoreOnTurn overwrites the score TextField with the text input as the params score1 and score2.
     *
     * @param score1 The remaining balls of Team 1
     * @param score2 The remaining balls of Team 2
     */
    public static void setScoreOnTurn(int score1, int score2) {
        ((Text) scoreTop.getChildren().get(0)).setText(String.valueOf(score1));
        ((Text) scoreBottom.getChildren().get(0)).setText(String.valueOf(score1));

        ((Text) scoreTop.getChildren().get(2)).setText(String.valueOf(score2));
        ((Text) scoreBottom.getChildren().get(2)).setText(String.valueOf(score2));

    }

    public static void main(String[] args) {
        launch(args);
    }
}
