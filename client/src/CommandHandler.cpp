#include "CommandHandler.h"
#include <iostream>
#include <sstream>


//constructor
CommandHandler::CommandHandler(ConnectionHandler& connectionHandler){
    this->connectionHandler;
}



void CommandHandler::handleUserInput(const string& host) {
    string command;
    while(true){
        getline(cin, command);
    }
}
