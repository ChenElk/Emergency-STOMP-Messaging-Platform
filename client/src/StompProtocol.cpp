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
: connectionHandler(nullptr),connected(false), shouldTerminate(false),userName(""),socketThread(), receiptCondition(), receiptMutex(),receiptProcessed(false), sendDisconnect(false),subIdCounter(0),receiptCounter(0),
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
        cout<<"[run]"<<endl;
        if (sendDisconnect) {
            cout << "[run] Server sent an ERROR, disconnecting..." << endl;
            sendDisconnect = false;  // Reset flag after handling
            handleLogout();
            return; 
        }

        string line;
        if (!getline(cin, line)) {
            break;
        }
        //execute the process user command method, that reads the input
        processUserCommand(line);

        /*if (shouldTerminate) {
            break;
        }*/
    }
}

void StompProtocol::socketLoop(){
    try{
    while (!shouldTerminate){
        
        if (connectionHandler == nullptr) {
            break;
        }
        
        string frame;
        //recieve the frame
        bool success = connectionHandler->getFrameAscii(frame, '\0'); //check if the delimiter is good *******chen
            
        if (!success) {//the connection is closed or error
            break;
        }

        processServerFrame(frame);
    }
    //if we end the loop, we no longer connected or have an error
    if (connected) {
        //we need to disconnect
        connected = false;
    }

    //closing the socket
    if (connectionHandler == nullptr) {
        cerr << "[socketLoop] connectionHandler is null, exiting loop" << endl;
    }
    else {
        connectionHandler->close();
    }

    reset(); //reset the fields

    } catch (const std::exception& e) {
        std::cerr << "[socketLoop] Exception: " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "[socketLoop] Unknown exception" << std::endl;
    }
}

void StompProtocol::processUserCommand(const string &line) {
    stringstream input(line);
    cout<<"[processUserCommand]"<<endl;

    if (sendDisconnect) {
            cout << "[processUserCommand] Server sent an ERROR, disconnecting..." << endl;
            sendDisconnect = false;  // Reset flag after handling
            handleLogout(); 
    }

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
        cout << "Unknown command" << endl;
    }
}

void StompProtocol::processServerFrame(const string &frame) {
    cout<< "[preocessServerFrame] processing frame: " + frame <<endl;

    //seperate the frame into lines
    vector<string> lines;

    stringstream frameString(frame);
    string singleLine;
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
        if (ownerUser.empty()) {
            cerr << "[preocessServerFrame] Failed to extract owner user from event" << endl;
            return;
        }

        cout << "[preocessServerFrame] owner user is" << ownerUser << endl;

        //push in allEvents map
        allEvents[dest][ownerUser].push_back(event);
        cout << "[preocessServerFrame] Added event to channel '" << dest
             << "' for user '" << ownerUser << "'" << endl;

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
       /* if(msg == "User already logged in" || msg == "Wrong password" ){
            connected=false;
        }
        else{*/
            //sends disconnect frame for gracefull sutdown
        //handleLogout();
        //}
        sendDisconnect = true; //flag the main thread to send disconnect frame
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
    string portStr = hostPort.substr(hostPort.find(':') + 1);
    short port;

    try {
        port = stoi(portStr);
    } catch (invalid_argument& e) {
        cout << "host:port are illegal" << endl;
        return;
    } catch (out_of_range& e) {
        cout << "host:port are illegal" << endl;
        return;
    }

    if (host.length() < 7 || host.length() > 15 || port < 1) {
        cout << "host:port are illegal" << endl;
        return;
    }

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
    connected = true; //***problem chen
    //shouldTerminate = false; ***********not necessary -today

    //initialize the thread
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
            frame << pair.first << ":" << pair.second << "\n";
        }

        // description:
        frame << "description:\n"
              << event.get_description() << "\n"
              << "\n"
              << '\0';

        //send the frame
        sendFrame(frame.str());

        //store the event for further use in summary method
        //allEvents[channelName][userName].push_back(event);
    }
}

void StompProtocol::handleSummary(const string &channelName, const string &user, const string &filePath) {
    if(!connected){
        cout<< "Not connected to server. Please login first." <<endl;
        return;
    }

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
}


void StompProtocol::handleLogout() {
    cout << "[handlelogout]" << endl;

    if (!connected) {
        cout << "Not connected, can't logout" << endl;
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
    cout << "[handlelogout] send disconnect frame" << endl;

    //we wait for RECEIPT from server

    std::unique_lock<std::mutex> lock(receiptMutex);
    cout << "[handlelogout] Main thread waiting for receipt..." << endl;


    receiptCondition.wait(lock, [this]() {
        return receiptProcessed;
    });

    cout << "[waitForReceipt] Receipt received, main thread resumes." << endl;

    if (socketThread.joinable()) {
        socketThread.join();
    } 

    reset();
    return;
}


void StompProtocol::handleReceipt(int receiptId) {
    cout<<"[handle receipt]" + receiptId <<endl;
    auto it = receiptToAction.find(receiptId);
    if (it == receiptToAction.end()) {
        // unknown receipt
        return;
    }
    // the pair: ("JOIN","fire_dept") or ("LOGOUT","")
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
        cout<<"[handle receipt] command logout" <<endl;

        connected = false;
        shouldTerminate = true;
        //the server acknowledges our DISCONNECT
        cout << "Disconnected from server" << endl;

        {
        std::lock_guard<std::mutex> lock(receiptMutex);
        cout<< "[handle receipt] set receiptprocessed to true" <<endl;
        receiptProcessed = true;
        }

        receiptCondition.notify_one();
        cout<< "[handle receipt] notify the main thread" <<endl;
        return;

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
    connected.store(false);
    shouldTerminate.store(false);
    
    userName.clear();

    receiptProcessed = false;
    receiptToAction.clear();
    channelToSubId.clear();
    subscribedChannels.clear();
}
