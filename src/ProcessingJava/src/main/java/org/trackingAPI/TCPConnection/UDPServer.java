package org.trackingAPI.TCPConnection;

import org.trackingAPI.Classes.Frame;

import java.io.IOException;
import java.net.*;

/**
 * Server that sends out the current frame as often as possible.
 * Simply create on with the Constructor and then start sending packages with the send() function
 * No connection is needed since we're using UDP
 */
public class UDPServer{
    private static final int ClientPort = 8002;
    private final DatagramSocket socket;

    public UDPServer() throws SocketException {
        socket = new DatagramSocket();
        System.out.println("Server created on Port: "+socket.getLocalPort());
    }

    /**
     * Send out the passed frame by UDP
     */
    public void send(Frame currentFrame) {
        byte[] buf = currentFrame.transformToProto().toByteArray();
        DatagramPacket packet;
        System.out.println("Sending out Packet of Size "+buf.length);
        try {
            packet = new DatagramPacket(buf, 0, buf.length, InetAddress.getLocalHost(), ClientPort);
            //We will need to test if this works under stress
            Thread sendThread = new Thread(() -> {
                try {
                    socket.send(packet);
                } catch (IOException e) {
                    throw new RuntimeException(e);
                }
            });
            sendThread.start();
            //socket.send(packet);
        } catch (Exception e) {
            System.out.println(e.getMessage());
        }
    }


}

