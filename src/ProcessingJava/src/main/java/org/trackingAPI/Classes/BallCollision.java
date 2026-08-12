package org.trackingAPI.Classes;

import org.trackingAPI.proto.Tracking_Processing_API;

/**
 * Represents a ball Collision between two balls.
 * Is created from and can be converted to the corresponding proto class
 */
public class BallCollision {
    /*
        You may add any Variables and / or functions that you want.
        But notice, that ONLY the Attributes in the below section will be sent and received over the API.
     */

    //Add your own attributes / functions here

    /**
     * Creating a Ball collision from two balls. Should only be used on the sending side.
     * @param ball1
     * @param ball2
     * @see Ball
     */
    public BallCollision(Ball ball1, Ball ball2) {
        this.collidedBall1 = ball1;
        this.collidedBall2 = ball2;
    }

    /**
     * Calculates the collisions X coordinate by averaging the two balls coordinates.
     * @return The Collisions X position as relative coordinate
     */
    public double getBallCollisionCoordinatesX(){
        return (this.collidedBall1.ballPosition.x + this.collidedBall2.ballPosition.x) / 2;
    }
    /**
     * Calculates the collisions Y coordinate by averaging the two balls coordinates.
     * @return The Collisions Y position as relative coordinate
     */
    public double getBallCollisionCoordinatesY(){
        return (this.collidedBall1.ballPosition.y + this.collidedBall2.ballPosition.y) / 2;
    }

    /*
        These are the attributes that are sent and received over the proto Inferface and the functions used to do so

        DO NOT CHANGE THIS PART
        Changing these functions and attributes will most likely also require changes in the .proto file as well as the other classes
        ONLY change if you actually know what you are doing
     */
    /**
     * One of the collided Balls
     */
    public Ball collidedBall1;
    /**
     * One of the collided Balls
     */
    public Ball collidedBall2;

    /**
     * Constructor to create a Ball collision from its proto class.
     * Should only be used on the receiving side.
     * @param proto The received proto ballCollision
     */
    public BallCollision(Tracking_Processing_API.TrackingBallCollision proto){
        this.collidedBall1 = new Ball(proto.getCollidedBall1());
        this.collidedBall2 = new Ball(proto.getCollidedBall2());
    }

    /**
     * Transform the object to its proto representation.
     * @return A Proto Collision Object containing the same information
     */
    public Tracking_Processing_API.TrackingBallCollision transformToProto(){
        return Tracking_Processing_API.TrackingBallCollision.newBuilder()
                .setCollidedBall1(collidedBall1.transformToProto())
                .setCollidedBall2(collidedBall2.transformToProto())
                .build();
    }
}
