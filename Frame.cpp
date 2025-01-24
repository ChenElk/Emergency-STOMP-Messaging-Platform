#include <string>
#include <map>
#include <sstream>

class Frame {
private:
    std::string command;                           
    std::map<std::string, std::string> headers;  // Headers of the frame
    std::string body;                         
    

public:
    // Constructors
    Frame() = default;

    Frame(const std::string &command, 
          const std::map<std::string, std::string> &headers = {}, 
          const std::string &body = "")
        : command(command), headers(headers), body(body) {}

    // Getters
    std::string getCommand() const { return command; }
    std::map<std::string, std::string> getHeaders() const { return headers; }
    std::string getBody() const { return body; }

    // Serialize the Frame to a STOMP-compliant string
    std::string serialize() const {
        std::ostringstream oss;

        // Command
        oss << command << "\n";

        // Headers
        for (const auto &header : headers) {
            oss << header.first << ":" << header.second << "\n";
        }

        // Separator and Body
        oss << "\n" << body << "\0";

        return oss.str();
    }

    // Deserialize a raw STOMP frame string into a Frame object
    static Frame deserialize(const std::string &rawFrame) {
        std::istringstream iss(rawFrame);
        std::string line;

        // Parse command
        if (!std::getline(iss, line)) {
            throw std::invalid_argument("Invalid frame: Missing command.");
        }
        std::string command = line;

        // Parse headers
        std::map<std::string, std::string> headers;
        while (std::getline(iss, line) && !line.empty()) {
            size_t colonPos = line.find(':');
            if (colonPos == std::string::npos) {
                throw std::invalid_argument("Invalid frame: Malformed header.");
            }
            headers[line.substr(0, colonPos)] = line.substr(colonPos + 1);
        }

        // Parse body
        std::string body;
        while (std::getline(iss, line)) {
            body += line + "\n";
        }
        if (!body.empty() && body.back() == '\0') {
            body.pop_back();
        }

        return Frame(command, headers, body);
    }

    // Print the Frame (for debugging purposes)
    void print() const {
        std::cout << "Command: " << command << "\nHeaders:\n";
        for (const auto &header : headers) {
            std::cout << "  " << header.first << ": " << header.second << "\n";
        }
        std::cout << "Body:\n" << body << "\n";
    }
};

