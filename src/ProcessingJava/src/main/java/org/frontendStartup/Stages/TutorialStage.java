package org.frontendStartup.Stages;

import java.io.FileReader;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.Objects;


import javafx.geometry.Insets;
import javafx.scene.control.Label;
import javafx.scene.control.TextArea;
import javafx.scene.effect.DropShadow;
import javafx.scene.layout.*;
import javafx.scene.paint.Color;
import javafx.scene.paint.Paint;
import javafx.scene.text.Text;
import org.json.JSONArray;
import org.json.JSONObject;

import javafx.geometry.Pos;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.TextField;
import javafx.scene.image.Image;
import javafx.stage.Stage;

public class TutorialStage {
    private static int menuWidth = 750;
    private static int menuHeight = 500;

    static int currentManualText = 0;

    /**
     * Opens the tutorial stage and displays the tutorial with style and graphics.
     *
     * @param primaryScene The scene of the main window
     * @param primaryStage The stage of the main window
     */
    public static Scene open(Scene primaryScene, Stage primaryStage){
        Button nextButton = createButton("Next");
        Button previousButton = createButton("Previous");
        nextButton.setStyle("-fx-background-radius: 0.5em; -fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");
        previousButton.setStyle("-fx-background-radius: 0.5em; -fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");
        double preferredWidth = 120;
        VBox vertLayout = new VBox();
        nextButton.setPrefWidth(preferredWidth);
        previousButton.setPrefWidth(preferredWidth);

        //Back to main-window
        Button homeButton = createButton("Home");
        homeButton.setStyle("-fx-background-radius: 0.5em; -fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");

        Text manualText = new Text("Test");
        manualText.setText(manualTexts[currentManualText]);
        manualText.setStyle(" -fx-text-fill:#193803; -fx-font-family: 'Arial Light'; -fx-font-size: 18");
        StackPane manualTextStackPane = new StackPane();
        manualTextStackPane.getChildren().add(manualText);
        manualText.setWrappingWidth(menuWidth - 300);
        Text tutorialName = new Text("Current Tutorial Name");
        tutorialName.setText(manualTitles[currentManualText]);
        tutorialName.setStyle("-fx-text-fill:#193803; -fx-font-family: 'Arial Light'; -fx-font-size: 28; -fx-underline: true;");
        StackPane tutorialNameStackPane = new StackPane();
        tutorialNameStackPane.getChildren().addAll(tutorialName);

        manualTextStackPane.setPrefHeight((double) menuHeight / 2);
        manualTextStackPane.setMaxWidth(menuWidth - 100);
        vertLayout.setAlignment(Pos.CENTER);
        vertLayout.setSpacing(10);

        HBox buttonLayout = new HBox(20);
        buttonLayout.getChildren().addAll(previousButton, nextButton);
        buttonLayout.setAlignment(Pos.CENTER);
        vertLayout.getChildren().addAll(tutorialNameStackPane, manualTextStackPane, buttonLayout, homeButton);
        //Graphic...
        String currentWorkingDir = getCurrentWorkingDirectory();
        String backgroundImagePath = currentWorkingDir + "/src/ProcessingJava/src/main/java/org/frontendStartup/resources/";
        Image backgroundImage = new Image(String.valueOf(Paths.get(backgroundImagePath + "background_Image.png"))); // Pfad zum Bild anpassen
        // Erstellen Sie ein Background-Objekt mit dem geladenen Bild
        BackgroundImage background = new BackgroundImage(
                backgroundImage,
                BackgroundRepeat.NO_REPEAT,
                BackgroundRepeat.NO_REPEAT,
                BackgroundPosition.DEFAULT,
                BackgroundSize.DEFAULT
        );

        nextButton.setOnAction(e -> {
            if (currentManualText < manualTexts.length - 1){
                currentManualText ++;

            }
            //Dont show the button if the end of the tutorial is reached
            if (currentManualText == manualTexts.length - 1){
                nextButton.setVisible(false);

            }
            manualText.setText(manualTexts[currentManualText]);
            tutorialName.setText(manualTitles[currentManualText]);
            vertLayout.setBackground(new Background(new BackgroundImage( new Image(String.valueOf(Paths.get(currentWorkingDir + "/src/ProcessingJava/src/main/java/org/frontendStartup/resources/" + manualPictures[currentManualText]))),
                BackgroundRepeat.NO_REPEAT,
                BackgroundRepeat.NO_REPEAT,
                BackgroundPosition.DEFAULT,
                BackgroundSize.DEFAULT
            )));
            previousButton.setVisible(true);
        });

        homeButton.setOnAction(e -> {
            primaryStage.setScene(primaryScene);
            currentManualText = 0;
        });
        previousButton.setOnAction(e -> {
            if (currentManualText > 0){
                currentManualText --;
            }
            //Dont show the button on the first tutorial-index
            if (currentManualText == 0){
                previousButton.setVisible(false);
            }
            manualText.setText(manualTexts[currentManualText]);
            tutorialName.setText(manualTitles[currentManualText]);
            manualText.setText(manualTexts[currentManualText]);
            tutorialName.setText(manualTitles[currentManualText]);
            vertLayout.setBackground(new Background(new BackgroundImage( new Image(String.valueOf(Paths.get(currentWorkingDir + "/src/ProcessingJava/src/main/java/org/frontendStartup/resources/" + manualPictures[currentManualText]))),
                BackgroundRepeat.NO_REPEAT,
                BackgroundRepeat.NO_REPEAT,
                BackgroundPosition.DEFAULT,
                BackgroundSize.DEFAULT
            )));
            nextButton.setVisible(true);
        });

        vertLayout.setBackground(new Background(background));
        Scene scene = new Scene(vertLayout, menuWidth, menuHeight);
        previousButton.setVisible(false);
        return scene;
    }
    /**
     * Gets the current working directory of the application.
     *
     * @return The current working directory of the application.
     */
    public static String getCurrentWorkingDirectory() {

        String currentWorkingDir = System.getProperty("user.dir");
        //System.out.println("Current Working Directory is: " + currentWorkingDir);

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
     * The texts displayed in the Text manualText
     */
    private static String[] manualTexts = new String[] {
        "Before you can start playing, you must place the white ball on the white dot. The other balls can be placed, as shown, on the other side in the triangle.",
        "",
        "The first player starts hitting the white ball with the billiard cue (the thin end). The goal is to hit the other balls so they fall into one of the holes (pockets)",
        "",
        "By recessing the first ball into a pocket, this player's assigned to the color of the ball. The other player's supposed to recess the balls of the other color.",
        "",
        "When one player hits the white ball with the billiard cue and can't manage to recess a ball of his/her color, the other player's next.",
        "",
        "When every ball of the same color is gone, this player must recess the black ball in the opposite pocket.",
        "",
        "",
        "If one player recesses the black ball before all of his/her color, the player lost. \nShould one player recess a ball not of his/her color the next player is on turn. \nIf any player recesses the white ball, the next player's on turn and he/she can place the white ball on the white line where he/she wants.",
    };
    /**
     * The titles displayed in the Text tutorialName
     */
    private static String[] manualTitles = new String[] {
            "Setting up the field",
            "Setting up the field",
            "Start playing",
            "Start playing",
            "Choosing the colors",
            "Choosing the colors",
            "Whose turn is it?",
            "Whose turn is it?",
            "No ball of your color left?",
            "No ball of your color left?",
            "No ball of your color left?",
            "Fouls",
    };
    /**
     * The file names of the pictures that are shown in the tutorial
     */
    private static String[] manualPictures = new String[] {
        "background_image.png",
        "table_rule1.png",
        "background_image.png",
        "table_rule2.png",
        "background_image.png",
        "table_rule3.gif",
        "background_image.png",
        "table_rule4.gif",
        "background_image.png",
        "table_rule5_1.gif",
        "table_rule5_2.gif",
        "background_image.png",
    };

  //  private static VBox vertLayout = new VBox();
    /**
     * Creates a button with a green background, dark border, white bold text and a drop shadow effect.
     * The button changes its color when the mouse enters or leaves the button.
     * @param text The text to display on the button.
     * @return The created JavaFX Button.
     */
    private static Button createButton(String text) {
        Button button = new Button(text);

        // Erstelle einen individuellen DropShadow-Effekt für jeden Button
        DropShadow shadow = new DropShadow();
        button.setEffect(shadow);
        shadow.setColor(Color.TRANSPARENT);

        // Setze Event Handler für Maus eintritt und austritt
        button.setOnMouseEntered(e -> {
            shadow.setColor(Color.BLACK); // Hier kannst du die Farbe nach deinen Wünschen anpassen
        });

        button.setOnMouseExited(e -> {
            shadow.setColor(Color.TRANSPARENT); // Hier kannst du die Farbe nach deinen Wünschen anpassen
        });

        return button;
    }
}
