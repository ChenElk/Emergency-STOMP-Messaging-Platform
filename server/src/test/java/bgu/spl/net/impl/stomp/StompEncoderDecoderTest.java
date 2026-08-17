package bgu.spl.net.impl.stomp;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import java.nio.charset.StandardCharsets;
import static org.junit.jupiter.api.Assertions.*;

public class StompEncoderDecoderTest {

    private StompEncoderDecoder encdec;

    @BeforeEach
    public void setUp() {
        encdec = new StompEncoderDecoder();
    }

    @Test
    public void testEncodeWithoutNullChar() {
        String msg = "CONNECT\naccept-version:1.2\n\n";
        byte[] encoded = encdec.encode(msg);
        
        // The encoder should append a NULL character (0) at the end
        assertTrue(encoded.length > 0);
        assertEquals(0, encoded[encoded.length - 1]);
        
        String decodedStr = new String(encoded, 0, encoded.length - 1, StandardCharsets.UTF_8);
        assertEquals(msg, decodedStr);
    }

    @Test
    public void testEncodeWithNullChar() {
        String msg = "CONNECT\naccept-version:1.2\n\n\u0000";
        byte[] encoded = encdec.encode(msg);
        
        // The encoder should not double-append the NULL character if it already ends with one
        assertTrue(encoded.length > 0);
        assertEquals(0, encoded[encoded.length - 1]);
        
        // Check that there is only one null character at the end
        int nullCount = 0;
        for (byte b : encoded) {
            if (b == 0) nullCount++;
        }
        assertEquals(1, nullCount);
    }

    @Test
    public void testDecodeByteByByte() {
        String frame = "CONNECTED\nversion:1.2\n\n";
        byte[] bytes = frame.getBytes(StandardCharsets.UTF_8);
        
        // Feed all but the last null byte
        for (int i = 0; i < bytes.length; i++) {
            String decoded = encdec.decodeNextByte(bytes[i]);
            assertNull(decoded, "Should return null before the terminative NULL byte");
        }
        
        // Feed the terminative null byte
        String finalDecoded = encdec.decodeNextByte((byte) 0);
        assertNotNull(finalDecoded);
        assertEquals(frame, finalDecoded);
    }

    @Test
    public void testDecodeMultipleFrames() {
        String frame1 = "FRAME1\n\n";
        String frame2 = "FRAME2\n\n";
        
        // Decode first frame
        byte[] bytes1 = frame1.getBytes(StandardCharsets.UTF_8);
        for (byte b : bytes1) {
            assertNull(encdec.decodeNextByte(b));
        }
        assertEquals(frame1, encdec.decodeNextByte((byte) 0));
        
        // Decode second frame immediately on the same instance
        byte[] bytes2 = frame2.getBytes(StandardCharsets.UTF_8);
        for (byte b : bytes2) {
            assertNull(encdec.decodeNextByte(b));
        }
        assertEquals(frame2, encdec.decodeNextByte((byte) 0));
    }
}
