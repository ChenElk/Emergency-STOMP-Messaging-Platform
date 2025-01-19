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
          System.out.println("unknown command "+ command);  //need to send error?***********chen
    }

    @Override
    public boolean shouldTerminate() {
        return shouldTerminate;
    }

    public int getConnectionId(){
        return connectionId;
    }

    private void handleConnect(String[] lines){
        String version = extractHeader(lines, "accept-version");
        String login = extractHeader(lines, "login");
        String passcode = extractHeader(lines, "passcode");

        if(version == null || login == null || passcode == null){
            //sendError("Missing required headers"); what to do if the arguments not valid?**** chen
            return;
        }

        //handle socket error************chen
        if(connectionsInstance.clientLogedIn(connectionId)){
            System.out.println("The client is already logged in, log out before trying again");
            return;
        }
        
        if(connectionsInstance.userLogedIn(login)){
            sendError("User already logged in");
            return;
        }
        
        boolean connected = connectionsInstance.connect(login, passcode, getConnectionId());
        if(!connected){
            sendError("Wrong password");
            return;
        }
        if(connected){
            sendConnected(version);
            System.out.println("Login successful");
            return;
        }
        
        else{
            //figure out what to do**********chen
        }
    
    }

    private void handleSend(String[] lines){

    }

    private void handleSubscribe(String[] lines){
        String destination = extractHeader(lines, "destination");
        String receiptId = extractHeader(lines, "receipt");
        String subId = extractHeader(lines, "id");

        if (destination == null || receiptId == null) {
            //sendError("Missing required headers (destination or id) in SUBSCRIBE frame"); what to do if the arguments not valid?**** chen
            return;
        }

        //cut the '/'
        if (destination.startsWith("/")) {
            destination = destination.substring(1);
        }

        connectionsInstance.subscribe(getConnectionId(), destination, subId);
        sendReceipt(Integer.parseInt(receiptId));
        System.out.println("Joined channel " + destination);

    }

    private void handleUnsubscribe(String[] lines){

    }
    
    private void handleDisconnect(String[] lines){
        String receiptId = extractHeader(lines, "receipt");
        
        if (receiptId == null) {
            //sendError("Missing required receipt header in DISCONNECT frame"); what to do if the arguments not valid?**** chen
            return;
        }

        connectionsInstance.disconnect(getConnectionId());
        sendReceipt(Integer.parseInt(receiptId));
        shouldTerminate = true;
    }


    private void sendError(String message) {
        String errorFrame = "ERROR\nmessage:" + message + "\n\n\u0000";
        connectionsInstance.send(getConnectionId(), errorFrame);
    }

    private void sendConnected(String version) {
        String connectedFrame = "CONNECTED\nversion:" + version + "\n\n\u0000";
        connectionsInstance.send(getConnectionId(), connectedFrame);
    }

    private void sendReceipt(int receiptId) {
        String receiptFrame = "RECEIPT \nreceipt-id: " + receiptId + "\n\n\u0000";
        connectionsInstance.send(getConnectionId(), receiptFrame);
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