package org.trackingAPI.Classes;

import org.trackingAPI.EnumManager.EnumConverter;
import org.trackingAPI.EnumManager.EnumPocket;
import org.trackingAPI.proto.Tracking_Processing_API;

public class PocketEvent {
    /*
        You may add any Variables and / or functions that you want.
        But notice, that ONLY the Attributes in the below section will be sent and received over the API.
     */

    //Add your own attributes / functions here

    public PocketEvent(Ball pocketedBall, EnumPocket pocket) {
        this.pocketedBall = pocketedBall;
        this.pocket = pocket;
    }

    public double getPocketCoordinateX(){
        return switch (this.pocket) {
            case TOPLEFT, BOTTOMLEFT -> 0;
            case BOTTOMMID, TOPMID -> 0.5;
            case BOTTOMRIGHT, TOPRIGHT -> 1;
            case UNDEFINED -> -1;
        };
    }

    public double getPocketCoordinateY(){
        return switch (this.pocket) {
            case TOPLEFT, TOPMID, TOPRIGHT -> 0;
            case BOTTOMLEFT, BOTTOMMID, BOTTOMRIGHT -> 1;
            case UNDEFINED -> -1;
        };
    }






    /*
        These are the attributes that are sent and received over the proto Inferface and the functions used to do so

        DO NOT CHANGE THIS PART
        Changing these functions and attributes will most likely also require changes in the .proto file as well as the other classes
        ONLY change if you actually know what you are doing
     */
    public Ball pocketedBall;
    public EnumPocket pocket;
    public PocketEvent(Tracking_Processing_API.TrackingPocketEvent proto){
        this.pocketedBall = new Ball(proto.getPocketedBall());
        this.pocket = EnumConverter.pocketEnum(proto.getPocket());
    }
    public Tracking_Processing_API.TrackingPocketEvent transformToProto(){
        return Tracking_Processing_API.TrackingPocketEvent.newBuilder()
                .setPocket(EnumConverter.pocketEnum(this.pocket))
                .setPocketedBall(pocketedBall.transformToProto())
                .build();
    }
}
