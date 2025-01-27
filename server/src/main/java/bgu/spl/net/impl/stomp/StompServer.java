package bgu.spl.net.impl.stomp;

import java.util.concurrent.atomic.AtomicInteger;
import bgu.spl.net.srv.Connections;
import bgu.spl.net.srv.ConnectionsImpl;

import bgu.spl.net.srv.Server;
public class StompServer {

    public static void main(String[] args) {
        System.out.println("the server in the main method");
        int port;
        
        try{
            port =  Integer.parseInt(args[0]);

        } catch(NumberFormatException e){
            System.out.println("Port number "+args[0]+ " is invalid");
            return;
        }

        String serverType = args[1].toLowerCase();
        AtomicInteger connectionIdGenerator= new AtomicInteger(0);
        Connections<String> connections= new ConnectionsImpl<>();

        if (serverType.equals("tpc") ){
            Server.threadPerClient(
                port,
                () -> {
                    StompProtocol protocol = new StompProtocol(); //create new protocol and start it
                    protocol.start(connectionIdGenerator.incrementAndGet(), connections);
                    return protocol;
                },
                StompEncoderDecoder::new
        ).serve();

        }
        else if (serverType.equals("reactor")) {

            int numOfThreads = Runtime.getRuntime().availableProcessors();
            Server.reactor(
                    numOfThreads,
                    port,
                    () -> {
                        StompProtocol protocol = new StompProtocol(); //create new protocol and start it
                        protocol.start(connectionIdGenerator.incrementAndGet(), connections);
                        return protocol;
                    },
                    StompEncoderDecoder::new
            ).serve();

        }
        else {
            System.out.println("Invalid server type: " + serverType +", 'tpc' or 'reactor' requiered");
        }
    }
}
