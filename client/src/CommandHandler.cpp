#include "CommandHandler.h"
#include <iostream>
#include <sstream>

using namespace std;


//constructor
CommandHandler::CommandHandler(ConnectionHandler& handler, atomic<bool>& isConnected)
    : connectionHandler(handler), isConnected(isConnected) {}

        

        

/*
        if (!connectionHandler.sendLine(command)) {
            cerr << "Failed to send message to server." << endl;
            isConnected = false;
            break;
        }
    }
}

void CommandHandler::handleServerResponses(ConnectionHandler& connectionHandler, const string& host) {
    while (isConnected) {
        string response;
        if (!connectionHandler.getLine(response)) {
            cerr << "Disconnected from server." << endl;
            isConnected = false;
            break;
        }
        cout << "Server response: " << response << endl;
    }
}
*/
    
