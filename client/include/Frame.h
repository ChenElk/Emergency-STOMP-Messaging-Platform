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
    Frame(const std::string &cmd = ""); // Default constructor with optional command



    // Getters and Setters
    void setCommand(const string &cmd);
    string getCommand() const;

    void addHeader(const string &key, const std::string &value);
    string getHeader(const string &key) const;

    void setBody(const string &body);
    string getBody() const;

    // Serialization and Parsing
    string serialize() const;

    //static Frame parse(const string &rawFrame); // Parse a raw frame string into a Frame object
};

#endif FRAME_H
