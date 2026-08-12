package org.processing.GameLogic;

import org.processing.Classes.Player;
import org.processing.EnumManager.EnumGameState;
import org.trackingAPI.proto.TrackingProcessingApi;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import org.trackingAPI.proto.TrackingProcessingApi.BallColor;
import javafx.geometry.Point2D;

import org.frontend.MainApp;
import org.frontendStartup.Stages.StartStage;

/**
 *  This class implements the game logic and will contain all the rulings
 */
public final class GameLogic{

    EnumGameState gameState;

    /**
     * The Game Logic is implemented as a Singleton to ensure that
     * this class has only one instance and provides a global access point
     */
    private static GameLogic INSTANCE;

    /**
     * Declaring two Player Objects
     */
    private final Player player1;
    private final Player player2;

    /** integer for amount of colored balls in each list (currentGame and protobuf)
     *
     */
    int proto_white = 0;
    int proto_blue = 0;
    int proto_yellow = 0;
    int proto_black = 0;

    /**
     * Constructor of the Game Logic instantiating the two instances of players and the current Player
     */
    private GameLogic(){

        player1 = new Player("Processing");
        player2 = new Player("Long");

        gameState = EnumGameState.GAMEPREPARATION;

        setStartPlayer();
        System.out.println("Place all balls to start a new match.");
    }

    /**
     * Returns the singleton instance of the class.
     * If the instance does not exist, it creates one.
     * @return The singleton instance.
     */
    public static GameLogic getInstance(){
        if(INSTANCE == null){
            INSTANCE = new GameLogic();
        }
        return INSTANCE;
    }

    /**
     * Keeps track of the number of remaining balls of player 1
     */
    List<TrackingProcessingApi.Ball> BlueBallCount = new ArrayList<>();

    /**
     * Keeps track of the number of remaining balls of player 2
     */
    List<TrackingProcessingApi.Ball> YellowBallCount = new ArrayList<>();

    /**
     *  List of balls from the previous protobuf
     */
    List<TrackingProcessingApi.Ball> previousBalls = new ArrayList<>();

    /**
     * List of balls from the current protobuf
     */
    List<TrackingProcessingApi.Ball> currentBalls = new ArrayList<>();

    /**
     * true if a foul has occurred
     */
    boolean foul = false;
    /**
     * true if the balls are moving
     */
    boolean ballsMoving = false;

    boolean illegalCollision = false;
    /**
     * true if your own color was pocketed
     */
    boolean pocketedOwnColor = false;
    /**
     * how often it is checked whether the balls are moving
     */
    int counter = 60;
    /**
     * iteration to the counter
     */
    int iteration = 60;

    /**
     * count how many balls are touching the edges
     */
    int ballsTouchEdgesCount = 0;

    /**
     * boolean for knowing if it's the first shot of the game
     */
    boolean firstShot = true;
    /**
     * boolean to check if breakShot was a legal shot
     */
    boolean legalBreakShot = false;

    /**
     * preventing a check for BreakShot at the beginning, only after the first shot
     */
    boolean afterBallsMoved = false;



    /**
     * Processes the transferred protobuf data
     * @param balls the list of balls on the table transferred by protobuf
     * @param pocketEvents list of pocket events triggered by balls falling into them
     */
    public void handleGameLogic(List<TrackingProcessingApi.Ball> balls, List<TrackingProcessingApi.PocketEvent> pocketEvents) {


        if(gameState == EnumGameState.GAMEPREPARATION && allBallsPlacedCorrectly(balls)){
            gameState = EnumGameState.GAMEBEGIN;
            clearBallList();
            // reset check booleans
            firstShot = true;
            legalBreakShot = false;
            afterBallsMoved = false;
            assignBallsToEachBallCount(balls);
            updatePreviousBalls(balls);
            System.out.println("Preparations finished.");
            printTurnPlayer();
            org.frontend.MainApp.setTeamOnTurn(player1.isTurnPlayer(), "white");
        }

        else if(gameState == EnumGameState.GAMEBEGIN) {
            org.frontend.MainApp.setTeamOnTurn(player1.isTurnPlayer(), "white");
            // reset check parameters
            proto_white = 0;
            proto_blue = 0;
            proto_yellow = 0;
            proto_black = 0;

            if (counter == iteration) {
                //boolean collision = checkBallCollision(balls);
                ballsAreMoving(balls);
                updatePreviousBalls(balls);
                counter = 0;
            }
            counter++;

            if(ballsMoving){
                // if pocket event is triggered
                if (pocketEventOccurred(pocketEvents)) {
                    // set up for protobuf balls
                    for (var ball : balls) {
                        if (ball.getBallColor() == BallColor.BLACK)
                            proto_black++;
                        if (ball.getBallColor() == BallColor.WHITE)
                            proto_white++;
                        if (ball.getBallColor() == BallColor.YELLOW)
                            proto_yellow++;
                        if (ball.getBallColor() == BallColor.BLUE)
                            proto_blue++;
                    }

                    // if all amount of colored balls to see if something is left, if so, handle it by its color
                    if (checkGameOver(balls, pocketEvents)) {
                        String gameOverText = "Game Over";
                        MainApp.changeText(gameOverText);
                        System.out.println(gameOverText);
                        gameState = EnumGameState.GAMEOVER;

                    } else if (proto_blue - BlueBallCount.size() != 0) {
                        getTurnPlayer().setTeamBallColor(BallColor.BLUE);
                        if (getTurnPlayer().equals(player1)) {
                            player2.setTeamBallColor(BallColor.YELLOW);
                        } else {
                            player1.setTeamBallColor(BallColor.YELLOW);
                        }
                        System.out.println("Set" + getTurnPlayer().getName() + " teamColor to Blue");
                        org.frontend.MainApp.setTeamOnTurn(player1.isTurnPlayer(), player1.getBallColor().toString());
                        updatePlayerBallCounts();

                        pocketedOwnColor = true;
                        gameState = EnumGameState.GAMEINPROGRESS;

                    } else if (proto_yellow - YellowBallCount.size() != 0) {
                        getTurnPlayer().setTeamBallColor(BallColor.YELLOW);
                        if (getTurnPlayer().equals(player1)) {
                            player2.setTeamBallColor(BallColor.BLUE);
                        } else {
                            player1.setTeamBallColor(BallColor.BLUE);
                        }
                        System.out.println("Set" + getTurnPlayer().getName() + " teamColor to Yellow");
                        org.frontend.MainApp.setTeamOnTurn(player1.isTurnPlayer(), player1.getBallColor().toString());
                        updatePlayerBallCounts();
                        pocketedOwnColor = true;
                        gameState = EnumGameState.GAMEINPROGRESS;

                    } else if (whiteBallPocketed(balls, pocketEvents)) {
                        whiteBallIsPlacedOnTheBreakLine(balls);
                        foul = true;
                    }
                }
            } else {
                if(firstShot) {
                    if(afterBallsMoved) {
                        firstShot = false;
                        if (legalBreakShot) {
                            System.out.println("First shot was a legal break shot");
                        } else {
                            System.out.println("First shot was an illegal break shot");
                        }
                        ballsTouchEdgesCount = 0;
                    }
                }
            }

            if(gameState != EnumGameState.GAMEINPROGRESS && ballsMoving){
                if(gameState == EnumGameState.BALLSTANDING) {
                    if(!pocketedOwnColor || foul){
                        SwitchTurnPlayer();
                        foul = false;
                    }
                    System.out.println("not moving -> gamestate: " + gameState);
                    ballsMoving = false;
                }
            }

            if(gameState != EnumGameState.GAMEINPROGRESS) {
                gameState = EnumGameState.GAMEBEGIN;
            }
        }


        else if(gameState == EnumGameState.GAMEINPROGRESS){
            clearBallList();
            assignBallsToEachBallCount(balls);

            //checkBallCollision(balls);
            /*if(gameState != EnumGameState.GAMEINPROGRESS && !ballsMoving){
                if(gameState == EnumGameState.BALLMOVING) {
                    if (illegalCollision){
                        SwitchTurnPlayer();
                        illegalCollision = false;
                    }
                }
            }*/

            if(counter == iteration) {
                ballsAreMoving(balls);
                updatePreviousBalls(balls);
                counter = 0;
            }
            counter++;

            if(ballsMoving){
                pocketEventWithAFoul(balls, pocketEvents);
                if(gameState == EnumGameState.BALLSTANDING) {
                    if(!pocketedOwnColor || foul) {
                        //System.out.println("not moving");
                        SwitchTurnPlayer();
                        foul = false;
                    }else if(pocketedOwnColor && !foul){
                        //System.out.println("Kein Wechsel");
                        pocketedOwnColor = false;
                    }
                    ballsMoving = false;
                }
            }
            if(gameState != EnumGameState.PLACINGWHITEBALL)
                gameState = EnumGameState.GAMEINPROGRESS;
            }

        else if(gameState == EnumGameState.PLACINGWHITEBALL && whiteBallIsPlacedOnTheBreakLine(balls)){
            gameState = EnumGameState.GAMEINPROGRESS;
            pocketedOwnColor = true;
        }


    }

    /**
     * Checks whether a foul was played based on the pocket events
     * @param balls
     * @param pocketEvents
     */
    private void pocketEventWithAFoul(List<TrackingProcessingApi.Ball> balls, List<TrackingProcessingApi.PocketEvent> pocketEvents){
        if(pocketEventOccurred(pocketEvents)){
            //printBallCounts();

            if(pocketedBallBelongsToOpponent()) {
                //System.out.println("falsche Farbe");
                foul = true;
            }else{
                //System.out.println("eigene Farbe");
                pocketedOwnColor = true;
            }

            if(checkGameOver(balls, pocketEvents)){
                gameState = EnumGameState.GAMEOVER;
                String gameOverTextBlackBall = "Black Ball has been pocketed. Game is over now.";
                MainApp.changeText(gameOverTextBlackBall);
                System.out.println("Black Ball has been pocketed. Game is over now. ");
                determineWinner(balls, pocketEvents);
            }

            if(whiteBallPocketed(balls, pocketEvents) && gameState != EnumGameState.PLACINGWHITEBALL){
                foul = true;
                gameState = EnumGameState.PLACINGWHITEBALL;
            }
            updatePlayerBallCounts();
        }
    }


    /**
     * checks if the black ball was pocketed what means that the game ends
     * @param balls the list of balls on the table transferred by protobuf
     * @param pocketEvents list of pocket events triggered by balls falling into them
     * @return true if the black ball was pocketed, false if the black ball is still on the table
     */
    private boolean checkGameOver(List<TrackingProcessingApi.Ball> balls, List<TrackingProcessingApi.PocketEvent> pocketEvents){
        if(pocketEventOccurred(pocketEvents)){
            for (var ball : balls) {
                if(ball.getBallColor() == TrackingProcessingApi.BallColor.BLACK) {
                    return false;
                }
            }
            return true;
        }
        return false;
    }


    /**
     * returns the game state the game logic is currently in
     * @return the game state the game logic is currently in
     */
    public EnumGameState getGameState() {
        return gameState;
    }

    /**
     * asks for a rematch after the last game ends
     */
    public void askForRematch(){
        this.gameState = EnumGameState.GAMEPREPARATION;
        String rematchText = "Place all balls to start a new match.";
        MainApp.changeText(rematchText);
        System.out.println(rematchText);
    }

    /**
     * asks for a rematch after the last game ends
     */
    public void openRematchPopUp(){
        System.out.println("Open Rematch Pop Up");
        StartStage.rematch();
    }

    /**
     * Method to determine the winner based on different ruling criteria, also printing messages
     * @param balls the list of balls on the table transferred by protobuf
     * @param pocketEvents list of pocket events triggered by balls falling into them
     */
    private void determineWinner(List<TrackingProcessingApi.Ball> balls, List<TrackingProcessingApi.PocketEvent> pocketEvents){
        Player turnPlayer = getTurnPlayer();
        if(getTurnPlayer().blackBallAllowed() && noFoulsOccurred(balls, pocketEvents)){
            String wonText = "Congratulations, you've won. The winner is " + turnPlayer.getName();
            MainApp.changeText(wonText);
            MainApp.playerWon();
            System.out.println("Congratulations, you've won. The winner is " + turnPlayer.getName());
            turnPlayer.increaseWonMatches();
        }
        else{
            String fouledText = "Sorry, you've fouled. The winner is " + getNotTurnPlayer().getName();
            MainApp.changeText(fouledText);
            MainApp.playerWon();
            System.out.println("Sorry, you've fouled. The winner is " + getNotTurnPlayer().getName());
            getNotTurnPlayer().increaseWonMatches();
        }
        printScore();
    }

    private void printScore(){
        System.out.println("Current Score");
        System.out.println("Matches won (" +player1.getName() + "): " + player1.getMatchesWon());
        System.out.println("Matches won (" +player2.getName() + "): " + player2.getMatchesWon());
    }

    /**
     * checks if a foul occurred during the current shot
     * @param balls the list of balls on the table transferred by protobuf
     * @param pocketEvents list of pocket events triggered by balls falling into them
     * @return true if a foul occurred, false otherwise
     */
    private boolean noFoulsOccurred(List<TrackingProcessingApi.Ball> balls, List<TrackingProcessingApi.PocketEvent> pocketEvents){
        return !whiteBallPocketed(balls, pocketEvents) && !pocketedBallBelongsToOpponent();
    }

    /**
     * Checks which player is the active player
     * @return the turn player
     */
    private Player getTurnPlayer(){
        if(player1.isTurnPlayer()){
            return player1;
        }
        else{
            return player2;
        }
    }

    /**
     * Checks which player is the passive player
     * @return the player who is not the turn player
     */
    private Player getNotTurnPlayer(){
        if(player1.isTurnPlayer()){
            return player2;
        }
        else{
            return player1;
        }
    }

    /**
     * Prints the remaining number of balls for each player.
     */
    private void printBallCounts() {
        if(player1.getBallColor() == BallColor.BLUE) {
            System.out.println(player1.getName() + ": " + BlueBallCount.size() + " " + player1.getBallColor().toString() + " balls remaining");
            System.out.println(player2.getName() + ": " + YellowBallCount.size() + " " + player2.getBallColor().toString() + " balls remaining");
        } else {
            System.out.println(player1.getName() + ": " + YellowBallCount.size() + " " + player1.getBallColor().toString() + " balls remaining");
            System.out.println(player2.getName() + ": " + BlueBallCount.size() + " " + player2.getBallColor().toString() + " balls remaining");
        }
        MainApp.setScoreOnTurn(player1.getRemainingBalls(), player2.getRemainingBalls());
    }

    /**
     * overwrites the old ball counts with the new ones
     */
    private void updatePlayerBallCounts() {
        if(player1.getBallColor() == BallColor.BLUE) {
            player1.setRemainingBalls(BlueBallCount.size());
            player2.setRemainingBalls(YellowBallCount.size());
        } else {
            player1.setRemainingBalls(YellowBallCount.size());
            player2.setRemainingBalls(BlueBallCount.size());
        }
        MainApp.setScoreOnTurn(player1.getRemainingBalls(), player2.getRemainingBalls());
    }

    /**
     * Checks if the ball count has changed for any player.
     * @return true if the ball count has changed, false otherwise.
     */
    private boolean coloredBallCountHasChanged() {
        if(player1.getBallColor() == (BallColor.BLUE)) {
            if(player1.getRemainingBalls() == BlueBallCount.size() || player2.getRemainingBalls() != YellowBallCount.size()) {
                return true;
            }
        } else if(player1.getBallColor() == (BallColor.YELLOW)) {
            if(player1.getRemainingBalls() == YellowBallCount.size() || player2.getRemainingBalls() != BlueBallCount.size()) {
                return true;
            }
        }
        return false;
    }

    /**
     * Sets player1 as the default starting player
     */
    private void setStartPlayer(){
        player1.setTurnPlayer(true);
        player2.setTurnPlayer(false);
    }

    /**
     * Switches turn to the opposing player
     */
    private void SwitchTurnPlayer(){
        if(player1.isTurnPlayer() && !player2.isTurnPlayer()){
            player1.setTurnPlayer(false);
            player2.setTurnPlayer(true);
        }else if (!player1.isTurnPlayer() && player2.isTurnPlayer()){
            player1.setTurnPlayer(true);
            player2.setTurnPlayer(false);
        }
        printTurnPlayer();
        if(player1.getBallColor() == null) {
            org.frontend.MainApp.setTeamOnTurn(player1.isTurnPlayer(), "white");
        } else {
            org.frontend.MainApp.setTeamOnTurn(player1.isTurnPlayer(), player1.getBallColor().toString());
        }
    }

    /**
     * prints out a message containing the information which player has to play now
     */
    private void printTurnPlayer(){
        System.out.println("It's " + getTurnPlayer().getName() + "'s turn.");
    }

    /**
     * Checks if the player pocketed an opponent's ball after a pocket event was triggered
     * @return true if the turn player has pocketed an opponent's ball, false otherwise
     */
    private boolean pocketedBallBelongsToOpponent(){
        if(getTurnPlayer().getBallColor() == (BallColor.BLUE)){
            if(getTurnPlayer().getRemainingBalls() == BlueBallCount.size()) {
                System.out.println("Foul occurred. Pocketed ball does not belong to the turn player - blue");
                return true;
            }
        } else if(getTurnPlayer().getBallColor() == (BallColor.YELLOW)) {
            if(getTurnPlayer().getRemainingBalls() == YellowBallCount.size()) {
                System.out.println("Foul occurred. Pocketed ball does not belong to the turn player - yellow");
                return true;
            }
        }
        return false;
    }

    /**
     * Checks if the white ball was pocketed
     * @param balls the list of balls on the table transferred by protobuf
     * @param pocketEvents List of pocketEvents that have been triggered
     * @return true if the white ball has been pocketed, false otherwise
     */
    private boolean whiteBallPocketed(List<TrackingProcessingApi.Ball> balls, List<TrackingProcessingApi.PocketEvent> pocketEvents){
        if(pocketEventOccurred(pocketEvents)){
            for (var ball : balls) {
                if(isWhiteBall(ball)) {
                    return false;
                }
            }
            System.out.println("Foul occurred. White Ball has been pocketed. whiteBallPocketed");
            return true;
        }
        return false;
    }

    /**
     * checks if the white ball is placed on the break line after it was pocketed
     * @param balls all balls currently on the table
     * @return true if the white ball is correctly on the table, false otherwise
     */
    private boolean whiteBallIsPlacedOnTheBreakLine(List<TrackingProcessingApi.Ball> balls){
        MainApp.toggleWhiteLineVisibility(true);
        for (var ball : balls) {
            if(isWhiteBall(ball)) {
                if(ball.getX() <= 0.75 && ball.getX() >= 0.74){
                    MainApp.changeText("");
                    System.out.println("The White Ball has been placed correctly");
                    MainApp.toggleWhiteLineVisibility(false);
                    return true;
                } else {
                    String placeWhiteBallText = "Place the White Ball on the break line";
                    MainApp.changeText(placeWhiteBallText);
                    System.out.println("Place the White Ball on the break line");
                    return false;
                }
            }
        }
        return false;
    }

    /**
     * Checks if the white ball is still on the table
     * @param ball the list of balls currently on the table
     * @return true if the white ball is still on the table, false otherwise
     */
    private static boolean isWhiteBall(TrackingProcessingApi.Ball ball) {
        return ball.getBallColor() == TrackingProcessingApi.BallColor.WHITE;
    }

    /**
     * checks if a pocket event occurred during the current shot
     * @param pocketEvents List of pocket Events that have been triggered during the current shot
     * @return true if pocket events have been triggered, false otherwise
     */
    private static boolean pocketEventOccurred(List<TrackingProcessingApi.PocketEvent> pocketEvents) {
        return !pocketEvents.isEmpty();
    }

    /**
     * processes the (protobuf) list of balls and assigns them to the corresponding player
     * @param balls the list of balls on the table transferred by protobuf
     */
    private void assignBallsToEachBallCount(List<TrackingProcessingApi.Ball> balls) {
        for (var ball : balls) {
            if(ball.getBallColor() == TrackingProcessingApi.BallColor.BLUE) {
                BlueBallCount.add(ball);
            }
            if(ball.getBallColor() == TrackingProcessingApi.BallColor.YELLOW) {
                YellowBallCount.add(ball);
            }
        }
    }

    /**
     * ball list needs to be reset everytime we get new protobuf data
     */
    private void clearBallList() {
        BlueBallCount.clear();
        YellowBallCount.clear();
    }


    /**
     * checks if the white ball collided with an opponentt's ball
     * @param balls balls on the table given by the protobuf data
     */
    private boolean checkBallCollision(List<TrackingProcessingApi.Ball> balls) {

        List<TrackingProcessingApi.Ball> localBalls = new ArrayList(Arrays.asList(balls.toArray()));
        TrackingProcessingApi.Ball white = null;

        for(int i = 0; i < localBalls.size(); i++){
            if(localBalls.get(i).getBallColor() == BallColor.WHITE){
                white = localBalls.get(i);
                localBalls.remove(localBalls.get(i));
                i--;
            }
        }
        if(white != null){
            /*
             * checks if the white ball collided with another ball
             */
            for (int i = 0; i < localBalls.size(); i++) {
                double xTolerance = 0.023;
                double yTolerance = 0.045;
                if (i < localBalls.size() - 1) {
                    TrackingProcessingApi.Ball nextBall = localBalls.get(i);
                    if (Math.abs(Math.abs(white.getX() - nextBall.getX())) <= xTolerance
                            && Math.abs(Math.abs(white.getY() - nextBall.getY())) <= yTolerance) {
                        return true;
                    }
                }
            }

        }
        return false;
    }


    /**
     * checks if the white ball is in the correct position for the game to start
     * @param balls balls on the table given by the protobuf data
     * @return true if the white ball is in the correct position, false otherwise
     */
    private boolean checkWhiteBallPosition(List<TrackingProcessingApi.Ball> balls) {
        TrackingProcessingApi.Ball white = null;
        for(int i = 0; i < balls.size(); i++){
            if(balls.get(i).getBallColor() == BallColor.WHITE){
                white = balls.get(i);
                break;
            }
        }

        if(white != null){
            if(white.getX() <= 0.75 && white.getY() <= 0.50
                && white.getX() >= 0.74 && white.getY() >= 0.49){
                //System.out.println("The White Ball is placed correctly");
                return true;
            }
        }
        return false;
    }

    private boolean checkBlackBallPosition(List<TrackingProcessingApi.Ball> balls) {
        TrackingProcessingApi.Ball black = null;
        for(int i = 0; i < balls.size(); i++){
            if(balls.get(i).getBallColor() == BallColor.BLACK){
                black = balls.get(i);
                break;
            }
        }

        if(black != null){
            if(black.getX() <= 0.26 && black.getY() <= 0.48
                    && black.getX() >= 0.23 && black.getY() >= 0.44){
                System.out.println("The Black Ball is placed correctly");
                return true;
            }
        }
        return false;
    }


    /**
     * prints the coordinates of each ball in the given list
     * @param balls balls on the table given by the protobuf data
     */
    private void printCoordinates(List<TrackingProcessingApi.Ball> balls){
        for(TrackingProcessingApi.Ball ball : balls){
            System.out.println("X COORDINATE: " + ball.getX());
            System.out.println("Y COORDINATE: " + ball.getY());
        }
    }


    /**
     * checks if all balls (except the white one) are on the field
     * @param balls balls on the table given by the protobuf data
     * @return true if all colored balls are on the table, false otherwise
     */
    private boolean allColoredBallsArePlaced(List<TrackingProcessingApi.Ball> balls) {
        int allBlueBalls = 7;
        int allYellowBalls = 7;
        for(var ball : balls) {
            if(ball.getBallColor() == BallColor.BLUE) {
                allBlueBalls--;
            }
            if(ball.getBallColor() == BallColor.YELLOW) {
                allYellowBalls--;
            }
        }
        // TODO: extract this Fallunterscheidung and add the white-ball-condition until switching gamestates
        // TODO: make this a boolean method which checks if all (colored) balls are on the table
        if(allYellowBalls == 0 && allBlueBalls == 0) {
            System.out.println("All colored balls are placed now");
            return true;
        }
        return false;
    }

    /**
     * checks if all colored balls (and the black one) are in a triangle-shape on the correct spot
     * @param balls all balls currently on the table
     * @return true if all colored balls (and the black one) are on their right position, false otherwise
     */
    private boolean placedTriangle(List<TrackingProcessingApi.Ball> balls){
        for(TrackingProcessingApi.Ball ball : balls) {
            if(!(ball.getBallColor() == BallColor.WHITE)) {
                if (!isInsideTriangle(ball.getX(), ball.getY())) {
                    String placeBallsText = "Place the balls in the triangle";
                    MainApp.changeText(placeBallsText);
                    System.out.println(placeBallsText);
                    return false;
                }
            }
        }
        return true;
    }


    /**
     * checks for a ball, if it is in the triangle at the start
     * @param ballX x-coordinate of the ball
     * @param ballY y-coordinate of the ball
     * @return
     */
    private boolean isInsideTriangle(double ballX, double ballY) {
        final double x1 = 0.31;
        final double y1 = 0.48;
        final double x2 = 0.18;
        final double y2 = 0.35;
        final double x3 = 0.61;
        final double y3 = 0.18;
        // Fläche des gesamten Dreiecks
        double totalArea = 0.5 * Math.abs(x1 * (y2 - y3) + x2 * (y3 - y1) + x3 * (y1 - y2));

        // Flächen der drei Subdreiecke durch den gegebenen Punkt
        double area1 = 0.5 * Math.abs(ballX * (y1 - y2) + x1 * (y2 - ballY) + x2 * (ballY - y1));
        double area2 = 0.5 * Math.abs(ballX * (y2 - y3) + x2 * (y3 - ballY) + x3 * (ballY - y2));
        double area3 = 0.5 * Math.abs(ballX * (y3 - y1) + x3 * (y1 - ballY) + x1 * (ballY - y3));

        final double tolerance = 0.03;

        return Math.abs(totalArea  - (area1 + area2 + area3)) <= tolerance;

        // Überprüfe, ob die Summe der Teilflächen gleich der Gesamtfläche des Dreiecks ist
        //return totalArea == area1 + area2 + area3;
    }


    private boolean allBallsPlacedCorrectly(List<TrackingProcessingApi.Ball> balls) {
        if (allColoredBallsArePlaced(balls) && placedTriangle(balls) && checkWhiteBallPosition(balls) && checkBlackBallPosition(balls)){
            MainApp.changeText("");
            return true;
        }
        return false;
    }

    public void setPlayerNames(String player1Name, String player2Name) {
        player1.setPlayerName(player1Name);
        player2.setPlayerName(player2Name);
    }

    /**
     * Nearest Neighbor Algorithm -> finds current ball in the previousBall list
     * @param ball current Ball in balllist
     * @return current Ball with previous x- and y-coordinates
     */
    public TrackingProcessingApi.Ball findNearestNeighbor(TrackingProcessingApi.Ball ball) {
        double minDistance = Double.MAX_VALUE;
        TrackingProcessingApi.Ball nearestNeighbor = null;
        for (TrackingProcessingApi.Ball neighbor : previousBalls) {
            Point2D ballCoordinates = new Point2D(ball.getX(), ball.getY());
            double distance = ballCoordinates.distance(neighbor.getX(), neighbor.getY());
            if (distance < minDistance) {
                minDistance = distance;
                nearestNeighbor = neighbor;
            }
        }

        //System.out.println("Distanz: " + minDistance);
        return nearestNeighbor;
    }


    /**
     * Checks if the balls are moving
     * @param balls the list of balls on the table transferred by protobuf
     * @return true when a ball is moving, false when no ball is moving
     */
    private boolean ballsAreMoving(List<TrackingProcessingApi.Ball> balls){
            double tolerance = 0.025;
            for (TrackingProcessingApi.Ball ball : balls) {
                TrackingProcessingApi.Ball previousCurrentBall = findNearestNeighbor(ball);
                Point2D ballCoordinates = new Point2D(ball.getX(), ball.getY());
                double distance = ballCoordinates.distance(previousCurrentBall.getX(), previousCurrentBall.getY());
                //if(Math.abs(ball.getX() - previousCurrentBall.getX()) >= xTolerance && Math.abs(ball.getY() - previousCurrentBall.getY()) >= yTolerance)
                if (distance >= tolerance) {
                    //System.out.println("Balls are moving");
                    gameState = EnumGameState.BALLMOVING;
                    ballsMoving = true;
                    if(firstShot)
                        checkLegalBreakShot(balls);
                    afterBallsMoved = true;
                    return true;
                }
            }
            //System.out.println("NOT moving");
            gameState = EnumGameState.BALLSTANDING;
            updatePreviousBalls(currentBalls);
            return false;
    }

    /**
     * Saves protobuf balls in the list "previousBalls"
     * @param balls the list of balls on the table transferred by protobuf
     */
    private void updatePreviousBalls(List<TrackingProcessingApi.Ball> balls) {
            previousBalls.clear();
            for (var ball : balls) {
                previousBalls.add(ball);
            }

    }

    /**
     * checks break-in (first shot) was legal -> either by pocketed ball or all edges got touched by a ball
     * @param balls -> protobuf ball list for checking coordinates
     * set legal shot to true if at least 3 balls touched an edge
     */
    private void checkLegalBreakShot(List<TrackingProcessingApi.Ball> balls) {
        // edge tolerance
        final double edgeTolerance = 0.02;

        for(TrackingProcessingApi.Ball ball : balls) {
            double x = ball.getX();
            double y = ball.getY();

            if(0.93 >= y - edgeTolerance && y + edgeTolerance >= 0.08) {
                // edge pocket 5 & 2
                if (x - edgeTolerance <= 0.02) {
                    ballsTouchEdgesCount++;
                } else if (x + edgeTolerance >= 0.97) {
                    // edge pocket 3 & 0
                    ballsTouchEdgesCount++;
                }
            } else if(y - edgeTolerance <= 0.02) {
                // edge pocket 2 & 1
                if (x >= 0.04 && x - edgeTolerance <= 0.46) {
                    ballsTouchEdgesCount++;
                } else if (x >= 0.53 && x - edgeTolerance <= 0.96) {
                    // edge pocket 1 & 0
                    ballsTouchEdgesCount++;
                }
            } else if(y + edgeTolerance >= 0.96) {
                // edge pocket 5 & 4
                if (x >= 0.04 && x - edgeTolerance <= 0.46) {
                    ballsTouchEdgesCount++;
                } else if (x >= 0.53 && x - edgeTolerance <= 0.96) {
                    // edge pocket 4 & 3
                    ballsTouchEdgesCount++;
                }
            }
        }
        legalBreakShot = ballsTouchEdgesCount >= 3;
        System.out.println("Balls touching edge: " + ballsTouchEdgesCount);
    }
}
