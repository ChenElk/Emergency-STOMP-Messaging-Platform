package bgu.spl.net.impl.stomp;
import bgu.spl.net.srv.ConnectionsImpl;
import bgu.spl.net.srv.Connections;


public class Frame {
    private final int connectionId;
    private final ConnectionsImpl<String> connectionsInstance;

    public Frame(int connectionId, Connections<String> connections) {
        this.connectionId = connectionId;
        this.connectionsInstance = (ConnectionsImpl<String>) connections;
    }

    public int getConnectionId(){
        return connectionId;
    }

    public void handleConnect(String[] lines){
        String version = extractHeader(lines, "accept-version");
        String login = extractHeader(lines, "login");
        String passcode = extractHeader(lines, "passcode");
        System.out.println("handle connect method. version: " + version+ ", login: " + login+ ", passcode: "+ passcode); //just for debugging, delete after chen***


        //handle socket error in the client************chen
        if(connectionsInstance.clientLogedIn(connectionId)){
            System.out.println("The client is already logged in, log out before trying again");
            System.out.println("method 1"); //just for debugging, delete after chen***
            return;
        }
        
        if(connectionsInstance.userLogedIn(login)){
            sendError("User already logged in");
            System.out.println("User already logged in: " + login); //just for debugging, delete after chen***
            System.out.println("method 2"); //just for debugging, delete after chen***
            return;
        }
        
        boolean connected = connectionsInstance.connect(login, passcode, getConnectionId());
        if(!connected){
            sendError("Wrong password");
            System.out.println("method 3"); //just for debugging, delete after chen***
            return;
        }
        if(connected){
            sendConnected(version);
            System.out.println("Login successful");
            System.out.println("method 4"); //just for debugging, delete after chen***
            return;
        }
        
        else{
            System.out.println("method 5"); //just for debugging, delete after chen***
            //figure out what to do**********chen
        }
    
    }

    public void handleSend(String[] lines) {
        String destination = extractHeader(lines, "destination");
    
        // cut the '/'
        if (destination.startsWith("/")) {
            destination = destination.substring(1);
        }
    
        // extract everything after the blank line
        StringBuilder bodyBuilder = new StringBuilder();
        boolean isBody = false;
        for (String line : lines) {
            if (line.trim().isEmpty()) {
                isBody = true; //start reading the body after the blank line
                continue;
            }
            if (isBody) {
                bodyBuilder.append(line).append("\n");
            }
        }
    
        //add null character at the end of the body
        String body = bodyBuilder.toString().trim();
        body = body + "\u0000";
    
        //send the message to all subscribers of the destination
        connectionsInstance.send(destination, body);
    
        System.out.println("Message sent to channel: " + destination); //just for debug, needs to delete
    }


    public void handleSubscribe(String[] lines){
        String destination = extractHeader(lines, "destination");
        String receiptId = extractHeader(lines, "receipt");
        String subId = extractHeader(lines, "id");

        //cut the '/'
        if (destination.startsWith("/")) {
            destination = destination.substring(1);
        }

        connectionsInstance.subscribe(getConnectionId(), destination, subId);
        sendReceipt(Integer.parseInt(receiptId));
        System.out.println("Joined channel " + destination);

    }

    public void handleUnsubscribe(String[] lines){
        String subId = extractHeader(lines, "id");
        String receiptId = extractHeader(lines, "receipt");
        
        String channel = connectionsInstance.unsubscribe(connectionId, subId);
        sendReceipt(Integer.parseInt(receiptId));
        System.out.println("Exited channel: " + channel);
    }
    
    public void handleDisconnect(String[] lines){
        String receiptId = extractHeader(lines, "receipt");

        connectionsInstance.disconnect(getConnectionId());
        sendReceipt(Integer.parseInt(receiptId));
    }


    public void sendError(String message) {
        String errorFrame = "ERROR\nmessage:" + message + "\n\n\u0000";
        connectionsInstance.send(getConnectionId(), errorFrame);
    }

    public void sendConnected(String version) {
        String connectedFrame = "CONNECTED\nversion:" + version + "\n\n\u0000";
        connectionsInstance.send(getConnectionId(), connectedFrame);
    }

    public void sendReceipt(int receiptId) {
        String receiptFrame = "RECEIPT \nreceipt-id: " + receiptId + "\n\n\u0000";
        connectionsInstance.send(getConnectionId(), receiptFrame);
    }

    public String extractHeader(String[] lines, String headerName) {
        for (String line : lines) {
            if (line.startsWith(headerName + ":")) {
                return line.substring(headerName.length() + 1).trim();
            }
        }
        return null; //header not found
    }
}
