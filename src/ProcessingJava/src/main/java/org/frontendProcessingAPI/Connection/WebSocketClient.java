package org.frontendProcessingAPI.Connection;

import com.corundumstudio.socketio.AckRequest;
import com.corundumstudio.socketio.SocketIOClient;
import com.corundumstudio.socketio.SocketIOServer;
import com.corundumstudio.socketio.listener.DataListener;
import com.google.gson.Gson;
import org.frontendProcessingAPI.Classes.FrontendEvent;
import java.util.concurrent.BlockingQueue;

public class WebSocketClient {
    Gson gson = new Gson();
    public WebSocketClient(SocketIOServer server, BlockingQueue<FrontendEvent> queue){
        server.addEventListener("frontendEvent", String.class, new DataListener<String>() {
            @Override
            public void onData(SocketIOClient socketIOClient, String data, AckRequest ackRequest) throws Exception {
                queue.put(gson.fromJson(data, FrontendEvent.class));
                assert queue.peek() != null;
                System.out.println("Received Frontend Event: "+queue.peek().getEvent());
            }
        });

        System.out.println("Event listener added f topic 'frontendEvent'");
    }
}
