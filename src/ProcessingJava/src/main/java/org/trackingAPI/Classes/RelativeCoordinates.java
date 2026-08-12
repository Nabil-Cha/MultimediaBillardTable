package org.trackingAPI.Classes;

import org.trackingAPI.proto.Tracking_Processing_API;

/**
 * Relative Coordinates to represent a balls position on the table. Values are between 0 and 1.
 * Can be created from and converted to its proto representation.
 */
public class RelativeCoordinates {
     /*
        You may add any Variables and / or functions that you want.
        But notice, that ONLY the Attributes in the below section will be sent and received over the API.
     */

    //Add your own attributes / functions here

    /**
     * Create a now Coordinate object. Should be used on the sending side.
     * @param x
     * @param y
     */
    public RelativeCoordinates(double x, double y){
        this.x = x;
        this.y = y;
    }






    /*
        These are the attributes that are sent and received over the proto Inferface and the functions used to do so

        DO NOT CHANGE THIS PART
        Changing these functions and attributes will most likely also require changes in the .proto file as well as the other classes
        ONLY change if you actually know what you are doing
     */
    public double x;
    public double y;

    /**
     * Create a new Object from its proto representation. Should be used on the receiving side.
     * @param proto The proto object
     */
    public RelativeCoordinates(Tracking_Processing_API.RelativeTrackingCoordinates proto){
        this.x = proto.getX();
        this.y = proto.getY();
    }
    /**
     * Transforms this object to a proto TrackingCoordinates Object
     * @return the created proto Coordinates
     */
    public Tracking_Processing_API.RelativeTrackingCoordinates transformToProto(){
        return Tracking_Processing_API.RelativeTrackingCoordinates.newBuilder().setX(this.x).setY(this.y).build();
    }
}
