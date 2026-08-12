package org.trackingAPI.Classes;


import org.trackingAPI.EnumManager.EnumBallType;
import org.trackingAPI.EnumManager.EnumColor;
import org.trackingAPI.EnumManager.EnumConverter;
import org.trackingAPI.proto.Tracking_Processing_API;
import java.util.*;

public class Frame {
     /*
        You may add any Variables and / or functions that you want.
        But notice, that ONLY the Attributes in the below section will be sent and received over the API.
     */

    //Add your own attributes / functions here

    /**
     * Constructs an empty Frame Object to use. Should be used on the sending side.
     */
    public Frame(long FrameNr, ArrayList<Ball> ballList, ArrayList<Ball> wallCollisionList, ArrayList<BallCollision> ballCollisionsList,
                ArrayList<PocketEvent> pocketEventList, CueStick cueStick){
        this.frameNr = FrameNr;
        this.ballList = ballList;
        this.wallCollisionList = wallCollisionList;
        this.ballCollisionsList = ballCollisionsList;
        this.pocketEventList = pocketEventList;
        this.cueStick = cueStick;
    }

    /**
     * Gets a single specific ball from this frame.
     * @param color The Balls color
     * @param team The Balls team
     * @return The found ball object
     */
    public Ball getBallByColorTeam(EnumColor color, EnumBallType team){
        for (Ball ball:
             this.ballList) {
            if(ball.ballColor == color && ball.ballType == team)
                return ball;
        }
        return null;
    }





    /*
        These are the attributes that are sent and received over the proto Inferface and the functions used to do so

        DO NOT CHANGE THIS PART
        Changing these functions and attributes will most likely also require changes in the .proto file as well as the other classes
        ONLY change if you actually know what you are doing
     */
    public long frameNr;
    public ArrayList<Ball> ballList = new ArrayList<>();
    public ArrayList<Ball> wallCollisionList = new ArrayList<>();
    public ArrayList<BallCollision> ballCollisionsList = new ArrayList<>();
    public ArrayList<PocketEvent> pocketEventList = new ArrayList<>();
    public CueStick cueStick;
    /**
     * Constructs a Frame Object from a Frame message received over protobuf
     * @param sourceFrame The received proto Frame object
     */
    public Frame(Tracking_Processing_API.Frame sourceFrame){
        this.frameNr = sourceFrame.getFrameNr();

        //Filling Balls
        for (Tracking_Processing_API.TrackingBall oneBall:
             sourceFrame.getBallListList()) {
            ballList.add(new Ball(oneBall));
        }

        //Filling wall collision
        for (Tracking_Processing_API.TrackingBall oneBall:
             sourceFrame.getWallCollisionListList()) {
            wallCollisionList.add(new Ball(oneBall));
        }

        //Filling Ball collision
        for (Tracking_Processing_API.TrackingBallCollision oneCollison:
             sourceFrame.getBallCollisionListList()) {
            ballCollisionsList.add(new BallCollision(oneCollison));
        }

        //Filling Pocket Event
        for (Tracking_Processing_API.TrackingPocketEvent oneEvent:
                sourceFrame.getPocketEventListList()) {
            pocketEventList.add(new PocketEvent(oneEvent));
        }

        cueStick = new CueStick(sourceFrame.getCueStick());
    }
    /**
     * Transform the current state of this Frame Object to a protobuf frame
     * @return The constructed protobuf frame object
     */
    public Tracking_Processing_API.Frame transformToProto(){
        ArrayList<Tracking_Processing_API.TrackingBall> protoBalls = new ArrayList<>();
        for (Ball oneBall:
             ballList) {
            protoBalls.add(oneBall.transformToProto());
        }

        ArrayList<Tracking_Processing_API.TrackingBall> protoWallCollisions = new ArrayList<>();
        for (Ball oneBall:
             wallCollisionList) {
            protoWallCollisions.add(oneBall.transformToProto());
        }

        ArrayList<Tracking_Processing_API.TrackingBallCollision> protoBallCollisions = new ArrayList<>();
        for (BallCollision oneCollision:
             ballCollisionsList) {
            protoBallCollisions.add(oneCollision.transformToProto());
        }

        ArrayList<Tracking_Processing_API.TrackingPocketEvent> protoPocketEvents = new ArrayList<>();
        for (PocketEvent oneEvent :
            pocketEventList) {
            protoPocketEvents.add(oneEvent.transformToProto());
        }

        Tracking_Processing_API.TrackingCueStick protoCue = cueStick.transformToProto();

        return Tracking_Processing_API.Frame.newBuilder()
                .addAllBallList(protoBalls)
                .addAllWallCollisionList(protoWallCollisions)
                .addAllBallCollisionList(protoBallCollisions)
                .addAllPocketEventList(protoPocketEvents)
                .setCueStick(protoCue)
                .setFrameNr(this.frameNr)
                .build();
    }

}
