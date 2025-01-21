package bgu.spl.net.srv;

import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CopyOnWriteArrayList;

public class ConnectionsImpl<T> implements Connections<T> {
    
    private final Map<Integer, ConnectionHandler<T>> clients; //connection id's with their connection hansdlers
    private final Map<Integer, Map<String, String>> subscriptions; //connection id as a key, and map of subscription id (as key) with topics
    private final Map<String, String> users; //usernames with their passwords
    private final Map<String, Integer> loggedInUsers; //currently logged in users. username as a key, with connection id
    private final Set<Integer> activeConnections; //active connections by connection ID
    private final Map<String, List<Integer>> channels; //chanels and the connection ids that subscribe to them


    public ConnectionsImpl() {
        this.clients = new ConcurrentHashMap<>();
        this.subscriptions = new ConcurrentHashMap<>();
        this.users = new ConcurrentHashMap<>();
        this.loggedInUsers = new ConcurrentHashMap<>();
        this.activeConnections = ConcurrentHashMap.newKeySet();
        this.channels= new ConcurrentHashMap<>();
    }
    
    @Override
    public boolean send(int connectionId, T msg) {
        ConnectionHandler<T> handler = clients.get(connectionId); //recieved the connection handler of this client
        if (handler != null) {
            handler.send(msg);
            return true; //client connected
        }
        return false; //client not connected
    }

    @Override
    public void send(String channel, T msg) {
        List<Integer> subscribers = channels.get(channel);
        if (subscribers != null) {
            //iterate through each subscriber and send the message
            for (Integer connectionId : subscribers) {
                send(connectionId, msg); //send message to each subscriber
            }
        }
    }

    @Override
    public void disconnect(int connectionId) {
        //remove all subscriptions for this connection
        Map<String, String> clientSubscriptions = subscriptions.remove(connectionId);
        if (clientSubscriptions != null) {
            for (String topic : clientSubscriptions.values()) {
                List<Integer> subscribers = channels.get(topic);
                if (subscribers != null) {
                    subscribers.remove(Integer.valueOf(connectionId));
                    if (subscribers.isEmpty()) {
                        channels.remove(topic);
                    }
                }
            }
        }

        activeConnections.remove(connectionId);
        clients.remove(connectionId);
        loggedInUsers.values().removeIf(id -> id.equals(connectionId));

    }

    public void addConnection(int connectionId, ConnectionHandler<T> handler) {
        clients.put(connectionId, handler);
        activeConnections.add(connectionId);
    }

    public void subscribe(int connectionId, String topic, String subscriptionId) {
        subscriptions.putIfAbsent(connectionId, new ConcurrentHashMap<>());
        subscriptions.get(connectionId).put(subscriptionId, topic);
        
        channels.putIfAbsent(topic, new CopyOnWriteArrayList<>());
        if(!channels.get(topic).contains(connectionId)){
            channels.get(topic).add(connectionId);
        }
    }
    
    public String unsubscribe(int connectionId, String subscriptionId) {
        Map<String, String> clientSubscriptions = subscriptions.get(connectionId);
        
        
        if (clientSubscriptions != null) {
            String channelRemoved= clientSubscriptions.remove(subscriptionId);
            if( channelRemoved!=null && channels.containsKey(channelRemoved)){
                List<Integer> subscribers = channels.get(channelRemoved);
                subscribers.remove(Integer.valueOf(connectionId));

                if(subscribers.isEmpty())
                    channels.remove(channelRemoved);
            }

            //clean up the subscriptions map if no more subscriptions for the connection
            if (clientSubscriptions.isEmpty()) {
                subscriptions.remove(connectionId);
            }

            return channelRemoved;
        }
        return null;
    }


    //check if the username and the password fits, if there is no user, creates new one
    public boolean connect(String username, String password, Integer connectionId) {
        if (users.containsKey(username)) {
            if(users.get(username).equals(password)){ //check if the password fits
                loggedInUsers.putIfAbsent(username, connectionId);
                System.out.println("method 6"); //just for debugging, delete after chen***
                return true;
            } 
            else{
                System.out.println("method 6"); //just for debugging, delete after chen***
                return false;
            }
                
        } else {
            users.put(username, password); //create new username and password
            loggedInUsers.putIfAbsent(username, connectionId);
            System.out.println("method 7"); //just for debugging, delete after chen***
            return true;
        }
    }

    public boolean clientLogedIn(int connectionId){
        return activeConnections.contains(connectionId);
    }

    public boolean userLogedIn(String username){
        return loggedInUsers.containsKey(username);
    }

    public ConnectionHandler<T> getHandler(Integer connectionId){
        return clients.get(connectionId);
    }
}