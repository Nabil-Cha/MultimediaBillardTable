package org.trackingAPI.TCPConnection;

import org.trackingAPI.Classes.Frame;
import org.trackingAPI.proto.Tracking_Processing_API;

import java.io.*;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.SocketException;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.concurrent.BlockingQueue;

/**
 * The Client that receives the frames. In our Case the Processing Part.
 * Simply create one with the Constructor and call the start() method. A new Thread will be created to receive Packets
 * Call the getCurrentFrame function to receive the most current frame
 */
public class UDPClient extends Thread{
    private static final int ClientPort = 8002;
    private DatagramSocket socket;
    public boolean WRITE_TO_FILE;
    private FileOutputStream myOutputStream;
    private BlockingQueue<Frame> frameQueue;
    private Tracking_Processing_API.Frame lastFrame;

    /**
     * Constructor for a Client to read from the socket and write to a file
     */
    public UDPClient(String filePath, boolean write){
        WRITE_TO_FILE = write;
        lastFrame = null;
        try {
            File myFile = new File(filePath);
            myFile.createNewFile();
            myOutputStream = new FileOutputStream(myFile);
        } catch (IOException e) {
            System.out.println("An error occurred opening the file.");
            e.printStackTrace();
        }
    }

    /**
     * Constructor for a Client to read from the socket and pass into a queue
     * @param queue The queue to pass frames to the parent process
     */
    public UDPClient(BlockingQueue<Frame> queue){
        WRITE_TO_FILE = false;
        frameQueue = queue;
        lastFrame = null;
    }

    /**
     * Opens the Socket and either starts writing to the file or writing to the queue
     */
    public void run(){
        try {
            socket = new DatagramSocket(ClientPort);
            System.out.println("Client listening on Port "+ClientPort);
        } catch (SocketException e) {
            throw new RuntimeException(e);
        }
        if(WRITE_TO_FILE){
            System.out.println("Writing to the given File");
            writingToFile();
        }
        else{
            System.out.println("Writing to the queue");
            writingToQueue();
        }
    }

    /**
     * Keeps writing the received frames to the file.
     * Wont stop until process is interrupted
     */
    private void writingToFile(){
        while(true) {
            try {
                byte[] receiveBuffer = new byte[3000];
                DatagramPacket receivePacket = new DatagramPacket(receiveBuffer, 0, receiveBuffer.length);
                socket.receive(receivePacket);
                System.out.println("Received Package");
                byte[] data = Arrays.copyOfRange(receivePacket.getData(), 0, receivePacket.getLength());
                lastFrame = Tracking_Processing_API.Frame.parseFrom(data);

                myOutputStream.write(lastFrame.toByteArray());
                myOutputStream.write("endOfFrame".getBytes(StandardCharsets.UTF_8));
                System.out.println("Wrote frame to File: ");

            } catch (IOException e) {
                System.out.println(e.getMessage());
            }
        }
    }

    /**
     * Keeps writing the received frames to the queue.
     * Wont stop until process is interrupted
     */
    private void writingToQueue(){
        while(true) {
            try {
                byte[] receiveBuffer = new byte[3000];
                DatagramPacket receivePacket = new DatagramPacket(receiveBuffer, 0, receiveBuffer.length);
                socket.receive(receivePacket);
                System.out.println("Received Package");
                byte[] data = Arrays.copyOfRange(receivePacket.getData(), 0, receivePacket.getLength());
                Tracking_Processing_API.Frame newFrame = Tracking_Processing_API.Frame.parseFrom(data);
                lastFrame = newFrame;

                frameQueue.put(new Frame(newFrame));

            } catch (IOException e) {
                System.out.println(e.getMessage());
            } catch (InterruptedException e) {
                throw new RuntimeException(e);
            }
        }
    }
}
