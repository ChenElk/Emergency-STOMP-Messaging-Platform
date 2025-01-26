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

using namespace std;
class StompProtocol{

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
