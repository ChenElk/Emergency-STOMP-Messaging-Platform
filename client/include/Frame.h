
#include <string>
#include <map>

class Frame {
private:
    string command;                           
    map<string, string> headers;
    string body;                             

public:
    //Constructors
    Frame();
    Frame(const string &command, const map<string, string> &headers, const string &body);

    //Getters
    string getCommand() const;
    map<string, string> getHeaders() const;
    string getBody() const;

    // Serialize the Frame to a STOMP-compliant string
    string serialize() const;

    // Deserialize a raw STOMP frame string into a Frame object
    static Frame deserialize(const string &rawFrame);

    // Print the Frame (for debugging purposes)
    void print() const;
};
