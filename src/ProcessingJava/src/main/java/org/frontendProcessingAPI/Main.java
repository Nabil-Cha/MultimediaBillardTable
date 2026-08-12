package org.frontendProcessingAPI;

import com.google.gson.Gson;
import com.google.gson.GsonBuilder;
import org.frontendProcessingAPI.Classes.FrontendEvent;
import org.frontendProcessingAPI.EnumManager.EnumEvent;

import java.util.ArrayList;

public class Main {
    public static void main(String[] args) {
        Gson gsonBuilder = new GsonBuilder().setPrettyPrinting().create();

        ArrayList<String> myData = new ArrayList<String>();
        myData.add("Hello"); myData.add("There");
        FrontendEvent newEvent = new FrontendEvent(myData, EnumEvent.GAMESTART);
        String jsonString= gsonBuilder.toJson(newEvent);

        System.out.println("The Json String that would be sent: ");
        System.out.println(jsonString);

        FrontendEvent receivedEvent = gsonBuilder.fromJson(jsonString, FrontendEvent.class);

        System.out.println("The reconstructed Object:");
        System.out.println(receivedEvent.print());

    }
}
