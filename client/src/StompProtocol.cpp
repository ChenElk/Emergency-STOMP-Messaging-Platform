#include "../include/StompProtocol.h"
#include "../include/event.h"
#include <iostream>
#include <sstream>
#include <condition_variable>
#include <atomic>
#include <thread>
#include <chrono>
#include <algorithm>//for sort summary
#include <fstream>// for writing summary files
#include <set>
#include <ctime> //for epoch to date method

using namespace std;

//constructor
StompProtocol::StompProtocol()
: connectionHandler(nullptr),connected(false), shouldTerminate(false),userName(""),socketThread(), receiptCondition(), receiptMutex(),receiptProcessed(false),subIdCounter(0),receiptCounter(0),
  receiptToAction(), channelToSubId(), allEvents(), subscribedChannels(){}

//destructor
StompProtocol::~StompProtocol() {
    if (connectionHandler != nullptr) {
        connectionHandler->close(); //close the socket
        delete connectionHandler; //check if its enough for memory leaks*********chen
        connectionHandler = nullptr;
    }
}

void StompProtocol::run() {
    std::cout<< "client is running" << std::endl;

    //this is the thread that handles the input from keyboard
    while (true) {
        string line;
        if (!getline(cin, line)) {
            break;
        }
        cout<< "[run] get line succeed" << endl;
        //execute the process user command method, that reads the input
        processUserCommand(line);

        if (shouldTerminate) { //chen added
            cout<< "[run] breaking the loop" <<endl;
            break;
        }
    }
}

void StompProtocol::socketLoop(){
    try{
    std::cout << "[socketLoop] started." << std::endl;
    while (!shouldTerminate && connected){
        
        if (connectionHandler == nullptr) {
            //std::cerr << "[socketLoop] connectionHandler is null, exiting loop" << std::endl;
            break;
        }
        
        string frame;
        //recieve the frame
        bool success = connectionHandler->getFrameAscii(frame, '\0'); //check if the delimiter is good *******chen
            
        if (!success) {//the connection is closed or error
            //std::cerr << "[socketLoop] reading from server failed => break" << std::endl;
            break;
        }

        std::cout << "[socketLoop] Received frame: " << frame << std::endl;
        processServerFrame(frame);
    }
    //if we end the loop, we no longer connected or have an error
    if (connected) {
        //we need to disconnect
        connected = false;
    }

    //closing the socket
    if (connectionHandler == nullptr) {
    std::cerr << "[socketLoop] connectionHandler is null, exiting loop" << std::endl;
    }
    else {
        connectionHandler->close();
    }

    std::cout << "[socketLoop] ended." << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "[socketLoop] Exception: " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "[socketLoop] Unknown exception" << std::endl;
    }
}

void StompProtocol::processUserCommand(const string &line) {
    cout<< "[proc user command] " << line<< endl;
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
        //cout << "Unknown command" << endl;
        return;
    }
}

void StompProtocol::processServerFrame(const string &frame) {
    std::cout<< "[processServerFrame] recieved frame: " << frame << std::endl;

    //seperate the frame into lines
    vector<string> lines;

    stringstream frameString(frame);
    string singleLine;
    //figure out what to put here as a delimiter*****chen
    while (getline(frameString, singleLine, '\n')) {
        // strip possible \r at end if needed
        if (!singleLine.empty() && singleLine.back() == '\r') {
            singleLine.pop_back();
        }
        lines.push_back(singleLine);
    }

    if (lines.empty()) {
        return;
    }

    // The first line is the command
    string command = lines[0];
    map<string,string> headers;
    string body;
    int j = 0;
    // read headers until blank line
    for (int i = 1; i < (int)lines.size(); i=i+1) {
        const string &thisLine = lines[i];
        if (thisLine.empty()) {
            // its a blank line and the body starts next
            i++;
            j=i;
            break;
        }
        // parse "key:value"
        auto colonPos = thisLine.find(':');
        if (colonPos != string::npos) {
            string key = thisLine.substr(0, colonPos);
            string value = thisLine.substr(colonPos+1);
            headers[key] = value;
        }
    }
    //the rest is the body
    for (; j < (int)lines.size(); j++) {
        body += lines[j];
        if (j+1 < (int)lines.size()) {
            body += "\n";
        }
    }

    //handle the command
    //the server accepted our CONNECT
    if (command == "CONNECTED") {
        cout << "Login successful" << endl;
    }
    //we got a message from a subscription
    //we need to add it to the allEvents map
    else if (command == "MESSAGE") {
        string dest = headers["destination"];
        if (!dest.empty() && dest[0] == '/') {
            dest = dest.substr(1); // remove the '/'
        }

        // parse the event
        Event event = Event::parseEventFromBody(dest, body);

        string ownerUser = event.getEventOwnerUser();

        //push in allEvents map
        allEvents[dest][ownerUser].push_back(event);
    }
    //we got a receipt frame
    else if (command == "RECEIPT") {
        string receiptidStr = headers["receipt-id"];
        if (!receiptidStr.empty()) {
            int receiptId = stoi(receiptidStr);
            handleReceipt(receiptId);
        }
    }
    //we got an error frame
    //we need to close the connection
    else if (command == "ERROR") {
        string msg = headers["message"];
        cerr << msg << endl;

        //sends disconnect frame for gracefull sutdown
        handleLogout();

    }
    else {
        // unknown command
        cerr << "Unknown STOMP frame command: _" << command <<"_"<< endl;
    }
}

void StompProtocol::sendFrame(const string &frame) {
    if (connectionHandler != nullptr) {
        connectionHandler->sendFrameAscii(frame, '\0'); //check if the delimiter is good******chen
    }
}

void StompProtocol::handleLogin(const string &hostPort, const string &username, const string &password) {
    if (connected) {
        cout << "The client is already logged in, log out before trying again" << endl;
        return;
    }

    //split host:port
    string host = hostPort.substr(0, hostPort.find(':'));
    short port = stoi(hostPort.substr(hostPort.find(':') + 1));

    //create new connectionHandler for this session
    if (connectionHandler != nullptr) {
        delete connectionHandler;
        connectionHandler = nullptr;
    }
    connectionHandler = new ConnectionHandler(host, port);

    //trying to connect to the socket
    if (!connectionHandler->connect()) {
        cout << "Could not connect to server" << endl;
        delete connectionHandler;
        connectionHandler = nullptr;
        return;
    }

    //this username is active
    userName = username;
    connected = true;
    shouldTerminate = false;

    //initialize the thread
    cout<< "create the socket thread" << endl;
    socketThread = thread(&StompProtocol::socketLoop, this);
    //socketThread.detach(); //join the thread

    // craete CONNECT frame
    stringstream frame;
    frame << "CONNECT\n"
          << "accept-version:1.2\n"
          << "host:stomp.cs.bgu.ac.il\n"
          << "login:" << username << "\n"
          << "passcode:" << password << "\n"
          << "\n"
          << '\0';

    //send the frame
    sendFrame(frame.str());
    //now we are waiting for CONNECTED frame
}

void StompProtocol::handleJoinChannel(const string &channelName) {
    if (!connected) {
        cout << "Not connected to server. Please login first." << endl;
        return;
    }

    ++subIdCounter;
    ++receiptCounter;

    int subscriptionId = subIdCounter;
    int receiptId = receiptCounter;

    //map the subscription id to this channel
    channelToSubId[channelName] = subscriptionId;

    //chen**********************
    // create a pair and add it to the receiptToAction map
    receiptToAction[receiptId] = make_pair("JOIN", channelName);

    // create SUBSCRIBE frame
    stringstream frame;
    frame << "SUBSCRIBE\n"
          << "destination:/" << channelName << "\n"
          << "id:" << subscriptionId << "\n"
          << "receipt:" << receiptId << "\n"
          << "\n"
          << '\0';

    //send the frame
    sendFrame(frame.str());
}

void StompProtocol::handleExitChannel(const string &channelName) {
    if (!connected) {
        cout << "Not connected to server. Please login first." << endl;
        return;
    }

    // find subscriptionId
    if (channelToSubId.find(channelName) == channelToSubId.end()) {
        cout << "You are not subscribed to " << channelName << endl;
        return;
    }
    int subId = channelToSubId[channelName];
    ++receiptCounter;
    int receiptId = receiptCounter;

    // create a pair and add it to the receiptToAction map
    receiptToAction[receiptId] = make_pair("EXIT", channelName);

    //create UNSUBSCRIBE frame
    stringstream frame;
    frame << "UNSUBSCRIBE\n"
          << "id:" << subId << "\n"
          << "receipt:" << receiptId << "\n"
          << "\n"
          << '\0';

    sendFrame(frame.str());
}

void StompProtocol::handleReport(const string &filePath) {
    if (!connected) {
        cout << "Not connected to server. Please login first." << endl;
        return;
    }

    //prase the json file
    names_and_events eventsAndName = parseEventsFile(filePath);
    string channelName = eventsAndName.channel_name;

    //check if the user is subscribe to this chanel
    if (subscribedChannels.find(channelName) == subscribedChannels.end()) {
        cout << "user is not subscribed to channel " << channelName << endl;
        return;
    }

    //for each event creates a SEND frame
    for (auto &event : eventsAndName.events) {
        event.setEventOwnerUser(userName);

        //create a SEND frame
        stringstream frame;
        frame << "SEND\n"
              << "destination:/" << channelName << "\n"
              << "user:" << userName << "\n"
              << "city:" << event.get_city() << "\n"
              << "event name:" << event.get_name() << "\n"
              << "date time:" << event.get_date_time() << "\n";

        // general information:
        frame << "general information:\n";
        for (auto &pair : event.get_general_information()) {
            frame << " " << pair.first << ":" << pair.second << "\n";
        }

        // description:
        frame << "description:\n"
              << event.get_description() << "\n"
              << "\n"
              << '\0';

        //send the frame
        sendFrame(frame.str());

        //store the event for further use in summary method
        allEvents[channelName][userName].push_back(event);
    }
}

void StompProtocol::handleSummary(const string &channelName, const string &user, const string &filePath) {
    
    //retrieve the vector of events that the user reported to this channel
    vector<Event> &vector = allEvents[channelName][user];
    if (vector.empty()) {
        cout << "No events found for channel '" << channelName << "' user '" << user << "'" << endl;
    }

    //sort by date_time ascending, then event_name lexicographically
    //with the method sort
    sort(vector.begin(), vector.end(), [](const Event &a, const Event &b){
        if (a.get_date_time() == b.get_date_time()) {
            return a.get_name() < b.get_name();
        }
        return a.get_date_time() < b.get_date_time();
    });

    int total = (int)vector.size(); //number of events
    int countActive = 0; //how much active events
    int countForces = 0; //how much events have forces=true

    //iterate over the vector and update the counts
    for (auto &currEvent : vector) {
        const auto &info = currEvent.get_general_information();
        auto isActive = info.find("active");
        
        //if the event is active, increment the counter
        if (isActive != info.end() && isActive->second == "true") {
            countActive++;
        }

        //if there are forces, increment the counter
        auto isForces = info.find("forces_arrival_at_scene");
        if (isForces != info.end() && isForces->second == "true") {
            countForces++;
        }
    }

    //write to file
    ofstream outFile(filePath, ios::trunc); //if the file exists, overwrite it
    if (!outFile.is_open()) {
        cerr << "Failed to open summary file: " << filePath << endl;
        return;
    }

    outFile << "Channel " << channelName << "\n";
    outFile << "Stats:\n";
    outFile << "Total: " << total << "\n";
    outFile << "active: " << countActive << "\n";
    outFile << "forces arrival at scene: " << countForces << "\n\n";

    outFile << "Event Reports:\n";
    for (size_t i=0; i<vector.size(); i++) {
        const Event &currEvent = vector[i];
        outFile << "Report_" << (i+1) << ":\n";
        outFile << "city: " << currEvent.get_city() << "\n";
        
        // convert time to local time
        outFile << "date time: " << epoch_to_date(currEvent.get_date_time()) << "\n";
        outFile << "event name: " << currEvent.get_name() << "\n";

        // summary the description
        string description = currEvent.get_description();
        if (description.size() > 27) {
            string subDes = description.substr(0, 27);
            outFile << "summary: " << subDes << "..." << "\n";
        } else {
            outFile << "summary: " << description << "\n";
        }
        outFile << "\n";
    }

    outFile.close();
    cout << "Wrote summary to " << filePath << endl;
}


void StompProtocol::handleLogout() {
    if (!connected) {
        cout << " Not connected, can't logout" << endl;
        return;
    }

    ++receiptCounter;
    int receiptId = receiptCounter;
    receiptToAction[receiptId] = make_pair("LOGOUT", "");

    //create DISCONNECT frame
    stringstream frame;
    frame << "DISCONNECT\n"
          << "receipt:" << receiptId << "\n"
          << "\n"
          << '\0';

    sendFrame(frame.str());
    cout << "[handleLogout] DISCONNECT frame sent with receiptId: " << receiptId << endl;

    //we wait for RECEIPT from server

    std::unique_lock<std::mutex> lock(receiptMutex);
    //cout << "[handleLogout] Waiting for RECEIPT frame..." << endl;

    receiptCondition.wait(lock, [this]() {
        cout << "[handleLogout] Receipt condition evaluated: " << receiptProcessed << endl;
        return receiptProcessed;
    });

    if (socketThread.joinable()) {
        //std::cout << "[handleLogout] joining socketThread now\n";
        socketThread.join();
    } 

    reset();
    std::cout << "[handleLogout] completed graceful shutdown.\n";

}


void StompProtocol::handleReceipt(int receiptId) {
    cout << "[handleReceipt] Received receiptId: " << receiptId << endl;

    auto it = receiptToAction.find(receiptId);
    if (it == receiptToAction.end()) {
        // unknown receipt
        return;
    }
    // the stored pair: ("JOIN","fire_dept") or ("EXIT","fire_dept") or ("LOGOUT","")
    string action = it->second.first;
    string param  = it->second.second;

    if (action == "JOIN") {
        cout << "Joined channel " << param << endl;
        subscribedChannels.insert(param);
    }
    else if (action == "EXIT") {
        cout << "Exited channel " << param << endl;
        // remove from map and subscription set
        subscribedChannels.erase(param);
        channelToSubId.erase(param);
    }
    else if (action == "LOGOUT") {
        
        //cout << "[handleReceipt] Server acknowledged LOGOUT" << endl;

        connected = false;
        shouldTerminate = true;
        cout << "[handle receipt] should terminate is true" << endl;
        //the server acknowledges our DISCONNECT
        cout << "Disconnected from server" << endl;

        {
        std::lock_guard<std::mutex> lock(receiptMutex);
        receiptProcessed = true;
        cout << "[handleReceipt] Receipt processed set to true" << endl;

        }

        cout << "[handleReceipt] Notified waiting thread" << endl;
        receiptCondition.notify_one();

        /*if (socketThread.joinable()) {
            cout << "[handleReceipt] Joining socket thread before reset" << endl;

            socketThread.join(); // Wait for the thread to finish
            cout << "[handleReceipt] Socket thread joined" << endl;

        } */
        //cout << "[handleReceipt] Calling reset after LOGOUT receipt" << endl;
        //resets all the fields
        //reset();
        
    }

    //remove from the map
    receiptToAction.erase(it);
}


string StompProtocol::epoch_to_date(int seconds) {
    time_t rawTime = static_cast<time_t>(seconds); //convert to time_t

    struct tm* timeInfo = localtime(&rawTime); //convert to local time
    if (!timeInfo) {
        return "Invalid date";
    }

    char buffer[20];
    strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M", timeInfo);

    return string(buffer);
}

void StompProtocol::reset(){
    cout << "[reset] Starting reset process" << endl;

    connected.store(false);
    shouldTerminate.store(false);
    
    userName.clear();
    cout << "[reset] Locking receiptMutex..." << endl;

    
        //std::lock_guard<std::mutex> lock(receiptMutex);
        receiptProcessed = false;
        cout << "[reset] receiptProcessed set to false." << endl;
    

    cout << "[reset] receiptMutex unlocked." << endl;
    cout << "[reset] receiptToAction size before clear: " << receiptToAction.size() << endl;
    receiptToAction.clear();
    cout << "[reset] receiptToAction cleared." << endl;
    cout << "[reset] channelToSubId size before clear: " << channelToSubId.size() << endl;
    channelToSubId.clear();
    cout << "[reset] channelToSubId cleared." << endl;
    cout << "[reset] subscribedChannels size before clear: " << subscribedChannels.size() << endl;
    subscribedChannels.clear();
    cout << "[reset] subscribedChannels cleared." << endl;

    cout << "[reset] Reset process completed" << endl;
}