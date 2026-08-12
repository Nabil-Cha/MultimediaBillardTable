package org.frontendStartup;

import javafx.application.Application;
import javafx.collections.ObservableList;
import javafx.geometry.Pos;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.effect.DropShadow;
import javafx.scene.image.Image;
import javafx.scene.image.ImageView;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.stage.Stage;

import java.io.*;
import java.nio.file.Paths;

import org.frontendStartup.Stages.OptionsStage;
import org.frontendStartup.Stages.StartStage;
import org.frontendStartup.Stages.TutorialStage;

public class MainStartup extends Application {

    /**
     * Initializes and sets up the primary stage of the application.
     * Configures event handlers for buttons, sets up the main window of the UI as well as the option window,
     * and performs initial tasks like loading configurations or handling startup arguments.
     *
     * @param primaryStage The primary stage for this application, onto which the application scene can be set.
     *                     This stage is created by the platform.
     */

    /**
     * This class is only for exchanging the bool between the Main-stage and the Start-stage
     * (It is very bad code and everyone is welcomed to do it better)
     */
    public class booleanClass {
        public boolean firstStart;
        
    }
     
    @Override
    public void start(Stage primaryStage) {
        primaryStage.setTitle("StartUp Window");
        //Create layout and scene here, so we can use them in the button-actions
        VBox layout = new VBox(10); // 10 is the spacing between children
        Scene scene = new Scene(layout, 750, 500);

        Label startLabel = new Label("Multimedia Billiard Table");
        Button startButton = createButton("Start");

        booleanClass firstStart = new booleanClass();
        firstStart.firstStart = true;

        // Event handler for the 'Start' button
        startButton.setOnAction(e -> {
            primaryStage.setScene(StartStage.createConfigurationsWindow(scene, primaryStage, firstStart));
        });

        // Open new Option-Window on click
        Button optionsButton = createButton("Options");
        optionsButton.setOnAction(e -> {
            try {
                OptionsStage.open().show();
            } catch (Exception d) {
            }
        });

        Button tutorialButton = createButton("Tutorial");
        //the user is shown on the board how the game works
        tutorialButton.setOnAction(e -> {
            primaryStage.setScene(TutorialStage.open(scene, primaryStage));
        });

        Button exitButton = createButton("Exit");
        // Event handler for the 'Exit' button to close the application.
        exitButton.setOnAction(e -> {
            try {
                // Create a confirmation dialog for exiting the application.
                Button exitYESButton = createButton("Yes");
                exitYESButton.setStyle("-fx-background-radius: 0.5em; -fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");

                Button exitNOButton = createButton("No");
                exitNOButton.setStyle("-fx-background-radius: 0.5em;-fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");

                double preferredWidth = 100;
                exitYESButton.setPrefWidth(preferredWidth);
                exitNOButton.setPrefWidth(preferredWidth);

                Stage stage = new Stage();
                stage.setTitle("Exit Window");

                VBox layoutExit = new VBox(25);
                HBox ButtonLayout = new HBox(10);

                Label exitLabel = new Label("Do you want to quit? ");

                exitLabel.setStyle("-fx-font-family: 'Arial Black'; -fx-text-fill: white;-fx-font-size: 20; -fx-effect: dropshadow(three-pass-box, black, 1.5, 1, 0, 0);");

                layoutExit.setStyle("-fx-background-color: rgba(0,134,40,0.7);  ");
                ButtonLayout.getChildren().addAll( exitYESButton, exitNOButton);


                ButtonLayout.setAlignment(Pos.CENTER);
                layoutExit.getChildren().addAll(exitLabel, ButtonLayout);
                layoutExit.setAlignment(Pos.CENTER);

                // Create a scene and set it on the stage (width, height)
                Scene sceneExit = new Scene(layoutExit, 300, 150);

                stage.setScene(sceneExit);
                stage.show();

                // Actions for buttons yes/no:
                exitYESButton.setOnAction(a -> {
                    String killJavaFrontend = "taskkill /F /FI \"IMAGENAME eq java.exe\"";
                    String killCMDs = "taskkill /F /FI \"IMAGENAME eq cmd.exe\"";
                    String killPython = "taskkill /F /FI \"IMAGENAME eq python.exe\"";
                    try {
                        Runtime.getRuntime().exec(killJavaFrontend);
                        Runtime.getRuntime().exec(killCMDs);
                        Runtime.getRuntime().exec(killPython);
                        System.out.println("Python tracking process killed");
                    } catch (IOException ex) {
                        throw new RuntimeException(ex);
                    }
                });
                exitNOButton.setOnAction(a -> {
                    stage.close();
                });
            } catch (Exception d) {
                d.printStackTrace();
            }
        });

        // Create a layout container (VBox) and add the button to it
        layout.setAlignment(Pos.CENTER);
        VBox layoutplay = new VBox(10);
        VBox layoutoption = new VBox(10);

        startButton.setStyle("-fx-background-radius: 0.5em; -fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");
        optionsButton.setStyle("-fx-background-radius: 0.5em;-fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");
        tutorialButton.setStyle("-fx-background-radius: 0.5em;-fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");
        exitButton.setStyle("-fx-background-radius: 0.5em;-fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");

        double preferredWidth = 200;
        startButton.setPrefWidth(preferredWidth);
        optionsButton.setPrefWidth(preferredWidth);
        tutorialButton.setPrefWidth(preferredWidth);
        exitButton.setPrefWidth(preferredWidth);

        String currentWorkingDir = getCurrentWorkingDirectory();
        String logoImagePath = currentWorkingDir + "/src/ProcessingJava/src/main/java/org/frontendStartup/resources/Logo.png";
        String backgroundImagePath = currentWorkingDir + "/src/ProcessingJava/src/main/java/org/frontendStartup/resources/background_image.png";

        Image backgroundImage = new Image(String.valueOf(Paths.get(backgroundImagePath)));
        BackgroundImage background = new BackgroundImage(
                backgroundImage,
                BackgroundRepeat.NO_REPEAT,
                BackgroundRepeat.NO_REPEAT,
                BackgroundPosition.DEFAULT,
                BackgroundSize.DEFAULT
        );

        layout.setBackground(new Background(background));

        Image logoImage = new Image(String.valueOf(Paths.get(logoImagePath)));
        ImageView logoImageView = new ImageView(logoImage);

        HBox buttonlayout = new HBox(10);
        buttonlayout.setAlignment(Pos.CENTER);

        layoutplay.getChildren().addAll(startButton, tutorialButton);
        layoutoption.getChildren().addAll(optionsButton, exitButton);
        buttonlayout.getChildren().addAll(layoutplay, layoutoption);
        layout.getChildren().addAll(logoImageView, buttonlayout);

        primaryStage.setScene(scene);
        primaryStage.show();
    }

    /**
     * Creates a new window that leads you through the setting of the path to start.cmd
     * The path should be in the head of the repo (/multimediabillard-11/start.cmd)
     * The expected path to execute something in Java has to be absolute, therefore, we try to make it as flexible as possible
     * An incorrect path can be detected, however, in case of mis-input, it can be changed in Options
     */
    public void createNewPathConfig() {
        Button applyButton = new Button("Apply");
        Button cancelButton = new Button("Cancel");
        TextField newPathTextField = new TextField("Enter path here..");
        Stage newPathStage = new Stage();
        newPathStage.setTitle("Select Correct Path");

        VBox newPathLayout = new VBox(10);
        HBox newPathButtonLayout = new HBox(10);

        Label label1 = new Label("start.cmd could not be found. Please enter the path to start.cmd");
        Label label2 = new Label("(Example: C:/Users/Max/Documents/GitHub/multimediabillardtable-11/start.cmd");

        newPathButtonLayout.getChildren().addAll(applyButton, cancelButton);
        newPathLayout.getChildren().addAll(label1, label2, newPathTextField, newPathButtonLayout);
        Scene newPathScene = new Scene(newPathLayout, 450, 200);
        newPathStage.setScene(newPathScene);
        newPathStage.show();

        applyButton.setOnAction(e1 -> {
            // If you try to change the config without editing the TextField, you should receive a warning
            ObservableList<Node> children = newPathLayout.getChildren();
            Node lastNode = children.get(children.size() - 1);
            if (!(newPathTextField.getCharacters().toString().endsWith("start.cmd"))) {
                // Last Element of Path Config Scene is an HBox containing the bottom buttons
                if (lastNode instanceof HBox) {
                    Label errorL = new Label("Please enter a valid path!");
                    errorL.setTextFill(Color.RED);
                    newPathLayout.getChildren().add(errorL);
                    newPathScene.getRoot().requestLayout();
                } else if (lastNode instanceof Label last) {
                    last.setText("Please enter a VALID path!");
                    newPathScene.getRoot().requestLayout();
                } else {
                    throw new ClassCastException();
                }
            } else {
                String content = newPathTextField.getCharacters().toString();

                if (new File(content).exists() && (content.endsWith("multimediabillardtable-11\\start.cmd")) || (content.endsWith("multimediabillardtable-11/start.cmd"))) {
                    // Write the specified path into the config at config/pathToStart.ini
                    try {
                        String frontendFolderPath = System.getProperty("user.dir") + "/src/ProcessingJava/src/main/java/org/frontendStartup";
                        String goalPath = "config/pathToStart.ini";
                        String filePath = String.valueOf(Paths.get(frontendFolderPath, goalPath).toRealPath());
                        File configFile = new File(filePath);
                        if (!configFile.exists()) {
                            configFile.createNewFile();
                        }
                        FileWriter writer = new FileWriter(filePath);
                        writer.write(content);
                        writer.flush();
                        writer.close();

                        System.out.println("File write successful");
                        newPathStage.close();
                    } catch (IOException e3) {
                        e3.printStackTrace();
                    }
                } else {
                    // Last Element of Path Config Scene is an HBox containing the bottom buttons
                    if (lastNode instanceof HBox) {
                        Label errorL = new Label(content + " could not be found.");
                        errorL.setTextFill(Color.RED);
                        newPathLayout.getChildren().add(errorL);
                        newPathScene.getRoot().requestLayout();
                    } else if (lastNode instanceof Label last) {
                        last.setText(content + " could not be found.");
                        newPathScene.getRoot().requestLayout();
                    } else {
                        throw new ClassCastException();
                    }
                    System.out.println(content + " does not exist");
                }
            }
        });
        cancelButton.setOnAction(e2 -> {
            newPathStage.close();
        });
    }

    /**
     * Gets the current working directory of the application.
     *
     * @return The current working directory of the application.
     */
    public String getCurrentWorkingDirectory() {
        String currentWorkingDir = System.getProperty("user.dir");

        if (!(currentWorkingDir.endsWith("multimediabillardtable-11"))) {
            System.err.println("Incorrect Working Directory");
            System.err.println("Please change the IDE configuration of your Working Directory to be \"<your-path-to-repo>/multimediabillardtable-11\"");
            System.err.println("If you are using IntelliJ, you can do this by going to Run -> Edit Configurations -> Working Directory");
            System.err.println("If you are using Eclipse, you can do this by going to Run -> Run Configurations -> Arguments -> Working Directory");
            System.err.println("If you are using NetBeans, you can do this by going to Run -> Set Project Configuration -> Customize -> Run -> Working Directory");
            System.err.println("If you are using VSCode, you can do this by going to Run -> Open Configurations -> Working Directory");
            System.err.println("If you are using any other IDE, please refer to the documentation of your IDE on how to change the Working Directory.");
        }
        return currentWorkingDir;
    }
    /**
     * Creates a button with a green background, dark border, white bold text and a drop shadow effect.
     * The button changes its color when the mouse enters or leaves the button.
     * @param text The text to display on the button.
     * @return The created JavaFX Button.
     */
    private Button createButton(String text) {
        Button button = new Button(text);

        // DropShadow-effect for each button
        DropShadow shadow = new DropShadow();
        button.setEffect(shadow);
        shadow.setColor(Color.TRANSPARENT);

        // Set event handlers for mouse entry and exit
        button.setOnMouseEntered(e -> {shadow.setColor(Color.BLACK);});
        button.setOnMouseExited(e -> {shadow.setColor(Color.TRANSPARENT);});
        return button;
    }

    public static void main(String[] args) {
        launch(args);
    }
}