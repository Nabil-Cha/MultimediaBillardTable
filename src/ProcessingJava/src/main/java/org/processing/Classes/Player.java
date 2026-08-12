package org.processing.Classes;
import org.trackingAPI.proto.TrackingProcessingApi.BallColor;
/**
 * The Player class represents a player in our billiard game.
 */
public class Player {

    /**
     * The name of the player
     */
    public String name;

    /**
     * Gets the number of matches this player has won
     * @return the number of matches this player has won
     */
    public int getMatchesWon() {
        return matchesWon;
    }

    /**
     * Counts how many matches this player has won
     */
    int matchesWon;

    /**
     * the number of remaining balls the player has to score
     */
    int remainingBalls;

    /*
     * The color of the player's balls
     */
    BallColor ballColor;

    /**
     * Constructor for the player class
     * @param name the player's name
     * ballColor the color of the player's balls
     */
    public Player(String name){
        remainingBalls = 7;
        matchesWon = 0;
        ballColor = BallColor.UNKNOWN;
        this.name = name;
    }

    /**
     * True when it's the player's turn, false otherwise
     */
    boolean isTurnPlayer;

    /**
     * gets the name of the player
     * @return the name of the player
     */
    public String getName() {
        return name;
    }

    /**
     * gets the number of remaining balls the player has to score
     * @return number of remaining balls the player has to score
     */
    public int getRemainingBalls() {
        return remainingBalls;
    }

    /**
     * sets the number of remaining balls the player has to score
     * @param remainingBalls number of remaining balls the player has to score
     */
    public void setRemainingBalls(int remainingBalls) {
        this.remainingBalls = remainingBalls;
    }

    /**
     * set the color for the balls the teams has to play with
     */
    public void setTeamBallColor(BallColor color) { this.ballColor = color; }

    /**
     * gets whether it is the player's turn or not
     * @return whether it is the player's turn(true) or not(false)
     */
    public boolean isTurnPlayer(){
        return this.isTurnPlayer;
    }

    /**
     * sets whether it is the player's turn or not
     * @param turn  whether it is the player's turn(true) or not(false)
     */
    public void setTurnPlayer(boolean turn){
        this.isTurnPlayer = turn;
    }

    /**
     * gets the color of the player's balls
     * @return the color of the player's balls
     */
    public BallColor getBallColor() {
        return this.ballColor;
    }

    /**
     * checks whether the player has already pocketed all of his balls and is allowed to pocket the black ball
     */
    public boolean blackBallAllowed(){
        if(remainingBalls == 0) {
            return true;
        }
        else{
            System.out.println("You weren't allowed to pocket the black ball.");
            return false;
        }
    }

    /**
     * After a player won a match, the number of won matches is increased
     */
    public void increaseWonMatches(){
        matchesWon++;
    }

    public void setPlayerName(String playerName) {
        name = playerName;
    }

    public String getPlayerName() {
        return name;
    }

}
