package org.processingFrontendAPI;

import com.google.gson.Gson;
import com.google.gson.GsonBuilder;
import org.processingFrontendAPI.Classes.FrontendBall;
import org.processingFrontendAPI.Classes.FrontendCueStick;
import org.processingFrontendAPI.Classes.FrontendEventList;
import org.processingFrontendAPI.Classes.FrontendSpecialEvent;
import org.processingFrontendAPI.Connection.UDPServer;
import org.processingFrontendAPI.EnumManager.EnumColor;
import org.processingFrontendAPI.EnumManager.EnumEvent;
import org.processingFrontendAPI.EnumManager.EnumTeam;

import java.net.SocketException;

public class Main {
    public static void main(String[] args) {
        System.out.println("Hello world!");

        Gson gson = new GsonBuilder().setPrettyPrinting().create();




        try {
            UDPServer server = new UDPServer();
            server.newFrontendEventList();
            createTestObject(server);
            server.sendCurrentEventList();
        } catch (SocketException e) {
            throw new RuntimeException(e);
        }

    }

    public static void createTestObject(UDPServer server){
        server.addEvent(new FrontendSpecialEvent(0.1,0.4, EnumEvent.OWN_BALL_SCORED));
        server.addBall(new FrontendBall(0.5,0.5, EnumColor.RED, EnumTeam.HALF));
        server.addBall(new FrontendBall(0.3,0.3));
        server.setCueStick(new FrontendCueStick(0.1,0.1,0.2,0.2));
    }
}
