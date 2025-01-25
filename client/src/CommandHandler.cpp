#include "CommandHandler.h"
#include <iostream>
#include <sstream>

using namespace std;


//constructor
CommandHandler::CommandHandler(ConnectionHandler& handler, atomic<bool>& isConnected)
    : connectionHandler(handler), isConnected(isConnected) {}

<<<<<<< HEAD
        
=======
// Handle user input
void CommandHandler::handleUserInput(const string& host) {
    string command;
    while (isConnected) {
        getline(cin, command);

        if (command.empty()) {
            cout << "No input provided. Please try again." << endl;
            continue;
        }

     /*   if (command == "exit") { // Example command
            isConnected = false;
            break;
        }*/

        istringstream inputStream(command);
        string firstWord;
        inputStream >> firstWord;

//need to implement
        if (command == "login"){
            login
        }

        if (command == "logout")

        if (command == "join")

        if (command == "exit")   

        if (command == "summary")

        if (command == "report")
>>>>>>> 229f3921f72aad5f116188bdbd2d5f96a7d9b875

        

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
    
