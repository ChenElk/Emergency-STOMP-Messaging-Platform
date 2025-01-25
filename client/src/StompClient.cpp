#include <iostream>
#include <thread>
#include <atomic>
#include "ConnectionHandler.h"
#include "CommandHandler.h"

using namespace std;


int main(int argc, char *argv[]) {
	
	if (argc < 3) {
	cerr << "Usage: " << argv[0] << " host port" << endl << endl;
	return -1;
    }

	//retrieve the host and port
    string host = argv[1];
    short port = stoi(argv[2]);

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