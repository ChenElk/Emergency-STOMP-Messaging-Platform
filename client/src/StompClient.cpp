#include <iostream>
#include <thread>
#include <atomic>
#include <sstream>
#include "../include/ConnectionHandler.h"
#include "../include/CommandHandler.h"
#include "../include/StompProtocol.h"
#include "../include/Frame.h"

using namespace std;

atomic_bool isLoggedIn(false);
string activeUserName = "";

//receives a string and split it to vector of strings
vector<string>& split(string& str, char delimiter) {
    vector<string> nextLine;
    stringstream ss(str);
    string item;
    while (getline(ss, item, delimiter)) {
        if (!item.empty()) {
            nextLine.push_back(item);
        }
    }
    return nextLine;
}

bool login(const vector<string>& parts, ConnectionHandler*& connectionHandler, StompProtocol& protocol, thread& socketThread) {
    string hostport = parts[1];
    string loginHost = hostport.substr(0, hostport.find(':'));
    short loginPort = stoi(hostport.substr(hostport.find(':') + 1));
    string username = parts[2];
    string password = parts[3];

    // Reinitialize connection and protocol
    if (connectionHandler != nullptr) {
        delete connectionHandler;
        connectionHandler = nullptr;
    }

    connectionHandler = new ConnectionHandler(loginHost, loginPort);
    protocol.resetProtocol();

    if (!connectionHandler->connect()) {
        cerr << "Could not connect to server" << endl;
        delete connectionHandler;
        connectionHandler = nullptr;
        return false;
    }
    string& frame= Frame::ConnectFrame(username, password);
    if (!connectionHandler->sendFrameAscii(frame, '\0')) {
        cerr << "Failed to send CONNECT frame." << endl;
        delete connectionHandler;
        connectionHandler = nullptr;
        return false;
        delete frame; //do we need?*** chen
    }

    //start server thread
    if (socketThread.joinable()) {
        socketThread.join();
    }
    socketThread = thread(socketThreadLogic, connectionHandler, &protocol);
    activeUserName= username;
    isLoggedIn = true;
    cout << "Login successful"<< endl;
    return true;
}

void subscribe(const string& channelName){
    //change to generators*****chen
    string& frame= Frame::SubscribeFrame(channelName, id, receiptId);
    if (!connectionHandler->sendFrameAscii(frame, '\0')) {
        cerr << "Failed to send SUBSCRIBE frame." << endl;
        delete connectionHandler;
        connectionHandler = nullptr;
        return false;
        delete frame; //do we need?*** chen
    }
}
void unsubscribe(const string& channelName){
    //change to generators*****chen
    string& frame= Frame::UnsubscribeFrame(id, receiptId);
    if (!connectionHandler->sendFrameAscii(frame, '\0')) {
        cerr << "Failed to send SUBSCRIBE frame." << endl;
        delete connectionHandler;
        connectionHandler = nullptr;
        return false;
        delete frame; //do we need?*** chen
    }
}
void reportEvent(const string& filePath){

}
void summary(const string& channelName, const string& username, const string& filePath){

}
void logout(){
    string& frame= Frame::DisconnectFrame(id, receiptId);
    if (!connectionHandler->sendFrameAscii(frame, '\0')) {
        cerr << "Failed to send SUBSCRIBE frame." << endl;
        delete connectionHandler;
        connectionHandler = nullptr;
        return false;
        delete frame; //do we need?*** chen
    }
}

int main(int argc, char *argv[]) {

    atomic_bool isLoggedIn(false);
    StompProtocol protocol;
    ConnectionHandler* handler = nullptr; 
    thread socketThread;

    //main loop that handles the input from the user
    //we start the socket thread from this loop
    while(true){
        cout << "client started" << endl;
        string command;

        if(!getline(cin, command)){
            cerr << "Failed to read input." << endl;
            break;
        }
        else{
            //splits the command
            const vector<string>& parts = split(command, ' ');
            if (parts.empty()) {
                cerr << "Invalid command" << endl;
                continue;
            }

            string cmd = parts[0];

            try{
                if (cmd == "login"){
                    if(parts.size()!=4){
                        cerr << "Usage: login {host:port} {username} {password}" << endl;
                        continue;
                    }
                    else if(isLoggedIn){
                        cerr << "The client is already logged in, log out before trying again" << endl;
                        continue;
                    }
                    else{
                        //this method creates the socket thread
                        login(parts,handler, protocol, socketThread);
                    }
                }
                else if (isLoggedIn) {
                    if (cmd == "join"){
                        if (parts.size() != 2) {
                            cerr << "Usage: join {channel_name}" << endl;
                            continue;
                        }
                        subscribe(parts[1]);
                    }
                    else if (cmd == "exit"){
                        if (parts.size() != 2) {
                            cerr << "Usage: exit {channel_name}" << endl;
                            continue;
                        }
                        unsubscribe(parts[1]);
                    }
                    else if (cmd == "report"){
                        if (parts.size() != 2) {
                            cerr << "Usage: report {file}" << endl;
                            continue;
                        }
                        reportEvent(parts[1]);
                    }
                    else if (cmd == "summary"){
                        if (parts.size() != 4) {
                            cerr << "Usage: summary {channel_name} {user} {file}" << endl;
                            continue;
                        }
                        summary(parts[1], parts[2], parts[3]);
                    }
                    else if (cmd == "logout") {
                        isLoggedIn= false;
                        logout();
                        break; //exit this loop when logout
                    }
                    else {
                        cerr << "Unknown command: " << cmd << endl;
                    }
                }
                else {
                    cerr << "you must login first" << endl;
                    continue;
                }
            } 
            catch (const exception& e) {
                cerr << "Error: " << e.what() << endl;
            } 
        }
    }
}