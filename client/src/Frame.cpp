#include "Frame.h"
#include <sstream>
#include <stdexcept>
#include <iostream>
using namespace std;

// Constructor
Frame::Frame(const string &cmd)
    : command(cmd), headers(), body() {}

/*// Setters and Getters
void Frame::setCommand(const string &cmd) {
    command = cmd;
}

string Frame::getCommand() const {
    return command;
}

void Frame::addHeader(const string &key, const string &value) {
    headers[key] = value;
}

string Frame::getHeader(const string &key) const {
    auto it = headers.find(key);
    if (it != headers.end()) {
        return it->second;
    } else {
        throw runtime_error("Header key not found: " + key);
    }
}

void Frame::setBody(const string &bodyContent) {
    body = bodyContent;
}

string Frame::getBody() const {
    return body;
}
*/
// Serialization: Converts the Frame object into a STOMP frame string
string Frame::serialize() const {
    ostringstream oss;
}
<<<<<<< HEAD

=======
>>>>>>> 229f3921f72aad5f116188bdbd2d5f96a7d9b875
static string Frame::ConnectFrame(string username, string password){
        string connectFrame = "CONNECT\n"+ 
        "accept-version: " + "1.2\n" +
        "host: "+ "stomp.cs.bgu.ac.il\n" +
        "login: "+username+
        "passcode: "+password+ "\n\n" +'\0';
	return connectFrame;
}

<<<<<<< HEAD

=======
static string Frame::SubscribeFrame(string destination, int id, int recipt){
        string SubscribeFrame = "SUBSCRIBE\n"+ 
        "destination: /" + destination +"\n" +
        "id: "+ id +"\n" +
        "recipt: "+recipt+"\n\n" +'\0';
	return SubscribeFrame;
}

static string Frame::UnsubscribeFrame(int id, int recipt){
        string UnSubscribeFrame = "UNSUBSCRIBE\n"+ 
        "id: "+ id +"\n" +
        "recipt: "+recipt+"\n\n" +'\0';
	return UnSubscribeFrame;
}
static string Frame::DisconnectFrame(int recipt){
        string DisConnectFrame = "DISCONNECT\n"+ 
        "recipt: "+recipt+"\n\n" +'\0';
	return UnSubscribeFrame;
}
>>>>>>> 229f3921f72aad5f116188bdbd2d5f96a7d9b875
