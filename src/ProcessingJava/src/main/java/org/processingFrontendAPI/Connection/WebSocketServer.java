package org.processingFrontendAPI.Connection;

import com.corundumstudio.socketio.listener.*;
import com.corundumstudio.socketio.*;

public class WebSocketServer extends ToFrontendConnection{

        Configuration config = new Configuration();

        public WebSocketServer() {
                config.setHostname("localhost");
                config.setPort(CLIENT_PORT);
                webServer = new SocketIOServer(config);
                webServer.start();

                System.out.println("Server started");
        }

        /**
         * Send out the passed EventList by UDP
         */
        @Override
        public void sendCurrentEventList() {
                webServer.getBroadcastOperations().sendEvent("billard", getEventListAsJson());
                System.out.println("Sent out data with topic 'billard': "+ getEventListAsJson());
        }

}
