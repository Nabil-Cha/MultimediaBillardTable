package org.processingFrontendAPI.Classes;

import com.google.gson.Gson;

import java.util.ArrayList;

/**
 * This class describes a List of Events as sent from the Processing to Frontend
 * <p>
 * DO NOT ADD OR REMOVE VARIABLES OR CHANGE THEIR TYPES OR NAMES
 * (Unless you notify the frontend team and update the example json in src/API/processing_frontend.json)
 */
public class FrontendEventList {
    ArrayList<FrontendBall> balls = null;
    ArrayList<FrontendSpecialEvent> events = null;
    FrontendCueStick cue = null;


    public FrontendEventList(ArrayList<FrontendBall> balls, ArrayList<FrontendSpecialEvent> events, FrontendCueStick cue) {
        this.balls = balls;
        this.events = events;
        this.cue = cue;
    }

    public FrontendEventList(){
        this.balls = new ArrayList<FrontendBall>();
        this.events = new ArrayList<FrontendSpecialEvent>();
        this.cue = null;
    }

    public void addBall(FrontendBall ball){
        balls.add(ball);
    }

    public void addEvent(FrontendSpecialEvent event){
        events.add(event);
    }

    public void setCueStick(FrontendCueStick cue){
        this.cue = cue;
    }

    public String toJsonString(Gson gson){
        return gson.toJson(this);
    }

}
