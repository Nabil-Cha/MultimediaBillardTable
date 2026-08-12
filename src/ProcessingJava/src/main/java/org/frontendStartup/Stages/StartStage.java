package org.frontendStartup.Stages;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Paths;

import javafx.geometry.Insets;
import javafx.scene.control.TextField;
import javafx.scene.effect.DropShadow;
import javafx.scene.image.Image;
import javafx.scene.layout.Background;
import javafx.scene.layout.BackgroundImage;
import javafx.scene.layout.BackgroundPosition;
import javafx.scene.layout.BackgroundRepeat;
import javafx.scene.layout.BackgroundSize;
import javafx.scene.layout.Border;
import javafx.scene.layout.BorderPane;
import javafx.scene.layout.BorderStroke;
import javafx.scene.layout.BorderStrokeStyle;
import javafx.scene.layout.BorderWidths;
import javafx.scene.layout.CornerRadii;
import javafx.scene.layout.HBox;
import javafx.scene.paint.Color;

import org.frontendStartup.MainStartup;
import org.frontendStartup.MainStartup.booleanClass;
import org.json.JSONObject;

import javafx.geometry.Pos;
import javafx.scene.Scene;
import javafx.scene.control.Button;
import javafx.scene.control.ComboBox;
import javafx.scene.control.Label;
import javafx.scene.layout.VBox;
import javafx.stage.FileChooser;
import javafx.stage.Stage;

import org.processing.GameLogic.GameLogic;
public class StartStage {
    private static String startFilePath;
    private static booleanClass firstStart;
    
    public static Scene createConfigurationsWindow(Scene mainScene, Stage mainStage, booleanClass _firstStart){
        firstStart = _firstStart;
        System.out.print(firstStart);
    /**
     * Creates the configuration window, in which you can select a configuration to start the program from.
     *
     */
        //Create new Stage on top to use it as parent
        Stage stage = new Stage();
        // Create a new scene to select the configuration
        VBox layoutstart = new VBox();
        VBox overalllayout = new VBox();
        overalllayout.setSpacing(30);
        overalllayout.setAlignment(Pos.CENTER);
        layoutstart.setAlignment(Pos.CENTER);
        layoutstart.setSpacing(10);
        //Create background
        String currentWorkingDir = getCurrentWorkingDirectory();
        String backgroundImagePath = currentWorkingDir + "/src/ProcessingJava/src/main/java/org/frontendStartup/resources/background_image.png";

        Image backgroundImage = new Image(String.valueOf(Paths.get(backgroundImagePath))); // Pfad zum Bild anpassen
        // Erstellen Sie ein Background-Objekt mit dem geladenen Bild
        BackgroundImage background = new BackgroundImage(
            backgroundImage,
            BackgroundRepeat.NO_REPEAT,
            BackgroundRepeat.NO_REPEAT,
            BackgroundPosition.DEFAULT,
            BackgroundSize.DEFAULT
        );
        // Set the background of the layout
        overalllayout.setBackground(new Background(background));
        Label lb = new Label("Select Configuration:");
        lb.setStyle("-fx-font-family: 'Arial Black'; -fx-text-fill:#193803;-fx-font-size: 15;");


        // Create a button for every configuration
        File configurationsFolder = new File("src/ProcessingJava/src/main/java/org/frontendStartup/configurations");
        File[] configurations = configurationsFolder.listFiles();

        assert configurations != null;

        //Generate Combobox (Drop-Down) with all files in configuration-folder
        ComboBox<String> configurationsComboBox = new ComboBox<String>();
        for (int i = 0; i < configurations.length; i++){
            File configuration = configurations[i];
            String configurationName = configuration.getName().replace(".json", "");
            configurationsComboBox.getItems().add(configurationName);
        }
       // create Teamnamefields
        TextField teamName1 = new TextField();
        teamName1.setPromptText("Team1");
        TextField teamName2 = new TextField();
        teamName2.setPromptText("Team2");
// create start button
        Button start = createButton("Start");
        start.setOnAction(e -> {
            if (firstStart.firstStart){
                firstStart.firstStart = false;
                //Finde choosen file (if getting index of combobox is possible, replace for-loop)
                for (File choosenConfig : configurations) {
                    if (choosenConfig.getName().replace(".json", "").equals(configurationsComboBox.getValue())) {
                        // Create a new start.cmd file with the selected configuration
                        startFilePath = createStartFileWithConfiguration(choosenConfig);
                        // Start the process
                        buildProcess(startFilePath, getCurrentWorkingDirectory());
                        break ;
                    }
                }
            }
        });

        Button home = createButton("Home");
        home.setOnAction(e -> {
            mainStage.setScene(mainScene);
        });

        Button exit = createButton("Exit");
        exit.setOnAction(e -> {
            try {
                // Create a confirmation dialog for exiting the application.

                Button exitYESButton = createButton("Yes");
                exitYESButton.setStyle("-fx-background-radius: 0.5em; -fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");

                Button exitNOButton = createButton("No");
                exitNOButton.setStyle("-fx-background-radius: 0.5em;-fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 17;-fx-border-color: #193803; -fx-border-radius: 0.5em");

                double preferredWidth = 100;
                exitYESButton.setPrefWidth(preferredWidth);
                exitNOButton.setPrefWidth(preferredWidth);

                Stage exitstage = new Stage();
                exitstage.setTitle("Exit Window");

                VBox layoutExit = new VBox(25); // spacing between children
                HBox ButtonLayout = new HBox(10);

                Label exitLabel = new Label("Do you want to quit? ");
                exitLabel.setStyle("-fx-font-family: 'Arial Black'; -fx-text-fill: white;-fx-font-size: 21; -fx-effect: dropshadow(three-pass-box, black, 1.5, 1, 0, 0);");
                layoutExit.setStyle("-fx-background-color: rgba(0,134,40,0.7)  ");
                ButtonLayout.getChildren().addAll( exitYESButton, exitNOButton);
                ButtonLayout.setAlignment(Pos.CENTER);
                layoutExit.getChildren().addAll( exitLabel,ButtonLayout);
                layoutExit.setAlignment(Pos.CENTER);

                // Create a scene and set it on the stage
                Scene sceneExit = new Scene(layoutExit, 300, 150); // Set the width and height


                stage.setScene(sceneExit);
                stage.show();

                //actions for buttons yes/no:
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

        Button openFileChooser = createButton("Open Explorer");
        openFileChooser.setOnAction(e -> {
            // Create a new start.cmd file with the selected configuration
            String startFilePath = createStartFileWithConfiguration(createFileChooser().showOpenDialog(stage));
            // Start the process
            buildProcess(startFilePath, getCurrentWorkingDirectory());
        });
        Button apply = createButton("Apply");
        apply.setOnAction(e -> {
                //reed teamnames:
            String Team1 = teamName1.getText().isEmpty() ? "TeamA" : teamName1.getText();
            String Team2 = teamName2.getText().isEmpty() ? "TeamB" : teamName2.getText();
            saveTeamsInJson(Team1, Team2);
        });


        HBox layoutTextfeld = new HBox(10, teamName1,teamName2,apply);
        HBox layoutConfigfeld = new HBox(10,lb,openFileChooser,configurationsComboBox);
        double newWidth = 120;
        home.setPrefWidth(newWidth);
        exit.setPrefWidth(newWidth);
        HBox layoutbackandExit = new HBox(20, home, exit);

        layoutbackandExit.setAlignment(Pos.CENTER);
        layoutTextfeld.setAlignment(Pos.CENTER);
        BorderPane borderPane = new BorderPane( layoutTextfeld);
        borderPane.setStyle("-fx-border-color: rgba(56,96,56,0.65); -fx-border-width: 2px;");
        BorderPane borderForConfig = new BorderPane( layoutConfigfeld);
        borderForConfig.setStyle("-fx-border-color: rgba(56,96,56,0.59); -fx-border-width: 2px;");

        // TODO: Debug Rematch button should be removed in the final version
        Button rematch = createButton("Rematch");
        rematch.setOnAction(e -> {
            rematch();
        });


        start.setStyle("-fx-background-radius: 0.5em; -fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 18;-fx-border-color: #144d00;-fx-border-width: 2px; -fx-border-radius: 0.5em; ");
        layoutConfigfeld.setPadding(new Insets(20));
        layoutTextfeld.setPadding(new Insets(20));
        layoutstart.getChildren().addAll(start, layoutbackandExit);
        overalllayout.setAlignment(Pos.CENTER);
        overalllayout.setPadding(new Insets(60));
        overalllayout.getChildren().addAll(borderPane, borderForConfig, layoutstart, rematch);
        // Window stays the same as the MainStartup
        //stage.setTitle("Configurations");
        return new Scene(overalllayout, 750, 500);
    }

    /**
     * Creates/overwrites "teams.json" in the project root with two team names.
     * Existing content is replaced; if no file exists, a new one is created.
     */
    private static void saveTeamsInJson(String Team1, String Team2) {
        JSONObject obj = new JSONObject();

        obj.put("Team1", Team1);
        obj.put("Team2", Team2);

        String rootPath = System.getProperty("user.dir");
        String filePath = rootPath + "/teams.json";

        try {
            File file = new File(filePath);

            // Checks, whether the file already exists
            if (file.exists()) {
                System.out.println("The File already exists.");
            } else {
                System.out.println("Create a new file.");
                file.createNewFile();
            }

            try (FileWriter fileWriter = new FileWriter(file)) {
                fileWriter.write(obj.toString(4));
                fileWriter.flush();
            }
        } catch (IOException e) {
            e.printStackTrace();
        }
    }


        /**
         * Creates a new start.cmd file with the given configuration.
         * The configuration is a JSON file that contains the arguments to start the python script with.
         * The JSON file is located at "<your-path-to-repo>/multimediabillardtable-11/src/ProcessingJava/src/main/java/org/frontendStartup/config/arguments.json".
         * In the future, the configurations are saved in "<your-path-to-repo>/multimediabillardtable-11/src/ProcessingJava/src/main/java/org/frontendStartup/configurations".
         * @param configuration The configuration file to read the arguments from.
         * @return The file path to the created start.cmd file.
         */
    private static String createStartFileWithConfiguration(File configuration) {
        String filePath = null;
        try {

            String frontendFolderPath = getCurrentWorkingDirectory();
            String goalPath = "start_" + configuration.getName().replace(".json","") + ".cmd";
            System.out.println(goalPath);

            filePath = String.valueOf(Paths.get(frontendFolderPath, goalPath));

            if (new File(filePath).exists()) {
                System.out.println("Start file already exists, overwriting");
            } else {
                System.out.println("Creating start file");
                new File(filePath).createNewFile();
            }

            FileWriter writer = new FileWriter(filePath);

            StringBuilder startPython = new StringBuilder("start \"Python tracking\" cd src/tracking_2022_python ^&^& venv\\Scripts\\activate ^&^& python main.py");
            String startFrontend = "start \"Java processing & front-end\" cd src/ProcessingJava ^&^& mvnw clean javafx:run";

            File argumentsFile = new File(String.valueOf(configuration.toPath()));
            System.out.println("Reading arguments from file: " + argumentsFile.getAbsolutePath());

            JSONObject arguments = new JSONObject(new String(Files.readAllBytes(Paths.get(argumentsFile.getAbsolutePath()))));

            System.out.println(arguments);

            for (String argument : arguments.keySet()) {
                if (arguments.getBoolean(argument)) {
                    System.out.println("Adding argument: " + argument);
                    startPython.append(" ").append(translateArgumentsToCommandLine(argument));
                }
            }

            System.out.println(startPython);
            System.out.println(startFrontend);

            writer.write(startPython + "\n" + startFrontend);
            writer.flush(); // Flush the writer to write data immediately
            writer.close(); // Close the writer to release resources


        } catch (Exception e) {
            e.printStackTrace();
        }

        System.out.println("Start file created at: " + filePath);

        return filePath;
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
    private static FileChooser createFileChooser() {
        FileChooser fileChooser = new FileChooser();
        fileChooser.setTitle("Save Configuration");
        fileChooser.setInitialDirectory(new File(System.getProperty("user.dir") + "/src/ProcessingJava/src/main/java/org/frontendStartup/configurations/"));
        fileChooser.getExtensionFilters().add(new FileChooser.ExtensionFilter("JSON Files", "*.json"));
        return fileChooser;
    }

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
        button.setStyle("-fx-background-radius: 0.3em; -fx-background-color: #00752c; -fx-text-fill: white; -fx-font-family: 'Arial Black'; -fx-font-size: 15;-fx-border-color: #023b20; -fx-border-radius: 0.3em");
        double preferredWidth = 200;
        button.setPrefWidth(preferredWidth);

        // Setze Event Handler für Maus eintritt und austritt
        button.setOnMouseEntered(e -> {
            shadow.setColor(Color.BLACK); // Hier kannst du die Farbe nach deinen Wünschen anpassen
        });

        button.setOnMouseExited(e -> {
            shadow.setColor(Color.TRANSPARENT); // Hier kannst du die Farbe nach deinen Wünschen anpassen
        });

        return button;
    }

        /**
     * Creates a ProcessBuilder to start the start.cmd, which is needed to start the backend and frontend simultaneously.
     * Both parameters need to be Strings. If incorrect, an exception is thrown.
     *
     * @param filePath The file path to "<your-path-to-repo>/multimediabillardtable-11/start.cmd" as a String.
     * @param workingDirectory Should be the directory called 'multimediabillardtable-11' as a String, can be found by using 'System.getProperty("user.dir")'.
     *                         If workingDirectory is not 'multimediabillardtable-11', please change the IDE configuration of your Working Directory to be "<your-path-to-repo>/multimediabillardtable-11".
     */
    public static void buildProcess (String filePath, String workingDirectory) {
        ProcessBuilder procBuild = new ProcessBuilder(filePath);
        procBuild.directory(new File(workingDirectory));
        try {
            Process proc = procBuild.start();
        } catch (IOException e) {
            throw new RuntimeException(e);
        }
    }

    /**
     * Translates the argument names to the command line arguments.
     * Necessary to start the python script with the correct arguments.
     * @param argument The argument name to translate.
     * @return The translated argument name.
     */
    public static String translateArgumentsToCommandLine(String argument) {
        return switch (argument) {
            case "ARG_DEBUG" -> "--debug";
            case "ARG_PRINT_TIMING_VALUES" -> "--print-timing-values";
            case "ARG_CALIBRATE_CROPPING" -> "--calibrate-cropping";
            case "ARG_CALIBRATE_BALL_TRACKING" -> "--calibrate-ball-tracking";
            case "ARG_CALIBRATE_BALL_TYPE" -> "--calibrate-ball-type";
            case "ARG_NO_BALL_TRACKING" -> "--no-ball-tracking";
            case "ARG_IGNORE_DEPTH_DATA" -> "--ignore-depth-data";
            case "ARG_NO_POCKET_TRACKING" -> "--no-pocket-tracking";
            case "ARG_SHOW_FRONTEND" -> "--show-frontend";
            default -> {
                if (argument.startsWith("ARG_RECORD")) {
                    String fileNameAndLen = argument.substring(11);
                    yield "--record \"" + fileNameAndLen + "\"";
                } else if (argument.startsWith("ARG_REPLAY")) {
                    String fileNameAndLen = argument.substring(11);
                    System.out.println("fileNameAndLen: " + fileNameAndLen);
                    yield "--replay \"" + fileNameAndLen + "\"";
                } else {
                    System.err.println("Unknown argument: " + argument);
                    yield "";
                }
            }
        };

    }

    /**
     * Creates a pop-up window to ask for a rematch.
     * This method is called by GameLogic.java when the game is finished.
     */
    public static void rematch() {
        // Create a pop-up window to ask for a rematch
        Stage stage = new Stage();
        VBox layout = new VBox();
        layout.setAlignment(Pos.CENTER);
        layout.setSpacing(10);

        // Set the background to a dark green
        layout.setStyle("-fx-background-color: #193803;");



        // Create a label to ask for a rematch
        Label label = new Label("Do you want to play again?");
        label.setStyle("-fx-font-family: 'Arial Black'; -fx-text-fill:white;-fx-font-size: 15;");
        layout.getChildren().add(label);

        // Create a sub label to ask for a rematch
        Label sublabel = new Label("This will keep the team names and the configuration.");
        sublabel.setStyle("-fx-font-family: 'Arial Light'; -fx-text-fill:white;-fx-font-size: 12;");
        layout.getChildren().add(sublabel);


        // Create a button to start a new game
        Button newGame = createButton("Rematch");
        newGame.setOnAction(e -> {
            // Start a new game
            org.processing.GameLogic.GameLogic.getInstance().askForRematch();
            // Close the pop-up window
            stage.close();
        });

        // Create a button to close the pop up window
        Button close = createButton("Close");
        close.setOnAction(e -> {
            // Kill the old game
            String killJavaFrontend = "taskkill /F /FI \"IMAGENAME eq java.exe\"";
            String killCMDs = "taskkill /F /FI \"IMAGENAME eq cmd.exe\"";
            String killPython = "taskkill /F /FI \"IMAGENAME eq python.exe\"";
            try {
                //Runtime.getRuntime().exec(killJavaFrontend);
                Runtime.getRuntime().exec(killCMDs);
                Runtime.getRuntime().exec(killPython);
            } catch (IOException ex) {
                throw new RuntimeException(ex);
            }
            // Close the pop-up window
            stage.close();
        });

        layout.getChildren().addAll(newGame, close);


        Scene scene = new Scene(layout, 300, 200);
        stage.setScene(scene);
        stage.show();


    }
}


