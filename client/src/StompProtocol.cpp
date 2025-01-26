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
        delete connectionHandler; //check if its enough for memory leaks*********chen
        connectionHandler = nullptr;
    }
}

void StompProtocol::run() {
    //start the socket thread
    thread socketThread(&StompProtocol::socketLoop, this);

    //this is the thread that handles the input from keyboard
    while (true) {
        string line;
        if (!getline(cin, line)) {
            break;
        }
        //execute the process user command method, that reads the input
        processUserCommand(line);
    }

    //waiting for the socket thread to finish
    socketThread.join();
}

void StompProtocol::socketLoop(){
    while (true) {
        if (!connected) {
            break;
        }

        string frame;
        //recieve the frame
        if (!connectionHandler->getFrameAscii(frame, '\0')) { //check if the delimiter is good *******chen
            //the connection is closed or error
            break;
        }
        processServerFrame(frame);
    }
    //if we end the loop, we no longer connected or have an error
    if (connected) {
        //we need to disconnect
        connected = false;
    }

    if (connectionHandler != nullptr) {
        connectionHandler->close();
    }
}

void StompProtocol::processUserCommand(const string &line) {
    stringstream input(line);
    vector<string> parts;
    string token;
    while (input >> token) {
        parts.push_back(token);
    }

    if (parts.empty()) {
        cerr<< "please provide a command" <<endl;
        return;
    }

    string command = parts[0];
    if (command == "login") {
        if (parts.size() != 4) {
            cerr << "Usage: login {host:port} {username} {password}" << endl;
            return;
        } else {
            handleLogin(parts[1], parts[2], parts[3]);
        }
    }
    else if (command == "join") {
        if (parts.size() != 2) {
            cerr << "Usage: join {channel_name}" << endl;
            return;
        } else {
            handleJoinChannel(parts[1]);
        }
    }
    else if (command == "exit") {
        if (parts.size() != 2) {
            cerr << "Usage: exit {channel_name}"  << endl;
            return;
        } else {
            handleExitChannel(parts[1]);
        }
    }
    else if (command == "report") {
        if (parts.size() != 2) {
            cerr << "Usage: report {file}"  << endl;
            return;
        } else {
            handleReport(parts[1]);
        }
    }
    else if (command == "summary") {
        if (parts.size() != 4) {
            cerr << "Usage: summary {channel_name} {user} {file}"  << endl;
            return;
        } else {
            handleSummary(parts[1], parts[2], parts[3]);
        }
    }
    else if (command == "logout") {
        handleLogout();
    }
    else {
        cout << "Unknown command" << endl;
    }
}
 //implement*************************************chen
void StompProtocol::processServerFrame(const string &frame) {
}