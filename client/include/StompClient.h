#ifndef STOMPCLIENT_H
#define STOMPCLIENT_H

#include <string>
#include <thread>
#include <atomic>
#include "ConnectionHandler.h"
#include "StompProtocol.h"

using namespace std;

class StompClient {
private:
    ConnectionHandler* connectionHandler; // Manages connection to the server
    StompProtocol protocol;              // Handles STOMP protocol logic
    thread socketThread;            // Thread for handling server communication
    atomic_bool isLoggedIn;         // Tracks login status

public:
    // Constructor and Destructor
    StompClient();
    ~StompClient();

    // Command handling methods
    bool login(const vector<string>& parts);
    void logout();
    void subscribe(const string& channelName);
    void unsubscribe(const string& channelName);
    void reportEvent(const string& filePath);
    void summary(const string& channelName, const string& username, const string& filePath);
};

#endif
