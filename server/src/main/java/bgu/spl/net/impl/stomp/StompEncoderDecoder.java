package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.MessageEncoderDecoder;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

public class StompEncoderDecoder implements MessageEncoderDecoder<String> {

    private static final char NULL_CHAR = '\u0000';
    private List<Byte> bytes = new ArrayList<>();

    @Override
    public String decodeNextByte(byte nextByte) {
        if (nextByte == NULL_CHAR) {
            String frame = new String(toByteArray(bytes), StandardCharsets.UTF_8);
            bytes.clear();  //reset for the next frame
            return frame;
        }

        bytes.add(nextByte);
        return null; //frame not completed yet
    }

    @Override
    public byte[] encode(String message) {
        String framedMessage= message;

        if(!message.endsWith("\u0000")){
            framedMessage = message + NULL_CHAR;
        }
            
        return framedMessage.getBytes(StandardCharsets.UTF_8);
    }


    //converts the bytes list to bytes array
    private byte[] toByteArray(List<Byte> byteList) {
        byte[] byteArray = new byte[byteList.size()];
        for (int i = 0; i < byteList.size(); i++) {
            byteArray[i] = byteList.get(i);
        }

        return byteArray;
    }

}