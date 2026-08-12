package org.processingFrontendAPI.Connection;

import com.google.gson.Gson;
import com.google.gson.GsonBuilder;

import java.io.IOException;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.SocketException;

public class UDPServer extends ToFrontendConnection{
    private final DatagramSocket socket;

    public UDPServer() throws SocketException {
        System.out.println("Using UDP Connection");
        socket = new DatagramSocket();
        gson = new GsonBuilder().create();
        System.out.println("Server created on Port: "+socket.getLocalPort());
    }

    /**
     * Send out the passed EventList by UDP
     */
    @Override
    public void sendCurrentEventList() {
        byte[] buf = getEventListAsJson().getBytes();
        DatagramPacket packet;
        try {
            packet = new DatagramPacket(buf, 0, buf.length, CLIENT_ADDRESS, CLIENT_PORT);
            //We will need to test if this works under stress
            Thread sendThread = new Thread(() -> {
                try {
                    socket.send(packet);
                    System.out.println("To frontend: ");
                    System.out.println(getEventListAsJson());
                } catch (IOException e) {
                    throw new RuntimeException(e);
                }
            });
            sendThread.start();
        } catch (Exception e) {
            System.out.println(e.getMessage());
        }
    }
}