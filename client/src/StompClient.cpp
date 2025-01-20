#include <iostream>
#include <string>
#include <stdlib.h>
#include <boost/asio.hpp>
#include "../include/ConnectionHandler.h"

int main(int argc, char *argv[]) {

//make usre we have got 2 parameters- server adress and the port
	if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <server_host> <server_port>" << std::endl;
        return -1;
    }

	 std::string host = argv[1];
    short port = std::stoi(argv[2]);
//creat the connection
    ConnectionHandler connectionHandler(host, port);

    if (!connectionHandler.connect()) {
        std::cerr << "Failed to connect to server." << std::endl;
        return 1;
    }

    std::cout << "Connected to STOMP server at " << host << ":" << port << std::endl;
//save data from the user to command
    while (true) {//or while 1 im not sure
		const short bufsize = 1024;
        char buf[bufsize];

		//read from client
        std::cin.getline(buf, bufsize);
        std::string command(buf);

		//if we got exit
        if (command == "exit") {
            connectionHandler.disconnect();
            break;
        }
		//send the fame to the server
        if (!connectionHandler.sendFrameAscii(command)) {
            std::cout << "Failed to send command. Exiting..." << std::endl;
            break;
        }
        std::cout << "Sent: " << command << std::endl;
		//get the response from the server
        std::string response;
        if (!connectionHandler.getFrameAscii(response)) {
            std::cout << "Failed to receive response. Exiting..." << std::endl;
            break;
        }

        std::cout << "Server response: " << response << std::endl;
    }

    return 0;
}

