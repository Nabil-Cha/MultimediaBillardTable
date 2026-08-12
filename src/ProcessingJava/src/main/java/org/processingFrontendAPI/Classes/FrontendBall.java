package org.processingFrontendAPI.Classes;

import org.processingFrontendAPI.EnumManager.EnumColor;
import org.processingFrontendAPI.EnumManager.EnumTeam;

public class FrontendBall {
    double x;
    double y;

    //Optional Values, are initia
    EnumColor color = EnumColor.UNSET;
    EnumTeam team = EnumTeam.UNSET;

    public FrontendBall(double x, double y){
        this.x = x;
        this.y = y;
    }

    public FrontendBall(double x, double y, EnumColor color, EnumTeam team){
        this.x = x;
        this.y = y;
        this.color = color;
        this.team = team;
    }
}
