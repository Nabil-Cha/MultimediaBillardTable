package org.trackingAPI.Classes;

import org.trackingAPI.EnumManager.EnumColor;
import org.trackingAPI.EnumManager.EnumConverter;
import org.trackingAPI.EnumManager.EnumBallType;
import org.trackingAPI.proto.Tracking_Processing_API;

/**
 * Represents a single ball.
 * Can be created from or converted to its proto representation.
 */
public class Ball {
    /*
        You may add any Variables and / or functions that you want.
        But notice, that ONLY the Attributes in the below section will be sent and received over the API.
     */

    //Add your own attributes / functions here

    /**
     * Constructor to create a new ball. Should only be used on the sending side
     */
    public Ball(EnumColor ballColor, EnumBallType ballType, RelativeCoordinates ballPosition, RelativeCoordinates ballMovement, boolean onTable) {
        this.ballColor = ballColor;
        this.ballType = ballType;
        this.ballPosition = ballPosition;
        this.ballMovement = ballMovement;
        this.onTable = onTable;
    }

    /**
     * Calculates the movement distance of this ball through its movement coordinates.
     * @return The relative movement distance.
     */
    public double getMovementDistance(){
        double result = Math.sqrt( Math.pow(ballMovement.x, 2) + Math.pow(ballMovement.y, 2));
        if(!Double.isNaN(result))
            return result;
        return 0.0;
    }

    /*
        These are the attributes that are sent and received over the proto Inferface and the functions used to do so

        DO NOT CHANGE THIS PART
        Changing these functions and attributes will most likely also require changes in the .proto file as well as the other classes
        ONLY change if you actually know what you are doing
     */
    public EnumColor ballColor;
    public EnumBallType ballType;
    public RelativeCoordinates ballPosition;
    public RelativeCoordinates ballMovement;
    public boolean onTable;

    /**
     * Construct a ball object from its proto representation
     * @param protoBall The proto object of that ball
     */
    public Ball(Tracking_Processing_API.TrackingBall protoBall){
        this.ballColor = EnumConverter.colorEnum(protoBall.getBallColorEnum());
        this.ballType = EnumConverter.teamEnum(protoBall.getBallTeamEnum());
        this.ballPosition = new RelativeCoordinates(protoBall.getBallPosition());
        this.ballMovement = new RelativeCoordinates(protoBall.getBallMovement());
        this.onTable = protoBall.getOnTable();
    }

    /**
     * Transform this object to its proto representation
     * @return A proto ball object with the same values
     */
    public Tracking_Processing_API.TrackingBall transformToProto(){
        return Tracking_Processing_API.TrackingBall.newBuilder()
                .setBallColorEnum(EnumConverter.colorEnum(ballColor))
                .setBallTeamEnum(EnumConverter.teamEnum(ballType))
                .setBallPosition(ballPosition.transformToProto())
                .setBallMovement(ballMovement.transformToProto())
                .setOnTable(onTable)
                .build();
    }
}
