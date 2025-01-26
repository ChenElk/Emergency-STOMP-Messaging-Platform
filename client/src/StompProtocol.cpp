
#include "../include/StompProtocol.h"
#include <iostream>
#include <sstream>
#include <condition_variable>
#include <atomic>
#include <thread>
#include <chrono>
#include <algorithm>//for sort summary
#include <fstream>// for writing summary files
using namespace std;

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
