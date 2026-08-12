package org.processingFrontendAPI.EnumManager;

import org.trackingAPI.EnumManager.EnumBallType;

public class EnumConverter {
    public static EnumColor ballColorConverter(org.trackingAPI.EnumManager.EnumColor oldColor){
        switch (oldColor){
            case WHITE -> {
                return EnumColor.WHITE;
            }
            case YELLOW -> {
                return EnumColor.YELLOW;
            }
            case BLUE -> {
                return EnumColor.BLUE;
            }
            case RED -> {
                return EnumColor.RED;
            }
            case PURPLE -> {
                return EnumColor.PURPLE;
            }
            case ORANGE -> {
                return EnumColor.ORANGE;
            }
            case GREEN -> {
                return EnumColor.GREEN;
            }
            case MAROON -> {
                return EnumColor.MAROON;
            }
            case BLACK -> {
                return EnumColor.BLACK;
            }
        }
        return EnumColor.UNSET;
    }
    public static org.trackingAPI.EnumManager.EnumColor ballColorConverter(EnumColor oldColor){
        switch (oldColor){
            case UNSET -> {
                return null;
            }
            case WHITE -> {
                return org.trackingAPI.EnumManager.EnumColor.WHITE;
            }
            case YELLOW -> {
                return org.trackingAPI.EnumManager.EnumColor.YELLOW;
            }
            case BLUE -> {
                return org.trackingAPI.EnumManager.EnumColor.BLUE;
            }
            case RED -> {
                return org.trackingAPI.EnumManager.EnumColor.RED;
            }
            case PURPLE -> {
                return org.trackingAPI.EnumManager.EnumColor.PURPLE;
            }
            case ORANGE -> {
                return org.trackingAPI.EnumManager.EnumColor.ORANGE;
            }
            case GREEN -> {
                return org.trackingAPI.EnumManager.EnumColor.GREEN;
            }
            case MAROON -> {
                return org.trackingAPI.EnumManager.EnumColor.MAROON;
            }
            case BLACK -> {
                return org.trackingAPI.EnumManager.EnumColor.BLACK;
            }
        }
        return null;
    }

    public static EnumTeam teamConverter(EnumBallType oldTeam){
        switch (oldTeam){
            case UNDEFINED -> {
                return EnumTeam.UNSET;
            }
            case FULL -> {
                return EnumTeam.FULL;
            }
            case HALF -> {
                return EnumTeam.HALF;
            }
            case BLACK -> {
                return EnumTeam.BLACK;
            }
            case WHITE -> {
                return EnumTeam.WHITE;
            }
        }
        return null;
    }
    public static EnumBallType teamConverter(EnumTeam oldTeam){
        switch (oldTeam){
            case UNSET -> {
                return EnumBallType.UNDEFINED;
            }
            case FULL -> {
                return EnumBallType.FULL;
            }
            case HALF -> {
                return EnumBallType.HALF;
            }
            case BLACK -> {
                return EnumBallType.BLACK;
            }
            case WHITE -> {
                return EnumBallType.WHITE;
            }
        }
        return EnumBallType.UNDEFINED;
    }
}
