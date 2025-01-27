package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.StompMessagingProtocol;
import bgu.spl.net.srv.ConnectionHandler;
import bgu.spl.net.srv.Connections;
import bgu.spl.net.srv.ConnectionsImpl;

public class StompProtocol implements StompMessagingProtocol<String> {
    private int connectionId;
    private boolean shouldTerminate;
    private Frame frame;
    private ConnectionsImpl<String> connectionsInstance;
    private ConnectionHandler<String> handler;

    @Override
    public void start(int connectionId, Connections<String> connections) {
        this.connectionId = connectionId;
        this.shouldTerminate = false;
        this.frame= new Frame(connectionId, connections);
        this.connectionsInstance= (ConnectionsImpl<String>) connections;
        this.handler= null;
        

        System.out.println("Protocol started for connectionId: " + connectionId); //for debug **** chen delete
    }

    @Override
    public void process(String msg) {
        
        //if the message is empty, ignore it
        if (msg.trim().isEmpty()) {
            return;
        }
        System.out.println("Process: " + msg);
        
        String[] lines = msg.split("\n");
        String command = lines[0].trim();

        if(command.equals("CONNECT"))
            frame.handleConnect(lines, getConnectionHandler());
        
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

    @Override
    public void setConnectionHandler(ConnectionHandler<String> handler){
        this.handler = handler;
    }

    public ConnectionHandler<String> getConnectionHandler(){
        return handler;
    }
}
