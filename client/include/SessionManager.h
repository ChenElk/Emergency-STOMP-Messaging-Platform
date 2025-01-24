#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H

#include <unordered_map>
#include <unordered_set>
#include <string>
#include <vector>
#include <atomic>
#include <mutex>
#include "event.h"
using namespace std;

class SessionManager {
private:
    struct SessionInfo {
        string username;
        string password;
        unordered_set<std::string> subscriptions; //subscribed topics
        vector<Event> reportedEvents; // events reported by the user
        bool isLoggedIn = false;
    };

    unordered_map<std::string, SessionInfo> sessions; //username and its SessionInfo
    atomic<int> receiptGenerator{1};  //generator for receipt IDs
    atomic<int> messageGenerator{1}; //generator for message IDs
    atomic<int> subscriptionGenerator{1}; // generator for subscription IDs *************maybe unecessary

    /*std::mutex sessionMutex; // Mutex for thread-safe access

    // Private constructor to enforce singleton pattern
    SessionManager();

public:
    // Delete copy constructor and assignment operator to prevent copies
    SessionManager(const SessionManager&) = delete;
    SessionManager& operator=(const SessionManager&) = delete;

    // Static method to access the singleton instance
    static SessionManager& getInstance();

    // Session management
    void registerSession(const std::string& username, const std::string& password);
    bool loginSession(const std::string& username, const std::string& password);
    bool logoutSession(const std::string& username);

    // Unique ID generation
    int generateReceiptId();
    int generateMessageId();
    int generateSubscriptionId();

    // Subscription management
    bool subscribeSession(const std::string& username, const std::string& topic);
    bool unsubscribeSession(const std::string& username, const std::string& topic);
    bool isSessionSubscribed(const std::string& username, const std::string& topic) const;

    // Event reporting and retrieval
    void reportEvent(const std::string& username, const Event& event);
    std::vector<Event> getReportedEvents(const std::string& username) const; */
};

#endif // SESSION_MANAGER_H
