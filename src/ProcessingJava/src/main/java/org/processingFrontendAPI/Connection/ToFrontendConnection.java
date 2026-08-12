package org.processingFrontendAPI.Connection;

import com.corundumstudio.socketio.SocketIOServer;
import com.google.gson.Gson;
import org.processingFrontendAPI.Classes.FrontendBall;
import org.processingFrontendAPI.Classes.FrontendCueStick;
import org.processingFrontendAPI.Classes.FrontendEventList;
import org.processingFrontendAPI.Classes.FrontendSpecialEvent;

import java.net.InetAddress;
import java.net.UnknownHostException;


public abstract class ToFrontendConnection {
    protected static final int CLIENT_PORT = 8003;
    protected static final InetAddress CLIENT_ADDRESS;

    public SocketIOServer webServer = null;

    static {
        try {
            CLIENT_ADDRESS = InetAddress.getLocalHost();
        } catch (UnknownHostException e) {
            throw new RuntimeException(e);
        }
    }

    FrontendEventList currentFrameEventList = new FrontendEventList();
    Gson gson = new Gson();

    /**
     * Send out the passed EventList by UDP
     */
    public abstract void sendCurrentEventList();

    protected String getEventListAsJson(){
        return currentFrameEventList.toJsonString(gson);
    }

    public void newFrontendEventList(){
        this.currentFrameEventList = new FrontendEventList();
    }

    public void addBall(FrontendBall ball){currentFrameEventList.addBall(ball);}

    public void addEvent(FrontendSpecialEvent event){currentFrameEventList.addEvent(event);}

    public void setCueStick(FrontendCueStick cue){currentFrameEventList.setCueStick(cue);}

}
