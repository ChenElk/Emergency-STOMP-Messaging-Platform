#include "../include/event.h"
#include "../include/json.hpp"
#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <cstring>

using namespace std;
using json = nlohmann::json;

Event::Event(std::string channel_name, std::string city, std::string name, int date_time,
             std::string description, std::map<std::string, std::string> general_information)
    : channel_name(channel_name), city(city), name(name),
      date_time(date_time), description(description), general_information(general_information), eventOwnerUser("")
{
}

Event::~Event()
{
}

void Event::setEventOwnerUser(std::string setEventOwnerUser) {
    eventOwnerUser = setEventOwnerUser;
}

const std::string &Event::getEventOwnerUser() const {
    return eventOwnerUser;
}

const std::string &Event::get_channel_name() const
{
    return this->channel_name;
}

const std::string &Event::get_city() const
{
    return this->city;
}

const std::string &Event::get_name() const
{
    return this->name;
}

int Event::get_date_time() const
{
    return this->date_time;
}

const std::map<std::string, std::string> &Event::get_general_information() const
{
    return this->general_information;
}

const std::string &Event::get_description() const
{
    return this->description;
}

Event::Event(const std::string &frame_body): channel_name(""), city(""), 
                                             name(""), date_time(0), description(""), general_information(),
                                             eventOwnerUser("")
{
    stringstream ss(frame_body);
    string line;
    string eventDescription;
    map<string, string> general_information_from_string;
    bool inGeneralInformation = false;
    while(getline(ss,line,'\n')){
        vector<string> lineArgs;
        if(line.find(':') != string::npos) {
            split_str(line, ':', lineArgs);
            string key = lineArgs.at(0);
            string val;
            if(lineArgs.size() == 2) {
                val = lineArgs.at(1);
            }
            if(key == "user") {
                eventOwnerUser = val;
            }
            if(key == "channel name") {
                channel_name = val;
            }
            if(key == "city") {
                city = val;
            }
            else if(key == "event name") {
                name = val;
            }
            else if(key == "date time") {
                date_time = std::stoi(val);
            }
            else if(key == "general information") {
                inGeneralInformation = true;
                continue;
            }
            else if(key == "description") {
                while(getline(ss,line,'\n')) {
                    eventDescription += line + "\n";
                }
                description = eventDescription;
            }

            if(inGeneralInformation) {
                general_information_from_string[key.substr(1)] = val;
            }
        }
    }
    general_information = general_information_from_string;
}

names_and_events parseEventsFile(std::string json_path)
{
    std::ifstream f(json_path);
    json data = json::parse(f);

    std::string channel_name = data["channel_name"];

    // run over all the events and convert them to Event objects
    std::vector<Event> events;
    for (auto &event : data["events"])
    {
        std::string name = event["event_name"];
        std::string city = event["city"];
        int date_time = event["date_time"];
        std::string description = event["description"];
        std::map<std::string, std::string> general_information;
        for (auto &update : event["general_information"].items())
        {
            if (update.value().is_string())
                general_information[update.key()] = update.value();
            else
                general_information[update.key()] = update.value().dump();
        }

        events.push_back(Event(channel_name, city, name, date_time, description, general_information));
    }
    names_and_events events_and_names{channel_name, events};

    return events_and_names;
}

Event Event::parseEventFromBody( std::string &channelName, std::string &body){
    // Variables matching your Event constructor
    std::string city;
    std::string eventName;
    int dateTime = 0;
    std::string description;
    std::map<std::string, std::string> generalInfo;

    // We might also see a "user:" line, which you'll use to later call setEventOwnerUser(...)
    std::string reportedUser;

    // We'll keep track of whether we're currently reading
    // "general information:" lines or the "description:" lines
    bool inGeneralInfo = false;
    bool inDescription  = false;

    std::stringstream ss(body);
    std::string line;
    while (std::getline(ss, line)) {
        // skip empty lines if you want
        if (line.empty()) {
            continue;
        }

        // find colon
        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            // e.g. "city: Liberty City"
            std::string key = line.substr(0, colonPos);
            std::string val = line.substr(colonPos + 1);

            // optionally trim leading/trailing spaces from val
            // e.g. val.erase(0, val.find_first_not_of(" "));
            // e.g. val.erase(val.find_last_not_of(" ") + 1);

            // Check which key we have
            if (key == "user") {
                reportedUser = val;
            }
            else if (key == "city") {
                city = val;
            }
            else if (key == "event name") {
                eventName = val;
            }
            else if (key == "date time") {
                dateTime = std::stoi(val);
            }
            else if (key == "general information") {
                // from now on, lines might look like " active: true"
                inGeneralInfo = true;
                inDescription = false;
            }
            else if (key == "description") {
                // from now on, lines might be text for description
                inGeneralInfo = false;
                inDescription = true;
            }
            else {
                // If we are in "general information" section,
                // store key->val in the map
                if (inGeneralInfo) {
                    // e.g. " active" => note the leading space
                    // You can strip it off if you like
                    generalInfo[key] = val;
                }
                else if (inDescription) {
                    // the line itself had a colon => that might be unusual
                    // or we can treat it as part of the description
                    // for simplicity, let's just add it to the description
                    if (!description.empty()) {
                        description += "\n";
                    }
                    // reconstruct the entire line minus the key + colon?
                    // or just add `val`
                    description += val;
                }
            }
        }
        else {
            // There's no colon in this line
            // If we are in the description section, we keep appending
            if (inDescription) {
                if (!description.empty()) {
                    description += "\n";
                }
                description += line;
            }
            else if (inGeneralInfo) {
                // Could be lines like " forces_arrival_at_scene: true"
                // we can parse them similarly
                size_t subColon = line.find(':');
                if (subColon != std::string::npos) {
                    std::string gKey = line.substr(0, subColon);
                    std::string gVal = line.substr(subColon + 1);
                    generalInfo[gKey] = gVal;
                }
            }
        }
    }

    // Now we can build the Event using your existing constructor
    Event e(channelName, city, eventName, dateTime, description, generalInfo);

    // If you want to store who reported it:
    // "reportedUser" might have a leading space if you didn't trim; optionally fix it
    if (!reportedUser.empty()) {
        e.setEventOwnerUser(reportedUser);
    }

    return e;
}

void Event::split_str(const std::string &line, char delimiter, std::vector<std::string> &tokens) {
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }
<<<<<<< HEAD
<<<<<<< HEAD
}
=======
} */
>>>>>>> e7c5557c12388fd180e007bcc733488ef660e293
=======
}
>>>>>>> 483eb8990f210e68be85a48173a898645340bc34
