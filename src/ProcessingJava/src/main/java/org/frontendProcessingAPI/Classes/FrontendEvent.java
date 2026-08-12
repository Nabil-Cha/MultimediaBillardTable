package org.frontendProcessingAPI.Classes;

import org.frontendProcessingAPI.EnumManager.EnumEvent;

import java.util.ArrayList;

/**
 * This class describes an Event as sent from the Frontend to Processing
 * <p>
 * DO NOT ADD OR REMOVE VARIABLES OR CHANGE THEIR TYPES OR NAMES
 * (Unless you notify the frontend team and update the example json in src/API/frontend_processing.json)
 */
public class FrontendEvent {
    ArrayList<String> optionalData = new ArrayList<>();
    EnumEvent event = EnumEvent.UNSET;

    public FrontendEvent(ArrayList<String> data, EnumEvent event){
        optionalData = data;
        this.event = event;
    }

    public String print(){
        return optionalData.toString() + " " + event;
    }

    public ArrayList<String> getOptionalData() {
        return optionalData;
    }

    public EnumEvent getEvent() {
        return event;
    }
}
