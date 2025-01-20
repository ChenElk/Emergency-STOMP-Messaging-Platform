package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.StompMessagingProtocol;
import bgu.spl.net.srv.Connections;
import bgu.spl.net.srv.ConnectionsImpl;

//import java.util.HashMap;
//import java.util.Map;

public class StompProtocol implements StompMessagingProtocol<String> {
    private int connectionId;
    private ConnectionsImpl<String> connectionsInstance; 
    private boolean shouldTerminate;
    private Frame frame;

    @Override
    public void start(int connectionId, Connections<String> connections) {
        this.connectionId = connectionId;
        this.connectionsInstance = ConnectionsImpl.getInstance();
        this.shouldTerminate = false;
        this.frame= new Frame(connectionId);
    }

    @Override
    public void process(String msg) {
        String[] lines = msg.split("\n");
        String command = lines[0].trim();

        if(command.equals("CONNECT"))
            frame.handleConnect(lines);
        
        else if(command.equals("SEND"))
            frame.handleSend(lines);

        else if(command.equals("SUBSCRIBE"))
            frame.handleSubscribe(lines);
        
        else if(command.equals("UNSUBSCRIBE"))
            frame.handleUnsubscribe(lines);
        
        else if(command.equals("DISCONNECT")){
            frame.handleDisconnect(lines);
            this.shouldTerminate= true;
        }
        
        else
            System.out.println("unknown command "+ command); //maybe needs to delete ****chen
    }

    @Override
    public boolean shouldTerminate() {
        return shouldTerminate;
    }

    public int getConnectionId(){
        return connectionId;
    }
}
