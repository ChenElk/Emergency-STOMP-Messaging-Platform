#pragma once

#include "../include/ConnectionHandler.h"
#include "../include/event.h"

class StompProtocol{
private:
    ConnectionHandler* connectionHandler;
    bool connected;  //if the client is logged in
    string userName; //active user

    int subIdCounter; //generator for subscription id
    int receiptCounter; //generator for receipt id

    //map the receiptId to the action and channel
    map<int, pair<string,string>> receiptToAction;
    // map the channel name and subscriptionId
    map<string, int> channelToSubId;

    //map that sorts a chanel name, with <username>, <vector of events that reported by it in the current chanel>
    map<string, map<string, vector<Event>>> allEvents;

public:
    StompProtocol(); //constructor
    ~StompProtocol(); //destructor
    StompProtocol(const StompProtocol&) = delete; //copy constructor
    StompProtocol& operator=(const StompProtocol&) = delete; //copy assignment operator

    void run();
    void socketLoop();// read frames from server

    //procces the user input
    void processUserCommand(const string &line);

    //process frames from the server
    void processServerFrame(const string &frame);

    //send the frame within the connection handler
    void sendFrame(const string &frame);

    void handleLogin(const string &hostPort, const string &user, const string &pass);
    void handleJoinChannel(const string &channelName);
    void handleExitChannel(const string &channelName);
    void handleReport(const string &filePath);
    //need to implement summary ***********chen
    void handleSummary(const string &channelName, const string &user, const string &filePath);
    void handleLogout();

    //for handling receipt method
    void handleReceipt(int receiptId);
};