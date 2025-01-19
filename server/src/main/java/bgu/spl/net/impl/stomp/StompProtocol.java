package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.StompMessagingProtocol;
import bgu.spl.net.srv.Connections;
import bgu.spl.net.srv.ConnectionsImpl;

import java.util.HashMap;
import java.util.Map;

public class StompProtocol implements StompMessagingProtocol<String> {
    private int connectionId;
    private ConnectionsImpl<String> connectionsInstance; 
    private boolean shouldTerminate;
    private Map<String, String> subscriptions; //stores subscriptions by ID

    @Override
    public void start(int connectionId, Connections<String> connections) {
        this.connectionId = connectionId;
        this.connectionsInstance = ConnectionsImpl.getInstance();;
        this.shouldTerminate = false;
        this.subscriptions = new HashMap<>();
    }

    @Override
    public void process(String msg) {
        String[] lines = msg.split("\n");
        String command = lines[0].trim();

        if(command.equals("CONNECT"))
            handleConnect(lines);
        
        else if(command.equals("SEND"))
            handleSend(lines);

        else if(command.equals("SUBSCRIBE"))
            handleSubscribe(lines);
        
        else if(command.equals("UNSUBSCRIBE"))
            handleUnsubscribe(lines);
        
        else if(command.equals("DISCONNECT"))
            handleDisconnect(lines);
        
        else
          System.out.println("unknown command "+ command);  //need to send error***********chen
    }

    @Override
    public boolean shouldTerminate() {
        return shouldTerminate;
    }

    private void handleConnect(String[] lines){
        String version = extractHeader(lines, "accept-version");
        String login = extractHeader(lines, "login");
        String passcode = extractHeader(lines, "passcode");

        if(version == null || login == null || passcode == null){
            //sendError("Missing required headers"); ****************chen
            //send some error
        }
        else{
            //handle socket error************chen
            if(connectionsInstance.clientLogedIn(connectionId)){
                System.out.println("The client is already logged in, log out before trying again");
            }
            else if(connectionsInstance.userLogedIn(login)){
                //send an error with output "User already logged in"***********************chen
            }
            else if(!connectionsInstance.connect(login, passcode)){
                //send an error frame with output "Wrong password"**************************chen
            }
            else if(connectionsInstance.connect(login, passcode)){
                //send a connected frame********************************chen
                System.out.println("Login successful");
            }
        }
    }

    private void handleSend(String[] lines){

    }

    private void handleSubscribe(String[] lines){

    }

    private void handleUnsubscribe(String[] lines){

    }
    
    private void handleDisconnect(String[] lines){

    }


    private String extractHeader(String[] lines, String headerName) {
        for (String line : lines) {
            if (line.startsWith(headerName + ":")) {
                return line.substring(headerName.length() + 1).trim();
            }
        }
        return null; //header not found
    }
}