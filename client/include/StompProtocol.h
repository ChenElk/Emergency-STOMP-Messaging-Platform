<<<<<<< HEAD
#pragma once

#include "../include/ConnectionHandler.h"
#include "../include/event.h"

class StompProtocol{
private:
    ConnectionHandler* connectionHandler;
    bool connected;  //if the client is logged in
    std::string userName; //active user

    int subIdCounter; //generator for subscription id
    int receiptCounter; //generator for receipt id

    //map the receiptId to the action and channel
    std::map<int, pair<string,string>> receiptToAction;
    // map the channel name and subscriptionId
    std::map<string, int> channelToSubId;

    //map that sorts a chanel name, with <username>, <vector of events that reported by it in the current chanel>
    std::map<string, map<string, vector<Event>>> allEvents;

public:
    StompProtocol(); //constructor
    ~StompProtocol(); //destructor
    StompProtocol(const StompProtocol&) = delete; //copy constructor
    StompProtocol& operator=(const StompProtocol&) = delete; //copy assignment operator

    void run();
    void socketLoop();// read frames from server

    //procces the user input
    void processUserCommand(const std::string &line);

    //process frames from the server
    void processServerFrame(const std::string &frame);

    //send the frame within the connection handler
    void sendFrame(const std::string &frame);

    void handleLogin(const std::string &hostPort, const std::string &user, const std::string &pass);
    void handleJoinChannel(const std::string &channelName);
    void handleExitChannel(const std::string &channelName);
    void handleReport(const std::string &filePath);
    //need to implement summary ***********chen
    void handleSummary(const std::string &channelName, const std::string &user, const std::string &filePath);
    void handleLogout();

    //for handling receipt method
    void handleReceipt(int receiptId);
};
=======
#pragma once

#include <string>
#include <map>
#include <vector>

#include "../include/ConnectionHandler.h"
#include "../include/event.h"

class StompProtocol{
private:
    ConnectionHandler* connectionHandler;
    bool connected;  //if the client is logged in
    std::string userName; //active user

    int subIdCounter; //generator for subscription id
    int receiptCounter; //generator for receipt id

    //map the receiptId to the action and channel
    std::map<int, std::pair<std::string, std::string>> receiptToAction;    // map the channel name and subscriptionId
    std::map<std::string, int> channelToSubId;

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

#endif
>>>>>>> 600d42028fc38f8a2a211603229911e82e50eff7
