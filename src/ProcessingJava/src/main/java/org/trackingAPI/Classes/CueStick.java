package org.trackingAPI.Classes;

import org.trackingAPI.EnumManager.EnumBallType;
import org.trackingAPI.EnumManager.EnumConverter;
import org.trackingAPI.proto.Tracking_Processing_API;

/**
 * Represents the CueStick.
 * Can be created from or converted to its proto representation.
 */
public class CueStick {
      /*
        You may add any Variables and / or functions that you want.
        But notice, that ONLY the Attributes in the below section will be sent and received over the API.
     */

    //Add your own attributes / functions here


    /**
     * Create a new Cue stickk from given parameters. Should only be used on the sending side.
     * @param sourcePoint The point where the stick is furthest from the table
     * @param tablePoint The point where the stick is closest to the table
     * @param isVisible
     * @param hasTouched
     * @param touchedBallType
     */
    public CueStick(RelativeCoordinates sourcePoint, RelativeCoordinates tablePoint, boolean isVisible, boolean hasTouched, EnumBallType touchedBallType) {
        this.sourcePoint = sourcePoint;
        this.tablePoint = tablePoint;
        this.isVisible = isVisible;
        this.hasTouched = hasTouched;
        this.touchedBallType = touchedBallType;
    }






    /*
        These are the attributes that are sent and received over the proto Inferface and the functions used to do so

        DO NOT CHANGE THIS PART
        Changing these functions and attributes will most likely also require changes in the .proto file as well as the other classes
        ONLY change if you actually know what you are doing
     */
    /**
     * The point where the stick is furthest from the table
     */
    public RelativeCoordinates sourcePoint;
    /**
     * The point where the stick is closest to the table
     */
    public RelativeCoordinates tablePoint;
    /**
     * Tells if tracking has recognized a stick
     */
    public boolean isVisible;
    /**
     * Tells if the stick has touched a ball in this frame
     */
    public boolean hasTouched;
    /**
     * The type of the ball the stick has touched this frame
     */
    public EnumBallType touchedBallType;

    /**
     * Create a cue stick from its proto representation. Should be used on the receiving side.
     * @param proto The proto representation of the same stick.
     */
    public CueStick(Tracking_Processing_API.TrackingCueStick proto){
        this.sourcePoint = new RelativeCoordinates(proto.getSourcePoint());
        this.tablePoint = new RelativeCoordinates(proto.getTablePoint());
        this.isVisible = proto.getIsVisible();
        this.hasTouched = proto.getHasTouched();
        this.touchedBallType = EnumConverter.teamEnum(proto.getTouchedBallType());
    }

    /**
     * Transforms this object to a proto object
     * @return A proto object with the same values
     */
    public Tracking_Processing_API.TrackingCueStick transformToProto(){
        return Tracking_Processing_API.TrackingCueStick.newBuilder()
                .setSourcePoint(sourcePoint.transformToProto())
                .setTablePoint(tablePoint.transformToProto())
                .setIsVisible(isVisible)
                .setHasTouched(hasTouched)
                .setTouchedBallType(EnumConverter.teamEnum(touchedBallType))
                .build();
    }
}
