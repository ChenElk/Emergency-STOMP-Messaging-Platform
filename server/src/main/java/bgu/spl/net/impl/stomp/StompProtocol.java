package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.StompMessagingProtocol;
import bgu.spl.net.srv.Connections;

import java.util.HashMap;
import java.util.Map;

public class StompProtocol implements StompMessagingProtocol<String> {
    private int connectionId;
    private Connections<String> connections;
    private boolean shouldTerminate;
    private Map<String, String> subscriptions; //stores subscriptions by ID

    @Override
    public void start(int connectionId, Connections<String> connections) {
        this.connectionId = connectionId;
        this.connections = connections;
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
          System.out.println("unknown command "+ command);  //need to send error***********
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
            System.out.println("Missing required headers");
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