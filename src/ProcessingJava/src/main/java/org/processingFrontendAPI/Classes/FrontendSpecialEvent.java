package org.processingFrontendAPI.Classes;

import org.processingFrontendAPI.EnumManager.EnumEvent;

import java.util.ArrayList;

public class FrontendSpecialEvent {
    double x = 0.0;
    double y = 0.0;

    EnumEvent event;

    ArrayList<String> data;

    public FrontendSpecialEvent(double x, double y, EnumEvent event){
        this.x = x;
        this.y = y;
        this.event = event;
        this.data = new ArrayList<>();
    }

    public FrontendSpecialEvent(EnumEvent event){
        this.event = event;
        this.data = new ArrayList<>();
    }
    
    public FrontendSpecialEvent(EnumEvent event, ArrayList<String> data){
        this.event = event;
        this.data = data;
    }

    public FrontendSpecialEvent(double x, double y, EnumEvent event, ArrayList<String> data){
        this.x = x;
        this.y = y;
        this.event = event;
        this.data = data;
    }
}
