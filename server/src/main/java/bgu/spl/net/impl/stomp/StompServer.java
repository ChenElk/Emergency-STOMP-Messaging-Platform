package bgu.spl.net.impl.stomp;

import bgu.spl.net.srv.Server;

public class StompServer {

    public static void main(String[] args) {
    
        int port = Integer.parseInt(args[0]);
        String serverType = args[1].toLowerCase();

        if (serverType.equals("tpc") ){
            Server.threadPerClient(
                    port,
                    StompProtocol::new, // Replace with my protocol implementation
                    StompEncoderDecoder::new // Replace with my encoder-decoder implementation
            ).serve();

        }
        else if (serverType.equals("reactor")) {
            int numOfThreads = Runtime.getRuntime().availableProcessors();
            Server.reactor(
                    numOfThreads,
                    port,
                    StompProtocol::new, // Replace with my protocol implementation
                    StompEncoderDecoder::new // Replace with my encoder-decoder implementation
            ).serve();

        }
        else {
            System.out.println("Invalid server type: " + serverType +", 'tpc' or 'reactor' requiered");
        }
    }
}
