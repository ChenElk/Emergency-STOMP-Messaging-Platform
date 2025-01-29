#pragma once
#include <thread>
#include <atomic>
#include <set>
#include <mutex>
#include <condition_variable>
#include "../include/ConnectionHandler.h"
#include "../include/event.h"

class StompProtocol{
private:
    ConnectionHandler* connectionHandler;
    std::atomic<bool> connected;  //if the client is logged in
    std::atomic<bool> shouldTerminate;  //if the client should terminate
    std::string userName; //active user
    std::thread socketThread; //the thread that handles recieved frames

    std::condition_variable receiptCondition;
    std::mutex receiptMutex;
    bool receiptProcessed;

    std::atomic<bool> sendDisconnect;

    int subIdCounter; //generator for subscription id
    int receiptCounter; //generator for receipt id

    //map the receiptId to the action and channel
    std::map<int, std::pair<std::string, std::string>> receiptToAction;
    // map the channel name and subscriptionId
    std::map<std::string, int> channelToSubId;

    //map that sorts a chanel name, with <username>, <vector of events that reported by it in the current chanel>
    std::map<std::string, std::map<std::string, std::vector<Event>>> allEvents;

    //channels we are currently subscribed to
    std::set<std::string> subscribedChannels;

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

    //convert the epoch to string
    std::string epoch_to_date(int seconds);

    void reset();

    //void handleLogoutSocket();
};
