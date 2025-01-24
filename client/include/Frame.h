
#include <string>
#include <map>

class Frame {
private:
    std::string command;                           // Command of the frame
    std::map<std::string, std::string> headers;    // Headers of the frame
    std::string body;                              // Body of the frame

public:
    // Constructors
    Frame();
    Frame(const std::string &command, 
          const std::map<std::string, std::string> &headers, 
          const std::string &body);

    // Getters
    std::string getCommand() const;
    std::map<std::string, std::string> getHeaders() const;
    std::string getBody() const;

    // Serialize the Frame to a STOMP-compliant string
    std::string serialize() const;

    // Deserialize a raw STOMP frame string into a Frame object
    static Frame deserialize(const std::string &rawFrame);

    // Print the Frame (for debugging purposes)
    void print() const;
};
