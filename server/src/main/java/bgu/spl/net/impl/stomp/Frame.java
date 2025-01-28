package bgu.spl.net.impl.stomp;
import bgu.spl.net.srv.ConnectionsImpl;
import bgu.spl.net.srv.ConnectionHandler;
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

    public void handleConnect(String[] lines, ConnectionHandler<String> handler){
        String version = extractHeader(lines, "accept-version");
        String login = extractHeader(lines, "login");
        String passcode = extractHeader(lines, "passcode");

        //add the connection handler and the connection id to the map
        connectionsInstance.addConnection(connectionId, handler);

        //handle socket error and client already logged in in the client************chen
        String connect= connectionsInstance.connect(login, passcode, getConnectionId());

        if(connect.equals("already logged in")){
            sendError("User already logged in", -1);
            return;
        }
        
        //if the password is incorrect
        if(connect.equals("wrong password")){
            sendError("Wrong password", -1);
            return; 
        }
        //the login success
        if(connect.equals("login success")){
            System.out.println("send connected in frame handle connect");
            sendConnected(version);
            System.out.println("Login successful");
            return;
        }
        else{
            System.out.println("[handleConnect] Unexpected connect result: " + connect);
            sendError("Unexpected server error", -1);
        }
    }

    public void handleSend(String[] lines) {
        String destination = extractHeader(lines, "destination");
    
        // cut the '/'
        if (destination.startsWith("/")) {
            destination = destination.substring(1);
        }
    
        //if the user is not subscribed to this topic
        if(!connectionsInstance.isUserInTopic(connectionId, destination)){
            String errorMsg= "The user is not subscribed to " + destination;
            sendError(errorMsg, -1);
            //disconnect the server***chen
        }

        else{
            sendMessage(destination, lines);
        }
    }


    public void handleSubscribe(String[] lines){
        String destination = extractHeader(lines, "destination");
        String receiptId = extractHeader(lines, "receipt");
        String subId = extractHeader(lines, "id");

        //cut the '/'
        if (destination.startsWith("/")) {
            destination = destination.substring(1);
        }

        if(connectionsInstance.subscribe(getConnectionId(), destination, subId)){
            sendReceipt(Integer.parseInt(receiptId));
            System.out.println("Joined channel " + destination);
        }

        else{
             //send error?***** chen
        }
        
    }

    public void handleUnsubscribe(String[] lines){
        String subId = extractHeader(lines, "id");
        String receiptId = extractHeader(lines, "receipt");
        
        String channel = connectionsInstance.unsubscribe(connectionId, subId);
        if(channel!= null){
            sendReceipt(Integer.parseInt(receiptId));
        System.out.println("Exited channel: " + channel);
        }
        else{
            //send error??****** chen
        }
        
    }
    
    public void handleDisconnect(String[] lines){
        String receiptId = extractHeader(lines, "receipt");

        sendReceipt(Integer.parseInt(receiptId));
        System.out.println("sending receipt frame " + receiptId);

        //put the thread to sleep that the client will be able to process the receipt frame before termination
        try {
            Thread.sleep(100); //delay in milliseconds
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt(); //restore
        }

        connectionsInstance.disconnect(getConnectionId());

    }


    public void sendError(String message, int receiptId) {
        String errorFrame = "ERROR\n";
        
        //if no need to add a receipt header
        if(receiptId != -1)
            errorFrame= errorFrame+ "receipt-id: "+ receiptId + "\n" ;

        errorFrame= errorFrame+ "message:" + message + "\n\n\u0000";
        
        connectionsInstance.send(getConnectionId(), errorFrame);
        System.out.println("sending error frame " + errorFrame);
    }

    public void sendConnected(String version) {
        String connectedFrame = "CONNECTED\nversion:" + version + "\n\n\u0000";
        System.out.println("sendindg connected frame: "+ connectedFrame);
        connectionsInstance.send(getConnectionId(), connectedFrame);
    }

    public void sendMessage(String topic, String[] lines) {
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
        connectionsInstance.send(topic, body);
    
        System.out.println("Message sent to channel: " + topic); //just for debug, needs to delete
    }

    public void sendReceipt(int receiptId) {
        String receiptFrame = "RECEIPT\nreceipt-id: " + receiptId + "\n\n\u0000";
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
