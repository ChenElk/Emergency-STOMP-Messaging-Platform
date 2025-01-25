#ifndef COMMAND_HANDLER_H
#define COMMAND_HANDLER_H

#include <unordered_map>
#include <unordered_set>
#include <string>
#include <vector>
#include <atomic>
#include "ConnectionHandler.h"
#include "event.h"

using namespace std;

class CommandHandler {
private:
    struct SessionInfo {
        string username;
        unordered_set<string> subscriptions; //subscribed topics
        vector<Event> reportedEvents; //events reported by the user
        bool isLoggedIn = false;
    };

    unordered_map<string, SessionInfo> sessions; //username and its SessionInfo
    atomic<int> receiptGenerator{1};  //generator for receipt IDs
    atomic<int> messageGenerator{1}; //generator for message IDs /***********chen */
    atomic<int> subscriptionGenerator{1}; // generator for subscription IDs *************maybe unecessary
    ConnectionHandler& connectionHandler;
    std::atomic<bool>& isConnected; //added this to track connection to server/***************yarden*************** */ 


    //vector<string> split(const string& input, char delimiter);
    //void sendFrame(const string& frame);

public:
    //constructor
    CommandHandler(ConnectionHandler& connectionHandler, std::atomic<bool>& isConnected);

    // Main command handling
    void handleUserInput(const string& host);
    void handleServerResponses();//added this /*********yarden************** */

    // Command-specific logic
    void login(const string& username, const string& password);
    void subscribe(const string& channelName);
    void unsubscribe(const string& channelName);
    void reportEvent(const string& filePath);
    void summarize(const string& channelName, const string& username, const string& filePath);
    void logout();
};

#endif
