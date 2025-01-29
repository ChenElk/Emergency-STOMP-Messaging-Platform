package bgu.spl.net.srv;

import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.atomic.AtomicInteger;

public class ConnectionsImpl<T> implements Connections<T> {
    
    private final Map<Integer, ConnectionHandler<T>> clients; //connection id's with their connection hansdlers
    private final Map<Integer, Map<String, String>> subscriptions; //connection id as a key, and map of subscription id (as key) with topics
    private final Map<String, String> usersAndPasswords; //usernames with their passwords
    private final Map<String, Integer> loggedInUsers; //currently logged in users. username as a key, with connection id
    private final Map<String, List<Integer>> channels; //chanels and the connection ids that subscribe to them
    private final AtomicInteger messageIdGenerator; //message id generator


    public ConnectionsImpl() {
        this.clients = new ConcurrentHashMap<>();
        this.subscriptions = new ConcurrentHashMap<>();
        this.usersAndPasswords = new ConcurrentHashMap<>();
        this.loggedInUsers = new ConcurrentHashMap<>();
        this.channels= new ConcurrentHashMap<>();
        this.messageIdGenerator = new AtomicInteger(1);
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
        List<Integer> subscribers = channels.get(channel); //get the users subscribed to this channel
        if (subscribers != null) {
            synchronized (subscribers) { //synchronize on the subscribers list
                
                //for each connectionId, find the apropriate subscriptionId
                for (Integer connectionId : subscribers) {
                    Map<String, String> clientSubscriptionsIDS = subscriptions.get(connectionId);
                    String subscriptionId = null;
                    if (clientSubscriptionsIDS != null) {
                        for (Map.Entry<String, String> entry : clientSubscriptionsIDS.entrySet()) {
                            if (entry.getValue().equals(channel)) {
                                subscriptionId = entry.getKey();
                                break;
                            }
                        }
                    }

                    if (subscriptionId != null) {
                        //create the MESSAGE frame
                        int messageId = messageIdGenerator.getAndIncrement();
                        String messageFrame = "MESSAGE\n" +
                                "subscription:" + subscriptionId + "\n" +
                                "message-id:" + messageId + "\n" +
                                "destination:/" + channel + "\n\n" +
                                msg + "\u0000";

                        send(connectionId, (T) messageFrame); //send message to each subscriber
                    }
                }
            }
        }
    }

    @Override
    public void disconnect(int connectionId) {
        //remove all subscriptions for this connection
        Map<String, String> clientSubscriptions = subscriptions.remove(connectionId);
        if (clientSubscriptions != null) {
            synchronized(clientSubscriptions){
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
            
        }

        clients.remove(connectionId);
        loggedInUsers.values().removeIf(id -> id.equals(connectionId));
    }

    public void addConnection(int connectionId, ConnectionHandler<T> handler) {
        clients.put(connectionId, handler);
    }

    public boolean subscribe(int connectionId, String topic, String subscriptionId) {
        subscriptions.putIfAbsent(connectionId, new ConcurrentHashMap<>());
        channels.putIfAbsent(topic, new CopyOnWriteArrayList<>());
        if(!channels.get(topic).contains(connectionId)){
            subscriptions.get(connectionId).put(subscriptionId, topic);
            channels.get(topic).add(connectionId);
            return true;
        }

        else{
            return false;
        }
    }
    
    public String unsubscribe(int connectionId, String subscriptionId) {
        //retrieve the subscription Ids and channels that the connection id subscribe to
        Map<String, String> clientSubscriptions = subscriptions.get(connectionId); 
        
        if (clientSubscriptions != null) {
            synchronized(clientSubscriptions){
                //find the chanel name based on the subscription Id
                String channelRemoved = clientSubscriptions.remove(subscriptionId);
                if(channelRemoved != null && channels.containsKey(channelRemoved)){
                    //delete the connection id from the second map- of chanels and connections
                    List<Integer> subscribersToThisChannel = channels.get(channelRemoved);
                    if(subscribersToThisChannel != null){
                        subscribersToThisChannel.remove(Integer.valueOf(connectionId));

                        //if no connection Id subscribes to this channel
                        if(subscribersToThisChannel.isEmpty())
                            channels.remove(channelRemoved);
                    }
                }

                //clean up the subscriptions map if no more subscriptions for the connection
                if (clientSubscriptions.isEmpty()) {
                    subscriptions.remove(connectionId);
                }
                //return the channel's name
                return channelRemoved;
            }
            
        }
        return null; //if null what to do? send error? ********chen
    }


    //check if the username and the password fits, if there is no user, creates new one
    public String connect(String username, String password, Integer connectionId) {
        //String result="";
        if(userLogedIn(username)){
            return "already logged in";
        }   
        
        if(isUserNameExists(username)){
            if(!isPasswordCorrect(username, password)){
                return "wrong password";
            }
        } else {
            usersAndPasswords.put(username, password);
        }

        if (loggedInUsers.putIfAbsent(username, connectionId) != null) {
            return "already logged in";
        }
        return "login success";
    }

    public boolean isUserNameExists(String username){
        return usersAndPasswords.containsKey(username);
    }

    //call this method only when the username exists
    public boolean isPasswordCorrect(String username, String password){
        return usersAndPasswords.get(username).equals(password);
    }

    public boolean userLogedIn(String username){
        return loggedInUsers.containsKey(username);
    }

    public ConnectionHandler<T> getHandler(Integer connectionId){
        return clients.get(connectionId);
    }

    public boolean isUserInTopic(int connectionId, String topic){
        return channels.get(topic).contains(connectionId);
    }
}