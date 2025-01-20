<<<<<<< HEAD
package bgu.spl.net.srv;

import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CopyOnWriteArrayList;

public class ConnectionsImpl<T> implements Connections<T> {
    
    private Map<Integer, ConnectionHandler<T>> clients = new ConcurrentHashMap<>(); //connection id's with their connection hansdlers
    private Map<String, List<Integer>> channels = new ConcurrentHashMap<>(); //topics with connection id's that subscribe to them
    private final Map<String, String> users = new ConcurrentHashMap<>(); //usernames with their passwords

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
        clients.remove(connectionId);

        for (List<Integer> subscribers : channels.values()) {
            subscribers.remove(Integer.valueOf(connectionId));
        }
    }

    public void addConnection(int connectionId, ConnectionHandler<T> handler) {
        clients.put(connectionId, handler);
    }

    public void subscribe(int connectionId, String channel) {
        channels.putIfAbsent(channel, new CopyOnWriteArrayList<>());
        List<Integer> subscribers = channels.get(channel);
        if (!subscribers.contains(connectionId)) {
            subscribers.add(connectionId);
        }
    }

    public void unsubscribe(int connectionId, String channel) {
        List<Integer> subscribers = channels.get(channel);
        if (subscribers != null) {
            subscribers.remove(Integer.valueOf(connectionId));
            if (subscribers.isEmpty()) {
                channels.remove(channel); //clean the empty channel
            }
        }
    }

    //check if the username and the password fits
    public boolean connect(String username, String password) {
        if (users.containsKey(username)) {
            return users.get(username).equals(password); //check if the password fits
        } else {
            users.put(username, password); //create new username and password
            return true;
        }
    }
=======
package bgu.spl.net.srv;

import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CopyOnWriteArrayList;

public class ConnectionsImpl<T> implements Connections<T> {
    
    private static ConnectionsImpl<?> instance;
    
    private final Map<Integer, ConnectionHandler<T>> clients; //connection id's with their connection hansdlers
    private final Map<Integer, Map<String, String>> subscriptions; //connection id as a key, and map of subscription id (as key) with topics
    private final Map<String, String> users; //usernames with their passwords
    private final Map<String, Integer> loggedInUsers; //currently logged in users. username as a key, with connection id
    private final Set<Integer> activeConnections; //active connections by connection ID
    private final Map<String, List<Integer>> channels; //chanels and the connection ids that subscribe to them


    private ConnectionsImpl() {
        this.clients = new ConcurrentHashMap<>();
        this.subscriptions = new ConcurrentHashMap<>();
        this.users = new ConcurrentHashMap<>();
        this.loggedInUsers = new ConcurrentHashMap<>();
        this.activeConnections = ConcurrentHashMap.newKeySet();
        this.channels= new ConcurrentHashMap<>();
    }

    public static <T> ConnectionsImpl<T> getInstance() {
        if (instance == null) {
            synchronized (ConnectionsImpl.class) {
                if (instance == null) {
                    instance = new ConnectionsImpl<>();
                }
            }
        }
        return (ConnectionsImpl<T>) instance;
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

    public void unsubscribe(int connectionId, String channel, String subscriptionId) {
        Map<String, String> clientSubscriptions = subscriptions.get(connectionId);
        
        if (clientSubscriptions != null) {
            String removed= clientSubscriptions.remove(subscriptionId);
            if( removed!=null && channels.containsKey(channel)){
                List<Integer> subscribers = channels.get(channel);
                subscribers.remove(Integer.valueOf(connectionId));

                if(subscribers.isEmpty())
                    channels.remove(channel);
            }

            // Clean up the subscriptions map if no more subscriptions for the connection
            if (clientSubscriptions.isEmpty()) {
                subscriptions.remove(connectionId);
            }
        }
    }

    //check if the username and the password fits
    public boolean connect(String username, String password, Integer connectionId) {
        if (users.containsKey(username)) {
            return users.get(username).equals(password); //check if the password fits
        } else {
            users.put(username, password); //create new username and password
            loggedInUsers.put(username, connectionId);
            return true;
        }
    }

    public boolean clientLogedIn(int connectionId){
        return activeConnections.contains(connectionId);
    }

    public boolean userLogedIn(String username){
        return loggedInUsers.containsKey(username);
    }

>>>>>>> 7cc9ffbdd163d5dc3ebb96904c897e6ccc0a1ea7
}