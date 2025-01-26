#pragma once

#include "../include/StompProtocol.h"
#include <iostream>
#include <sstream>
#include <condition_variable>
#include <atomic>
#include <thread>
#include <chrono>
#include <algorithm>//for sort summary
#include <fstream>// for writing summary files
#include "../include/ConnectionHandler.h"
#include "../include/event.h"
using namespace std;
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

public:/******yarden********** */
    StompProtocol(); //constructor
    ~StompProtocol(); //destructor

    void run();
    void socketLoop();// read frames from server

    //procces the user input
    void processUserCommand(const string &line);

    //process frames from the server
    void processServerFrame(const string &frame);

    //for handling receipt methods
    void handleReceipt(int receiptId);

//constructor
StompProtocol::StompProtocol()
: connectionHandler(nullptr),connected(false),userName(""),subIdCounter(0),receiptCounter(0),
  receiptToAction(), channelToSubId(), allEvents(){}

//destructor
StompProtocol::~StompProtocol() {
    if (connectionHandler != nullptr) {
        connectionHandler->close(); //close the socket
        delete connectionHandler;
        connectionHandler = nullptr;
    }
}

bool StompProtocol::isLoggedIn() const
{
    return loggedIn;
}

void StompProtocol::setLoggedIn(bool status)
{
    loggedIn = status;
}

const string &StompProtocol::getUsername() const
{
    return username;
}

void StompProtocol::setUsername(const string &user)
{
    username = user;
}
int StompProtocol::getLogOutId()
{
    return logOutId;
}
void StompProtocol::setLogOutId(const int id)
{
    logOutId = id;
}
int StompProtocol::getReciptId()
{
    return reciptId;
}
void StompProtocol::setReciptId(const int id)
{
    reciptId = id;
}