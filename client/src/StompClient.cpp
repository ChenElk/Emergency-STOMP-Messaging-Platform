
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <boost/asio.hpp>
#include "../include/ConnectionHandler.h"

//for syncing and prevent endless loop
std::atomic<bool> shouldTerminate(false);

// response handler
void handleServerResponses(ConnectionHandler& connectionHandler) {
    while (!shouldTerminate.load()) {
        std::string response;

        if (!connectionHandler.getFrameAscii(response)) {
            std::cerr << "Error: Failed to receive response. Exiting response thread..." << std::endl;
            shouldTerminate.store(true); //if the server end the connection, end 
            break;
        }

        std::cout << "Server response: " << response << std::endl;


    }
}

//input from user handler
void handleUserInput(ConnectionHandler& connectionHandler, const std::string& host) {
    const short bufsize = 1024;
    char buf[bufsize];
    bool loggedIn = false;

    while (!shouldTerminate.load()) {
        std::cin.getline(buf, bufsize);
        std::string command(buf);
		//login can do any time
 		if (command == "login") {
   		 if (loggedIn) {
        	std::cout << "Already logged in." << std::endl;
   		 } else {
			std::string frame = "CONNECT\naccept-version:1.2\nhost:" + host + "\n\n\0";
			if (connectionHandler.sendFrameAscii(frame)) {
				std::cout << "Login request sent. Waiting for server response..." << std::endl;
				std::string response;
				if (connectionHandler.getFrameAscii(response)) {
					if (response.find("CONNECTED") != std::string::npos) {
						std::cout << "Login successful." << std::endl;
						loggedIn = true;
					} else {
						std::cerr << "Login failed. Server response: " << response << std::endl;
					}
				} else {
					std::cerr << "Failed to receive login response from server." << std::endl;
				}
			} else {
				std::cerr << "Failed to send login request." << std::endl;
			}
		}
}

		//all other commands
		//can do if user logged in
		else(loggedIn){

        if (command == "join") {
			std::string destination = command.substr(5);
			std::string frame = "SUBSCRIBE\ndestination:" + destination + "\nid:0\n\n";
			if (connectionHandler.sendFrameAscii(frame)) {
				std::string receipt;
				if (connectionHandler.getFrameAscii(receipt)) {
					std::cout << "Joined channel: " << channel << std::endl;
				} 
				else {
					std::cerr << "Failed to receive receipt for join request." << std::endl;
				}
			} 
			else {
				std::cerr << "Failed to join destination: " << destination << std::endl;
			}
        }
        
 		if (command == "exit") {
      
			std::string frame = "UNSUBSCRIBE\nid:1\nreceipt:unsub-1\n\n\0";

			if (connectionHandler.sendFrameAscii(frame)) {
				std::string receipt;
				if (connectionHandler.getFrameAscii(receipt)) {
					std::cout << "Exited channel successfully." << std::endl;
				} else {
					std::cerr << "Failed to receive receipt for exit request." << std::endl;
				}
			} else {
				std::cerr << "Failed to send exit request." << std::endl;
			
			}
        }

		if (command == "report") {
			std::string fileName = command.substr(7);
			std::ifstream file(fileName);

			if (!file.is_open()) {
				std::cerr << "Failed to open file: " << fileName << std::endl;
			} else {
				std::string channel, event;
				std::ostringstream eventsStream;

				while (std::getline(file, event)) {
					
					eventsStream << event << "\n";
				}

				file.close();

				// create SEND Frame
				std::string frame = "SEND\ndestination:/channel/reports\n\n" + eventsStream.str() + "\0";
				if (connectionHandler.sendFrameAscii(frame)) {
					std::cout << "Report sent successfully for channel." << std::endl;
				} else {
					std::cerr << "Failed to send report." << std::endl;
				}
    }
        }
		if (command == "summary") {//***************************need to do it*************** */
			std::string frame = "SUMMARY\n\n\0";
                if (connectionHandler.sendFrameAscii(frame)) {
                    std::cout << "Summary request sent." << std::endl;
                } else {
                    std::cerr << "Failed to send summary request." << std::endl;
                }
 
        }
 		if (command == "logout") {
           std::string frame = "DISCONNECT\n\n\0";
                if (connectionHandler.sendFrameAscii(frame)) {
					std::string receipt;
					if (connectionHandler.getFrameAscii(receipt)) {

                    std::cout << "Logout success." << std::endl;
			        connectionHandler.disconnect();

                    loggedIn = false; //update loggedin state
                	}	
				}
				 else {
                    std::cerr << "Failed to send logout request." << std::endl;
                }
        }
		else {
            std::cerr << "Unknown command: " << command << std::endl;
        }
	}
	else{
		 std::cerr << "You must be logged in." << std::endl;

	}

		}
        if (!connectionHandler.sendFrameAscii(command)) {
            std::cerr << "Error: Failed to send command. Exiting input thread..." << std::endl;
            shouldTerminate.store(true);
            break;
        }

        std::cout << "Sent: " << command << std::endl;
    }
}

int main(int argc, char* argv[]) {
//check parameters
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <server_host> <server_port>" << std::endl;
        return -1;
    }

    std::string host = argv[1];
    short port = std::stoi(argv[2]);

//connect to server
    ConnectionHandler connectionHandler(host, port);
    if (!connectionHandler.connect()) {
        std::cerr << "Failed to connect to server." << std::endl;
        return 1;
    }

    std::cout << "Connected to STOMP server at " << host << ":" << port << std::endl;

    //creat threads
    std::thread socketThread(handleServerResponses, std::ref(connectionHandler));
    std::thread inputThread(handleUserInput, std::ref(connectionHandler));

    //wait for ending threads
    socketThread.join();
    inputThread.join();

    std::cout << "Client shut down gracefully." << std::endl;
    return 0;
}
