#include "StompProtocol.h"
#include <iostream>
#include <sstream>
#include <atomic>
#include <unordered_map>
#include <mutex>
#include <vector>
#include <map>
#include <thread>

StompProtocol::StompProtocol()
    : nextSubId_(1), nextReceiptId_(1), isLoggedIn_(false), connected_(false) {}

StompProtocol::~StompProtocol() {}

void StompProtocol::processServerFrame(const Frame& frame) {
    string command = frame.getCommand();

    if (command == "CONNECTED") {
        processConnectFrame(frame);
    }
    else if (command == "MESSAGE") {
        handleEventFrame(frame);
    }
    else if (command == "DISCONNECTED") {
        processDisconnectFrame(frame);
    }
    else if (command == "SUBSCRIBE") {
        processSubscribeFrame(frame);
    }
    else if (command == "UNSUBSCRIBE") {
        processUnsubscribeFrame(frame);
    }
    else {
        cout << "Unknown frame received: " << command << endl;
    }
}

void StompProtocol::processConnectFrame(const Frame& frame) {
    isLoggedIn_ = true;
    cout << "Successfully connected to the server." << endl;
}

void StompProtocol::processDisconnectFrame(const Frame& frame) {
    isLoggedIn_ = false;
    connected_ = false;
    cout << "Disconnected from the server." << endl;
}

void StompProtocol::processSubscribeFrame(const Frame& frame) {
    string channel = frame.getHeader("destination");
    int subId = stoi(frame.getHeader("id"));
    channelToSubId_[channel] = subId;
    cout << "Subscribed to channel " << channel << endl;
}

void StompProtocol::processUnsubscribeFrame(const Frame& frame) {
    string channel = frame.getHeader("destination");
    channelToSubId_.erase(channel);
    cout << "Unsubscribed from channel " << channel << endl;
}
