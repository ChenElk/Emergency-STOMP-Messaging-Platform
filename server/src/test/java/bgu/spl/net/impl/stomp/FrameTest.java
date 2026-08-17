package bgu.spl.net.impl.stomp;

import org.junit.jupiter.api.Test;
import static org.junit.jupiter.api.Assertions.*;

public class FrameTest {

    @Test
    public void testExtractHeaderSuccess() {
        Frame frame = new Frame(1, null);
        String[] lines = {
            "CONNECT",
            "accept-version:1.2",
            "host:stomp.cs.bgu.ac.il",
            "login:alice",
            "passcode:secret"
        };

        assertEquals("1.2", frame.extractHeader(lines, "accept-version"));
        assertEquals("stomp.cs.bgu.ac.il", frame.extractHeader(lines, "host"));
        assertEquals("alice", frame.extractHeader(lines, "login"));
        assertEquals("secret", frame.extractHeader(lines, "passcode"));
    }

    @Test
    public void testExtractHeaderNotFound() {
        Frame frame = new Frame(1, null);
        String[] lines = {
            "CONNECT",
            "accept-version:1.2",
            "login:alice"
        };

        assertNull(frame.extractHeader(lines, "nonexistent-header"));
        assertNull(frame.extractHeader(lines, "host"));
    }

    @Test
    public void testExtractHeaderMalformed() {
        Frame frame = new Frame(1, null);
        String[] lines = {
            "CONNECT",
            "accept-version1.2", // missing colon
            "login: alice "       // leading/trailing spaces
        };

        assertNull(frame.extractHeader(lines, "accept-version"));
        assertEquals("alice", frame.extractHeader(lines, "login"));
    }
}
