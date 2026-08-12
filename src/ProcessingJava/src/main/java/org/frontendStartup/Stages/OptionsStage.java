package org.frontendStartup.Stages;
import java.io.File;
import java.io.FileWriter;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.HashMap;
import java.util.Map;
import java.util.Optional;
import java.util.TreeMap;
import javafx.scene.control.*;
import javafx.geometry.Insets;
import javafx.geometry.Pos;
import javafx.scene.Node;
import javafx.scene.Scene;
import javafx.scene.layout.GridPane;
import javafx.scene.layout.HBox;
import javafx.scene.layout.VBox;
import javafx.stage.FileChooser;
import javafx.stage.Stage;
import org.json.JSONObject;
import static org.frontendStartup.Stages.StartStage.getCurrentWorkingDirectory;
import static org.frontendStartup.Stages.StartStage.translateArgumentsToCommandLine;

public class OptionsStage {
    private static String Configuration_Name;
    private static String Configuration_Path;
    private static Map<String, Boolean> optionsState = new HashMap<>();
    private static final Map<String, String> argumentMapping = new HashMap<>();
    private static CheckBox recordCheckBox;
    private static CheckBox replayCheckBox;
    private static boolean useDefaultConfig = true;
    private static final Label configurationLabel = new Label();
    private static final TextField RecordFileName = new TextField();
    private static final Spinner<Integer> RecordLen = new Spinner<>();
    private static final TextField ReplayFileName = new TextField();
    private static final Spinner<Integer> ReplayFPS = new Spinner<>();

    /**
     * Reads and parses the options from a JSON file, returning a map of option states.
     * This function reads the JSON file specified by the 'arguments.json' path,
     * converts its content into a Map, and returns it.
     *
     * @return A Map with keys as option names and values as their boolean states.
     */
    private static Map<String, Boolean> readOptionsFromFile() {
        Map<String, Boolean> options = new HashMap<>();

        try {
            // Read file as a String
            String content = new String(Files.readAllBytes(Paths.get(Configuration_Path)));

            // Parse String to a JSONObject
            JSONObject json = new JSONObject(content);

            // Iterate over all keys of the JSONObject
            for (String key : json.keySet()) {
                options.put(key, json.getBoolean(key));
            }

        } catch (Exception e) {
            System.err.println("Error while reading options from file: " + e.getMessage());
            return null;
        }
        return options;
    }

    static {
        initializeSpinners();
    }

    /**
     * Initializes spinners of record and replay,
     * allows the values to be entered using the keyboard
     * If the value range is exceeded, the default value is used
     */
    private static void initializeSpinners() {
        // RecordLen Spinner
        SpinnerValueFactory<Integer> recordLenFactory = new SpinnerValueFactory.IntegerSpinnerValueFactory(1, 99, 20);
        RecordLen.setValueFactory(recordLenFactory);
        RecordLen.setEditable(true);
        RecordLen.focusedProperty().addListener((obs, wasFocused, isNowFocused) -> {
            if (!isNowFocused) {
                try {
                    Integer value = Integer.valueOf(RecordLen.getEditor().getText());
                    if(value < 1 || value > 99) {
                        throw new NumberFormatException("Value out of range");
                    }
                    RecordLen.getValueFactory().setValue(value);
                } catch (NumberFormatException e) {
                    RecordLen.getValueFactory().setValue(20); // Default value in case of incorrect entry
                }
            }
        });

        // ReplayFPS Spinner
        SpinnerValueFactory<Integer> replayFPSFactory = new SpinnerValueFactory.IntegerSpinnerValueFactory(1, 99, 20);
        ReplayFPS.setValueFactory(replayFPSFactory);
        ReplayFPS.setEditable(true);
        ReplayFPS.focusedProperty().addListener((obs, wasFocused, isNowFocused) -> {
            if (!isNowFocused) {
                try {
                    Integer value = Integer.valueOf(ReplayFPS.getEditor().getText());
                    if(value < 1 || value > 99) {
                        throw new NumberFormatException("Value out of range");
                    }
                    ReplayFPS.getValueFactory().setValue(value);
                } catch (NumberFormatException e) {
                    ReplayFPS.getValueFactory().setValue(20); // Default value in case of incorrect entry
                }
            }
        });
    }


    /**
     * Handles state changes of checkboxes.
     * Updates the option's state in a storage (Map) and synchronizes these changes with the JSON file.
     *
     * @param option     The name of the changed option (typically the text of the checkbox).
     * @param isSelected The new state of the option; true if selected (checked), false otherwise.
     */
    private static void handleOptionChange(String option, boolean isSelected, Map<String, Boolean> optionsState) {
        // Saving the state of the option (in a map)
        optionsState.put(option, isSelected);
    }

    /**
     * Shows an alert dialog window with an error message.
     *
     * @param title   The title of the dialog window.
     * @param message The message to be displayed.
     */
    private static void showAlert(String title, String message) {
        Alert alert = new Alert(Alert.AlertType.ERROR);
        alert.setTitle(title);
        alert.setHeaderText(null);
        alert.setContentText(message);
        alert.showAndWait();
    }

    /**
     * Saves the current state of options to a specified JSON file.
     *
     * @param optionsState Map containing options and their states.
     * @param filePath     Path to the file where options will be saved.
     */
    private static void saveOptionsToFile(Map<String, Boolean> optionsState, String filePath) {
        try {
            FileWriter fileWriter = new FileWriter(filePath);
            JSONObject json = new JSONObject(optionsState);
            fileWriter.write(json.toString(4));
            fileWriter.close();
        } catch (IOException e) {
            e.printStackTrace();
            showAlert("Error", "Could not write to the file.");
        }
    }

    /**
     * Updates the UI elements based on the current options' states.
     *
     * @param optionsGroup Container for UI elements.
     * @param optionsState Map of option names and their boolean states.
     */
    private static void updateOptionsUI(VBox optionsGroup, Map<String, Boolean> optionsState) {
        updateRecordAndReplayFromOptionsState();

        // Iterate through UI elements and set their states based on options
        optionsGroup.getChildren().forEach(node -> {
            if (node instanceof CheckBox) {
                CheckBox checkBox = (CheckBox) node;
                String optionName = checkBox.getText();
                String technicalName = argumentMapping.get(optionName);

                if (!optionName.equals("Record") && !optionName.equals("Replay")) {
                    checkBox.setSelected(optionsState.getOrDefault(technicalName, false));
                }
            }
        });
    }

    /**
     * Updates the Record and Replay UI elements based on options' states.
     */
    private static void updateRecordAndReplayFromOptionsState() {
        String recordKey = argumentMapping.get("Record");
        String replayKey = argumentMapping.get("Replay");

        optionsState.forEach((key, value) -> {
            if (key.startsWith(recordKey) && value) {
                String[] recordParams = key.substring(recordKey.length() + 1).split(";");
                if (recordParams.length == 2) {
                    RecordFileName.setText(recordParams[0]);
                    RecordLen.getValueFactory().setValue(Integer.parseInt(recordParams[1]));
                    recordCheckBox.setSelected(true);
                }
            } else if (key.startsWith(replayKey) && value) {
                String[] replayParams = key.substring(replayKey.length() + 1).split(";");
                int endIndex = replayParams[0].indexOf("_color.avi");
                String filename = replayParams[0];
                if (endIndex != -1) {
                    filename = replayParams[0].substring(0, endIndex);
                }
                if (replayParams.length == 4) {
                    ReplayFileName.setText(filename);
                    ReplayFPS.getValueFactory().setValue(Integer.parseInt(replayParams[3]));
                    replayCheckBox.setSelected(true);
                }
            }
        });
    }

    /**
     * Creates a file chooser dialog.
     *
     * @return An instance of FileChooser.
     */
    private static FileChooser createFileChooser() {
        FileChooser fileChooser = new FileChooser();
        fileChooser.setTitle("Save Configuration");
        fileChooser.setInitialDirectory(new File(System.getProperty("user.dir") + "/src/ProcessingJava/src/main/java/org/frontendStartup/configurations/"));
        fileChooser.getExtensionFilters().add(new FileChooser.ExtensionFilter("JSON Files", "*.json"));
        return fileChooser;
    }

    /**
     * Writes the current state of options to a JSON file.
     * The JSON file is located at "<your-path-to-repo>/multimediabillardtable-11/src/ProcessingJava/src/main/java/org/frontendStartup/configurations/arguments.json".
     * The JSON file is not created if the file does not exist, therefore make sure the json file exists in the first place.
     * This file can be used by external scripts or programs to synchronize settings.
     *
     * @param optionsState Map of options with their corresponding boolean states.
     */
    private static void writeOptionsToFile(Map<String, Boolean> optionsState, Stage mainWindow, boolean closeWindow) {
        Dialog<ButtonType> dialog = new Dialog<>();
        dialog.initOwner(mainWindow);
        dialog.setTitle("Save Options");
        dialog.setHeaderText("Choose how you want to save the options:");

        ButtonType useCurrentFileButtonType = new ButtonType("Use Current File", ButtonBar.ButtonData.OK_DONE);
        ButtonType chooseFileButtonType = new ButtonType("Choose File", ButtonBar.ButtonData.OTHER);
        ButtonType createNewFileButtonType = new ButtonType("Create New File", ButtonBar.ButtonData.OTHER);

        dialog.getDialogPane().getButtonTypes().addAll(useCurrentFileButtonType, chooseFileButtonType, createNewFileButtonType, ButtonType.CANCEL);

        GridPane grid = new GridPane();
        grid.setHgap(10);
        grid.setVgap(10);
        grid.setPadding(new Insets(20, 150, 10, 10));

        dialog.getDialogPane().setContent(grid);

        Optional<ButtonType> result = dialog.showAndWait();
        if (result.isPresent()) {
            if (result.get() == useCurrentFileButtonType) {
                saveOptionsToFile(optionsState, Configuration_Path);
            } else if (result.get() == chooseFileButtonType) {
                FileChooser fileChooser = createFileChooser();
                File file = fileChooser.showSaveDialog(mainWindow);
                if (file != null) {
                    saveOptionsToFile(optionsState, file.getAbsolutePath());
                }
            } else if (result.get() == createNewFileButtonType) {
                TextInputDialog newFileDialog = new TextInputDialog("NewConfiguration");
                newFileDialog.setTitle("Create New Configuration File");
                newFileDialog.setHeaderText("Enter the name for the new configuration file:");
                Optional<String> newFileNameResult = newFileDialog.showAndWait();
                newFileNameResult.ifPresent(name -> {
                    String filePath = Paths.get(System.getProperty("user.dir"), "src", "ProcessingJava", "src", "main", "java", "org", "frontendStartup", "configurations", name + ".json").toString();
                    saveOptionsToFile(optionsState, filePath);
                });
            }
        }
        if (closeWindow) {
            mainWindow.close();
        }
    }

    /**
     * Saves the current state of the 'useDefaultConfig' variable to a file.
     */
    private static void saveDefaultConfigState() {
        try {
            File stateFile = new File(System.getProperty("user.dir") + "/src/ProcessingJava/src/main/java/org/frontendStartup/configurations/defaultConfigState.txt");
            try (FileWriter writer = new FileWriter(stateFile)) {
                writer.write(Boolean.toString(useDefaultConfig));
            }
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

    /**
     * Resets checkboxes and input fields in the options group to their default states.
     *
     * @param optionsGroup   The VBox containing the UI elements for the options.
     * @param recordFileName The TextField for the record file name.
     * @param recordLen      The Spinner for the record length.
     * @param replayFileName The TextField for the replay file name.
     * @param replayFPS      The Spinner for the replay FPS.
     */
    private static void updateCheckboxesAndInputs(VBox optionsGroup, TextField recordFileName, Spinner<Integer> recordLen, TextField replayFileName, Spinner<Integer> replayFPS) {
        for (Node node : optionsGroup.getChildren()) {
            if (node instanceof CheckBox) {
                ((CheckBox) node).setSelected(false);
            }
        }

        recordCheckBox.setSelected(false);
        replayCheckBox.setSelected(false);

        recordFileName.setText("");
        recordLen.getValueFactory().setValue(20);
        replayFileName.setText("");
        replayFPS.getValueFactory().setValue(20);
    }

    /**
     * Clears the options file by writing an empty JSON object to it.
     */
    private static void clearOptionsFile() {
        try {
            FileWriter file = new FileWriter(Configuration_Path);
            file.write("{}"); // Writes empty JSON object string
            file.close();
        } catch (IOException e) {
            e.printStackTrace();
        }
    }

    /**
     * Builds and executes a calibration command.
     *
     * @param calibrationType The type of calibration to be performed.
     */
    public static void buildCalibrationCommand(String calibrationType) {
        try {
            // Path to the working directory
            String frontendFolderPath = getCurrentWorkingDirectory();

            // Path to the start.cmd file
            String startCmdPath = frontendFolderPath + "\\start_calibration_" + calibrationType + ".cmd";

            // Check if the file already exists, and if so, overwrite it
            File startCmdFile = new File(startCmdPath);
            if (startCmdFile.exists()) {
            } else {
                startCmdFile.createNewFile();
            }

            // Writing the start.cmd file with calibration command
            try (FileWriter writer = new FileWriter(startCmdFile)) {
                String pythonCalibrationArgument = translateArgumentsToCommandLine(calibrationType);
                String pythonCommand = "start \"Python tracking\" cd src\\tracking_2022_python && venv\\Scripts\\activate ^&^& python main.py " + pythonCalibrationArgument;

                writer.write(pythonCommand);
                writer.flush();
            }

            // Starting the calibration process
            ProcessBuilder procBuild = new ProcessBuilder(startCmdPath);
            procBuild.directory(new File(frontendFolderPath));
            procBuild.start();

        } catch (IOException e) {
            e.printStackTrace();
            System.err.println("Error creating calibration cmd.");
        }
    }

    /**
     * Processes the options related to recording and replay features.
     *
     * @param recordCheckBox CheckBox for the record option.
     * @param RecordFileName TextField for the record file name.
     * @param RecordLen      Spinner for the record length.
     * @param replayCheckBox CheckBox for the replay option.
     * @param ReplayFileName TextField for the replay file name.
     * @param ReplayFPS      Spinner for the replay FPS.
     */
    private static void processRecordAndReplayOptions(CheckBox recordCheckBox, TextField RecordFileName, Spinner<Integer> RecordLen, CheckBox replayCheckBox, TextField ReplayFileName, Spinner<Integer> ReplayFPS) {
        String recordOption = argumentMapping.get("Record") + " " + RecordFileName.getText() + ";" + RecordLen.getValue();
        String replayOption = argumentMapping.get("Replay") + " " +
                ReplayFileName.getText() + "_color.avi;" +
                ReplayFileName.getText() + "_depth.avi;" +
                ReplayFileName.getText() + "_pocket_events.txt;" +
                ReplayFPS.getValue();

        if (recordCheckBox.isSelected()) {
            if (!RecordFileName.getText().trim().isEmpty()) {
                handleOptionChange(recordOption, true, optionsState);
            } else {
                showAlert("Error", "Please provide a file name for recording.");
                recordCheckBox.setSelected(false);
            }
        } else {
            optionsState.remove(recordOption);
        }

        if (replayCheckBox.isSelected()) {
            if (!ReplayFileName.getText().trim().isEmpty()) {
                handleOptionChange(replayOption, true, optionsState);
            } else {
                showAlert("Error", "Please provide a file name for playback.");
                replayCheckBox.setSelected(false);
            }
        } else {
            optionsState.remove(replayOption);
        }
    }

    /**
     * Initializes Record and Replay options by resetting their values.
     */
    private static void initializeRecordAndReplayOptions() {
        // Reset all values
        RecordFileName.clear();
        ReplayFileName.clear();
        RecordLen.getValueFactory().setValue(20);
        ReplayFPS.getValueFactory().setValue(20);
        recordCheckBox.setSelected(false);
        replayCheckBox.setSelected(false);

        String recordKey = argumentMapping.get("Record") + " ";
        String replayKey = argumentMapping.get("Replay") + " ";

        optionsState.forEach((key, value) -> {
            if (key.startsWith(recordKey) && value) {
                String[] recordParams = key.substring(recordKey.length()).split(";");
                if (recordParams.length == 2) {
                    RecordFileName.setText(recordParams[0]);
                    RecordLen.getValueFactory().setValue(Integer.parseInt(recordParams[1]));
                    recordCheckBox.setSelected(true);
                }
            }
            if (key.startsWith(replayKey) && value) {
                String[] replayParams = key.substring(replayKey.length()).split(";");
                if (replayParams.length == 4) {
                    String FileName = replayParams[0].substring(0, replayParams[0].length() - 10);
                    ReplayFileName.setText(FileName);
                    ReplayFPS.getValueFactory().setValue(Integer.parseInt(replayParams[3]));
                    replayCheckBox.setSelected(true);
                }
            }
        });
    }

    /**
     * Resets all UI elements, including checkboxes and text fields.
     *
     * @param optionsGroup Container for UI elements.
     */
    private static void resetUIElements(VBox optionsGroup) {
        // Reset all checkboxes and text fields
        optionsGroup.getChildren().forEach(node -> {
            if (node instanceof CheckBox) {
                ((CheckBox) node).setSelected(false);
            }
        });

        // Reset the Record and Replay fields
        recordCheckBox.setSelected(false);
        replayCheckBox.setSelected(false);
        RecordFileName.clear();
        ReplayFileName.clear();
        RecordLen.getValueFactory().setValue(20);
        ReplayFPS.getValueFactory().setValue(20);
    }

    /**
     * Opens the stage for options.
     *
     * @return A new stage with the options configuration.
     * @throws IOException If a file access error occurs.
     */
    public static Stage open() throws IOException {
        // Mapping user-friendly names to technical argument names
        argumentMapping.put("Debug", "ARG_DEBUG");
        argumentMapping.put("Print Timing values", "ARG_PRINT_TIMING_VALUES");
        argumentMapping.put("No Ball Tracking", "ARG_NO_BALL_TRACKING");
        argumentMapping.put("Ignore Depth Data", "ARG_IGNORE_DEPTH_DATA");
        argumentMapping.put("No Pocket Tracking", "ARG_NO_POCKET_TRACKING");
        argumentMapping.put("Display detected ball position", "ARG_SHOW_FRONTEND");
        argumentMapping.put("Record", "ARG_RECORD");
        argumentMapping.put("Replay", "ARG_REPLAY");

        // Calibrate Buttons
        VBox CalibrateButtonLayout = new VBox(10); // spacing between buttons
        CalibrateButtonLayout.setAlignment(Pos.CENTER); // Center the buttons

        Button CalibrateCroppingButton = new Button("Calibrate Cropping");
        Button CalibrateBallTrackingButton = new Button("Calibrate Ball Tracking");
        Button CalibrateBallTypeButton = new Button("Calibrate Ball Type");

        // Set the same width for all buttons
        double preferredWidth = 180;
        CalibrateCroppingButton.setPrefWidth(preferredWidth);
        CalibrateBallTrackingButton.setPrefWidth(preferredWidth);
        CalibrateBallTypeButton.setPrefWidth(preferredWidth);

        // Add buttons to the button layout
        CalibrateButtonLayout.getChildren().addAll(CalibrateCroppingButton, CalibrateBallTrackingButton, CalibrateBallTypeButton);

        // Event handlers for buttons
        CalibrateCroppingButton.setOnAction(event -> {
            buildCalibrationCommand("ARG_CALIBRATE_CROPPING");
        });
        CalibrateBallTrackingButton.setOnAction(event -> {
            buildCalibrationCommand("ARG_CALIBRATE_BALL_TRACKING");
        });
        CalibrateBallTypeButton.setOnAction(event -> {
            buildCalibrationCommand("ARG_CALIBRATE_BALL_TYPE");
        });

        Stage stage = new Stage();

        // Select options template from folder configuarions
        FileChooser fileChooser = new FileChooser();

        String frontendFolderPath = System.getProperty("user.dir") + "/src/ProcessingJava/src/main/java/org/frontendStartup";
        String goalPath = "configurations";
        String filePath = String.valueOf(Paths.get(frontendFolderPath, goalPath).toRealPath());
        fileChooser.setInitialDirectory(new File(filePath));
        fileChooser.getExtensionFilters().addAll(
                new FileChooser.ExtensionFilter("JSONObject", "*.json")
        );

        String configurationsFolderPath = System.getProperty("user.dir") + "/src/ProcessingJava/src/main/java/org/frontendStartup/configurations";
        Configuration_Name = "config_1.json";
        File defaultConfigFile = new File(configurationsFolderPath, Configuration_Name);
        if (!defaultConfigFile.exists()) {
            defaultConfigFile.createNewFile();
            try (FileWriter writer = new FileWriter(defaultConfigFile)) {
                writer.write("{}"); // Writes an empty JSON object
            }
        }

        Configuration_Path = defaultConfigFile.getPath();

        // Set up the options window with checkboxes
        VBox mainLayout = new VBox();
        mainLayout.setSpacing(35); // Set the spacing between VBox children
        mainLayout.setAlignment(Pos.CENTER); // Center the entire layout

        VBox optionsGroup = new VBox();
        optionsGroup.setSpacing(10);
        optionsGroup.setAlignment(Pos.TOP_LEFT); // Left align the checkboxes within the group

        configurationLabel.setText(Configuration_Name + ":");
        optionsGroup.getChildren().add(0, configurationLabel); // Adds the label at the beginning of the optionsGroup

        // Sort the checkbox options alphabetically for improved user navigation
        Map<String, String> sortedMap = new TreeMap<>(argumentMapping);

        // Initialization of record and replay
        RecordFileName.setPrefWidth(100);
        RecordFileName.setPromptText("File-Name");
        SpinnerValueFactory<Integer> valueFactoryRecord = new SpinnerValueFactory.IntegerSpinnerValueFactory(0, 100, 20);
        RecordLen.setValueFactory(valueFactoryRecord);
        RecordLen.setPrefWidth(60);

        ReplayFileName.setPrefWidth(100);
        ReplayFileName.setPromptText("File-Name");
        SpinnerValueFactory<Integer> valueFactoryReplay = new SpinnerValueFactory.IntegerSpinnerValueFactory(0, 100, 20);
        ReplayFPS.setValueFactory(valueFactoryReplay);
        ReplayFPS.setPrefWidth(60);

        // Create Checkboxes based on the keys in argumentMapping
        for (String userFriendlyName : sortedMap.keySet()) {
            String technicalName = argumentMapping.get(userFriendlyName);

            if (userFriendlyName == "Record") {
                recordCheckBox = new CheckBox(userFriendlyName);

                String Parameters;
                String FileName;
                int Len;

                boolean recordOptionFound = false;
                for (String key : optionsState.keySet()) {
                    if (key.startsWith("ARG_RECORD")) {
                        recordOptionFound = optionsState.get(key);
                        Parameters = key.substring(11);
                        String[] parts = Parameters.split(";");
                        FileName = parts[0];
                        Len = Integer.parseInt(parts[1]);
                        RecordFileName.setText(FileName);
                        valueFactoryRecord.setValue(Len);
                        break;
                    }
                }

                recordCheckBox.setSelected(recordOptionFound);

                HBox optionBox = new HBox(5);
                optionBox.getChildren().addAll(recordCheckBox, RecordFileName, RecordLen);

                optionsGroup.getChildren().add(optionBox);

                recordCheckBox.setOnAction(eCB -> {
                    boolean isSelected = recordCheckBox.isSelected();
                    handleOptionChange(technicalName, isSelected, optionsState);
                });

            } else if (userFriendlyName == "Replay") {
                replayCheckBox = new CheckBox(userFriendlyName);

                String Parameters;
                String FileName;
                int FPS;

                for (String key : optionsState.keySet()) {
                    if (key.startsWith("ARG_REPLAY")) {
                        Parameters = key.substring(11);
                        String[] parts = Parameters.split(";");
                        FPS = Integer.parseInt(parts[3]);
                        FileName = parts[0].substring(0, parts[0].length() - 10);
                        ReplayFileName.setText(FileName);
                        valueFactoryReplay.setValue(FPS);
                        break;
                    }
                }

                // Loading configuration and initializing options
                optionsState = readOptionsFromFile();
                initializeRecordAndReplayOptions();

                // Checkbox and button for configuration file selection
                CheckBox useDefaultCheckBox = new CheckBox("Always use default config file");
                useDefaultCheckBox.setSelected(useDefaultConfig);
                Button openFileButton = new Button("Open Config File");
                openFileButton.setDisable(useDefaultConfig);

                useDefaultCheckBox.setOnAction(event -> {
                    useDefaultConfig = useDefaultCheckBox.isSelected();
                    openFileButton.setDisable(useDefaultConfig);
                    if (useDefaultConfig) {
                        Configuration_Path = defaultConfigFile.getPath();
                        Configuration_Name = defaultConfigFile.getName().substring(0, defaultConfigFile.getName().length() - 5);
                        configurationLabel.setText(Configuration_Name + ":");
                        optionsState = readOptionsFromFile();
                        updateOptionsUI(optionsGroup, optionsState);
                    }
                    saveDefaultConfigState();
                });

                openFileButton.setOnAction(event -> {
                    fileChooser.setInitialDirectory(new File(configurationsFolderPath));
                    fileChooser.getExtensionFilters().addAll(new FileChooser.ExtensionFilter("JSON Files", "*.json"));
                    File selectedFile = fileChooser.showOpenDialog(stage);
                    if (selectedFile != null) {
                        Configuration_Path = selectedFile.getPath();
                        Configuration_Name = selectedFile.getName().substring(0, selectedFile.getName().length() - 5);
                        configurationLabel.setText(Configuration_Name + ":");

                        // Reset all UI elements
                        resetUIElements(optionsGroup);

                        // Load the new configuration file and update options
                        optionsState = readOptionsFromFile();
                        updateRecordAndReplayFromOptionsState();
                        updateOptionsUI(optionsGroup, optionsState);
                    }
                });

                // If useDefaultConfig is false, automatically open the file chooser
                if (!useDefaultConfig) {
                    fileChooser.setInitialDirectory(new File(configurationsFolderPath));
                    fileChooser.getExtensionFilters().addAll(new FileChooser.ExtensionFilter("JSON Files", "*.json"));
                    File selectedFile = fileChooser.showOpenDialog(stage);
                    if (selectedFile != null) {
                        Configuration_Path = selectedFile.getPath();
                        Configuration_Name = selectedFile.getName().substring(0, selectedFile.getName().length() - 5);
                        configurationLabel.setText(Configuration_Name + ":");
                        optionsState = readOptionsFromFile();
                        updateOptionsUI(optionsGroup, optionsState);
                    }
                }

                HBox configSelectionBox = new HBox(10, useDefaultCheckBox, openFileButton);
                configSelectionBox.setAlignment(Pos.CENTER);

                mainLayout.getChildren().add(0, configSelectionBox); // Add the box at the beginning of the mainLayout box

                HBox optionBox = new HBox(5);
                optionBox.getChildren().addAll(replayCheckBox, ReplayFileName, ReplayFPS);

                optionsGroup.getChildren().add(optionBox);

                replayCheckBox.setOnAction(eCB -> {
                    boolean isSelected = replayCheckBox.isSelected();
                    handleOptionChange(technicalName, isSelected, optionsState);
                });

            } else {
                CheckBox checkBox = new CheckBox(userFriendlyName);

                // Set the checkbox to checked or unchecked based on the stored option state (true or false) for this argument
                checkBox.setSelected(optionsState.getOrDefault(technicalName, false));

                // Add the checkbox to the options group
                optionsGroup.getChildren().add(checkBox);

                checkBox.setOnAction(eCB -> {
                    boolean isSelected = checkBox.isSelected();
                    handleOptionChange(technicalName, isSelected, optionsState);
                });
            }
        }

        HBox optionsContainer = new HBox(optionsGroup);

        optionsContainer.setAlignment(Pos.CENTER);
        mainLayout.getChildren().add(optionsContainer);

        // Buttons for the bottom of the window
        HBox buttonLayout = new HBox(10); // spacing between buttons
        buttonLayout.setAlignment(Pos.CENTER); // Center the buttons

        Button okButton = new Button("OK");
        Button cancelButton = new Button("Cancel");
        Button applyButton = new Button("Apply");
        Button resetButton = new Button("Reset");

        // Set the same width for all buttons
        preferredWidth = 80;
        okButton.setPrefWidth(preferredWidth);
        cancelButton.setPrefWidth(preferredWidth);
        applyButton.setPrefWidth(preferredWidth);
        resetButton.setPrefWidth(preferredWidth);

        // Add buttons to the button layout
        buttonLayout.getChildren().addAll(okButton, cancelButton, applyButton, resetButton);
        // Event handlers for buttons
        okButton.setOnAction(event -> {
            processRecordAndReplayOptions(recordCheckBox, RecordFileName, RecordLen, replayCheckBox, ReplayFileName, ReplayFPS);

            // Remove the Record and Replay options from the optionsState map to avoid duplicate processing
            optionsState.remove(argumentMapping.get("Record"));
            optionsState.remove(argumentMapping.get("Replay"));

//            System.out.println(optionsState);

            writeOptionsToFile(optionsState, (Stage) okButton.getScene().getWindow(), true); // Saves the current options
        });

        resetButton.setOnAction(event -> {
            optionsState.clear(); // Resets the options
            updateCheckboxesAndInputs(optionsGroup, RecordFileName, RecordLen, ReplayFileName, ReplayFPS);
            clearOptionsFile(); // Clears the content of the file
        });

        cancelButton.setOnAction(event -> {
            Stage currentStage = (Stage) cancelButton.getScene().getWindow();
            currentStage.close(); // Closes the window without saving
        });

        applyButton.setOnAction(event -> {
            processRecordAndReplayOptions(recordCheckBox, RecordFileName, RecordLen, replayCheckBox, ReplayFileName, ReplayFPS);

            // Remove the Record and Replay options from the optionsState map to avoid duplicate processing
            optionsState.remove(argumentMapping.get("Record"));
            optionsState.remove(argumentMapping.get("Replay"));

            writeOptionsToFile(optionsState, null, false); // Saves the current options
            // The window remains open
        });

        // Add button CalibrateButtonLayout to the main layout
        mainLayout.getChildren().add(CalibrateButtonLayout);

        // Add button layout to the main layout
        mainLayout.getChildren().add(buttonLayout);
        stage.setTitle("Options");
        stage.setScene(new Scene(mainLayout, 375, 525));
        return stage;
    }
}
