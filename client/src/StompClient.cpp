using namespace std;

int main(int argc, char *argv[]) {
	
	if (argc < 3) {
	cerr << "Usage: " << argv[0] << " host port" << endl << endl;
	return -1;
    }

	//retrieve the host and port
    string host = argv[1];
    short port = stoi(argv[2]);

	//create a connection handler
    ConnectionHandler connectionHandler(host, port);

	//connect to server
    if (!connectionHandler.connect()) {
        cerr << "Failed to connect to server." << endl;
        return 1;
    }

    cout << "Connected to STOMP server at " << host << ":" << port << endl;

    //creat threads
	//figure out what to pass**********************chen
    thread socketThread(handleServerResponses, ref(connectionHandler));
    thread inputThread(handleUserInput, ref(connectionHandler));

    //wait for ending threads
    socketThread.join();
    inputThread.join();

    cout << "Client shut down gracefully." << endl;
    return 0;
}