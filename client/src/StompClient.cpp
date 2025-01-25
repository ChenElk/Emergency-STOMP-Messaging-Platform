#include <iostream>
#include <thread>
#include <atomic>
#include "ConnectionHandler.h"
#include "CommandHandler.h"
#include "StompClient.h"
#include "StompProtocl.h"

using namespace std;


int main(int argc, char *argv[]) {
	bool isValid= true;

    if (argc < 3) {
        cerr << "Usage: {program_name} {host} {port}" << endl;
        return 1;
    }

    string host = argv[1];
    short port = stoi(argv[2]);

    atomic_bool isLoggedIn(false);
    StompProtocol protocol;
    ConnectionHandler* handler = nullptr; 
    thread serverThread;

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
            vector<string> parts = split(command, ' ');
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
                        login(parts[2], parts[3]);
                    }
                    
                }
                else if (cmd == "join"){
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
                    logout();
                    break; //exit this loop when logout
                } 
                else {
                    cerr << "Unknown command: " << cmd << endl;
                }

            } 
            catch (const exception& e) {
                cerr << "Error: " << e.what() << endl;
            } 
        }
    }
}

bool StompClient::login(const vector<string>& parts, atomic_bool& isLoggedIn, ConnectionHandler*& connectionHandler, StompProtocol& protocol, thread& serverThread) {
    string hostport = parts[1];
    string loginHost = hostport.substr(0, hostport.find(':'));
    short loginPort = stoi(hostport.substr(hostport.find(':') + 1));
    string username = parts[2];
    string password = parts[3];

    // Reinitialize connection and protocol
    if (this.connectionHandler != nullptr) {
        delete connectionHandler;
        this.connectionHandler = nullptr;
    }

    connectionHandler = new ConnectionHandler(loginHost, loginPort);
    protocol.resetProtocol();

    if (!connectionHandler->connect()) {
        cerr << "Could not connect to server." << endl;
        delete connectionHandler;
        connectionHandler = nullptr;
        return false;
    }

    // Create and send CONNECT frame
    unordered_map<string, string> headers = {
        {"accept-version", "1.2"},
        {"host", "stomp.cs.bgu.ac.il"},
        {"login", username},
        {"passcode", password}
    };
    Frame connectFrame("CONNECT", headers, "");
    if (!connectionHandler->sendFrameAscii(connectFrame.serialize(), '\0')) {
        cerr << "Failed to send CONNECT frame." << endl;
        delete connectionHandler;
        connectionHandler = nullptr;
        return false;
    }

    // Start server thread
    if (socketThread.joinable()) {
        socketThread.join();
    }
    socketThread = thread(serverThreadLoop, connectionHandler, &protocol);

    isLoggedIn = true;
    cout << "Login successful"<< endl;
    return true;
}



void StompClient::subscribe(const string& channelName){

}
void StompClient::unsubscribe(const string& channelName){

}
void StompClient::reportEvent(const string& filePath){

}
void StompClient::summary(const string& channelName, const string& username, const string& filePath){

}
void StompClient::logout(){

}
/*


	//retrieve the host and port
    

    atomic<bool> isConnected(true);

	//create a connection handler
    ConnectionHandler connectionHandler(host, port);

	//connect to server
    if (!connectionHandler.connect()) {
        cerr << "Failed to connect to server." << endl;
        return 1;
    }

    cout << "Connected to STOMP server at " << host << ":" << port << endl;
    //create commandHandler /********yarden**** */
    CommandHandler commandHandler(connectionHandler, isConnected);

    //creat threads
	//figure out what to pass**********************chen
    //thread socketThread(&CommandHandler::handleServerResponses, &commandHandler);


    thread inputThread(&CommandHandler::handleUserInput, ref(connectionHandler));

    CommandHandler.handleServerResponses(ref(connectionHandler), host);

    //wait for ending threads
    socketThread.join();


    //inputThread.join();/**********not needed according to dan************* */

    cout << "Client shut down gracefully." << endl;
    return 0;
}