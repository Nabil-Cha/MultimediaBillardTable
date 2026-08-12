package org.trackingAPI.EnumManager;

import org.trackingAPI.proto.Tracking_Processing_API;

public class EnumConverter {
    public static EnumBallType teamEnum(Tracking_Processing_API.TrackingBallTeamEnum protoEnum){
        switch (protoEnum) {
            case FullTeam -> {
                return EnumBallType.FULL;
            }
            case HalfTeam -> {
                return EnumBallType.HALF;
            }
            case BlackTeam -> {
                return EnumBallType.BLACK;
            }
            case WhiteTeam -> {
                return EnumBallType.WHITE;
            }
            default -> {
                return EnumBallType.BLACK;
            }
        }
    }
    public static Tracking_Processing_API.TrackingBallTeamEnum teamEnum(EnumBallType protoEnum){
        switch (protoEnum) {
            case FULL -> {
                return Tracking_Processing_API.TrackingBallTeamEnum.FullTeam;
            }
            case HALF -> {
                return Tracking_Processing_API.TrackingBallTeamEnum.HalfTeam;
            }
            case BLACK -> {
                return Tracking_Processing_API.TrackingBallTeamEnum.BlackTeam;
            }
            case WHITE -> {
                return Tracking_Processing_API.TrackingBallTeamEnum.WhiteTeam;
            }
            default -> {
                return Tracking_Processing_API.TrackingBallTeamEnum.BlackTeam;
            }
        }
    }

    public static EnumColor colorEnum(Tracking_Processing_API.TrackingBallColorEnum protoEnum){
        switch (protoEnum) {
            case WhiteColor -> {
                return EnumColor.WHITE;
            }
            case YellowColor -> {
                return EnumColor.YELLOW;
            }
            case BlueColor -> {
                return EnumColor.BLUE;
            }
            case RedColor -> {
                return EnumColor.RED;
            }
            case PurpleColor -> {
                return EnumColor.PURPLE;
            }
            case OrangeColor -> {
                return EnumColor.ORANGE;
            }
            case GreenColor -> {
                return EnumColor.GREEN;
            }
            case MaroonColor -> {
                return EnumColor.MAROON;
            }
            case BlackColor -> {
                return EnumColor.BLACK;
            }
            default -> {
                return EnumColor.BLACK;
            }
        }
    }
    public static Tracking_Processing_API.TrackingBallColorEnum colorEnum(EnumColor protoEnum){
        switch (protoEnum) {
            case WHITE -> {
                return Tracking_Processing_API.TrackingBallColorEnum.WhiteColor;
            }
            case YELLOW -> {
                return Tracking_Processing_API.TrackingBallColorEnum.YellowColor;
            }
            case BLUE -> {
                return Tracking_Processing_API.TrackingBallColorEnum.BlueColor;
            }
            case RED -> {
                return Tracking_Processing_API.TrackingBallColorEnum.RedColor;
            }
            case PURPLE -> {
                return Tracking_Processing_API.TrackingBallColorEnum.PurpleColor;
            }
            case ORANGE -> {
                return Tracking_Processing_API.TrackingBallColorEnum.OrangeColor;
            }
            case GREEN -> {
                return Tracking_Processing_API.TrackingBallColorEnum.GreenColor;
            }
            case MAROON -> {
                return Tracking_Processing_API.TrackingBallColorEnum.MaroonColor;
            }
            case BLACK -> {
                return Tracking_Processing_API.TrackingBallColorEnum.BlackColor;
            }
            default -> {
                return Tracking_Processing_API.TrackingBallColorEnum.BlackColor;
            }
        }
    }

    public static EnumPocket pocketEnum(Tracking_Processing_API.TrackingPocketEnum protoEnum){
        switch (protoEnum) {
            case TopLeft -> {
                return EnumPocket.TOPLEFT;
            }
            case TopMid -> {
                return EnumPocket.TOPMID;
            }
            case TopRight -> {
                return EnumPocket.TOPRIGHT;
            }
            case BottomLeft -> {
                return EnumPocket.BOTTOMLEFT;
            }
            case BottomMid -> {
                return EnumPocket.BOTTOMMID;
            }
            case BottomRight -> {
                return EnumPocket.BOTTOMRIGHT;
            }
            default -> {
                return EnumPocket.BOTTOMMID;
            }
        }
    }
    public static Tracking_Processing_API.TrackingPocketEnum pocketEnum(EnumPocket protoEnum){
        switch (protoEnum) {
            case TOPLEFT -> {
                return Tracking_Processing_API.TrackingPocketEnum.TopLeft;
            }
            case TOPMID -> {
                return Tracking_Processing_API.TrackingPocketEnum.TopMid;
            }
            case TOPRIGHT -> {
                return Tracking_Processing_API.TrackingPocketEnum.TopRight;
            }
            case BOTTOMLEFT -> {
                return Tracking_Processing_API.TrackingPocketEnum.BottomLeft;
            }
            case BOTTOMMID -> {
                return Tracking_Processing_API.TrackingPocketEnum.BottomMid;
            }
            case BOTTOMRIGHT -> {
                return Tracking_Processing_API.TrackingPocketEnum.BottomRight;
            }
            default -> {
                return Tracking_Processing_API.TrackingPocketEnum.BottomMid;
            }
        }
    }
}
