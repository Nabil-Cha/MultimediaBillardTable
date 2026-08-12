package org.frontendProcessingAPI.Connection;

import com.google.gson.Gson;
import org.frontendProcessingAPI.Classes.FrontendEvent;

import java.io.IOException;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.SocketException;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.concurrent.BlockingQueue;

public class UDPClient extends Thread{
    private static final int CLIENTPORT = 8004;
    private DatagramSocket socket;
    private final BlockingQueue<FrontendEvent> eventQueue;

    private final Gson gson;

    public UDPClient(BlockingQueue<FrontendEvent> queue){
        this.eventQueue = queue;
        gson = new Gson();
    }

    public void run() {
        try {
            socket = new DatagramSocket(CLIENTPORT);
            System.out.println("Event Client listening on Port "+CLIENTPORT);
        } catch (SocketException e) {
            throw new RuntimeException(e);
        }

        while (true){
            try {
                byte[] receiveBuffer = new byte[3000];
                DatagramPacket receivePacket = new DatagramPacket(receiveBuffer, 0, receiveBuffer.length);
                socket.receive(receivePacket);
                byte[] data = Arrays.copyOfRange(receivePacket.getData(), 0, receivePacket.getLength());
                String jsonString = new String(data,StandardCharsets.UTF_8);

                eventQueue.put(gson.fromJson(jsonString, FrontendEvent.class));
                System.out.println("Wrote Event to queue");

            } catch (IOException e) {
                System.out.println(e.getMessage());
            } catch (InterruptedException e) {
                throw new RuntimeException(e);
            }
        }
    }
}
