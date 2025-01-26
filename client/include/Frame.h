#ifndef FRAME_H
#define FRAME_H

#include <string>
#include <map>
#include <stream>
using namespace std;
class Frame
{
private:
    string command;                        // The STOMP command
    map<string, string> headers; // Frame headers in key-value format
    string body;                           // The body of the frame

public:
    // Constructors
    Frame(const string &cmd = ""); // Default constructor with optional command



    // Getters and Setters
    void setCommand(const string &cmd);
    string getCommand() const;

    void addHeader(const string &key, const string &value);
    string getHeader(const string &key) const;

    void setBody(const string &body);
    string getBody() const;

    // Serialization and Parsing
    string serialize() const;
//
static string& ConnectFrame(string& username, string& password);
static string& SubscribeFrame(string& destination, int id, int recipt);
static string& UnsubscribeFrame(int id, int recipt);
static string& DisconnectFrame(int recipt);
};

#endif FRAME_H
