#pragma once

#include "../include/ConnectionHandler.h"

#include <string>
#include <unordered_map>
#include <atomic>
#include <mutex>
#include <vector>
#include <map>
#include "Frame.h"
#include "Event.h"
using namespace std;

// TODO: implement the STOMP protocol
class StompProtocol
{
private:
void sendConnectFrame(const string& user, const string& pass);
void sendDisconnectFrame();
void sendSubscribeFrame(const string& channel);
void sendUnsubscribeFrame(const string& channel);

void processConnectFrame(const Frame& frame);//V
void processDisconnectFrame(const Frame& frame);//V
void processSubscribeFrame(const Frame& frame);//V
void processUnsubscribeFrame(const Frame& frame);//V

void handleEventFrame(const Frame& frame);

bool connected_;
int subId_;
int receiptId_;
public:
StompProtocol();//V
~StompProtocol();//V

void processServerFrame(const Frame& frame);//V
void sendMessage(const string& channel, const string& message);

void connect(const string& user, const string& password);
void disconnect();

int incrementAndGetSubId();
int incrementAndGetReceiptId();

atomic_bool shouldDisconnectNow();
mutex mutex_;
unordered_map<string, int> channelToSubId_;  
unordered_map<int, string> recieptPrints; 
map<string, vector<Event>> channelEvents_;    
int nextSubId_;
int nextReceiptId_;
bool isLoggedIn_;
string currentUser_;

};

