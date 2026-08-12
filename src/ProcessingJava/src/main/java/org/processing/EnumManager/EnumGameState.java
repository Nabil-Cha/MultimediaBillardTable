package org.processing.EnumManager;

/**
 * This Enum contains different states in which the game logic can be
 */
public enum EnumGameState {
    /**
     * -> Game preparations are not done yet (e.g. balls on the right positions)
     */
    GAMEPREPARATION,

    /**
     * -> Game begins contains code for setting the color of each player depending on pocketed color
     */
    GAMEBEGIN,

    /**
     * -> when the ball is pocketed before the team colors were assigned
     */
    PLACINGWHITEBALL_EARLYGAME,

    /**
     * -> Game is in progress, it's not over yet
     */
    GAMEINPROGRESS,

    /**
     * -> Balls are moving
     */
    BALLMOVING,

    /**
     * -> Balls are not moving
     */
    BALLSTANDING,

    /**
     * -> Game has already started, but player needs to place the ball on the table
     */
    PLACINGWHITEBALL,


    /**
     * -> Game is over because the black ball was pocketed
     */
    GAMEOVER

}
