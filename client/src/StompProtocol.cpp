
#include "StompProtocol.h"
#include "event.h"
#include <iostream>
#include <sstream>
#include <condition_variable>
#include <atomic>
#include <thread>
#include <chrono>
using namespace std;

// Declare global variables from the shared file
extern condition_variable cv;
extern mutex mtx;
extern atomic<bool> receiptProcessed;

StompProtocol::StompProtocol()
    : loggedIn(false), username(""), reciptId(0), logOutId(-1), subscriptions() {}

bool StompProtocol::isLoggedIn() const
{
    return loggedIn;
}

void StompProtocol::setLoggedIn(bool status)
{
    loggedIn = status;
}

const string &StompProtocol::getUsername() const
{
    return username;
}

void StompProtocol::setUsername(const string &user)
{
    username = user;
}
int StompProtocol::getLogOutId()
{
    return logOutId;
}
void StompProtocol::setLogOutId(const int id)
{
    logOutId = id;
}
int StompProtocol::getReciptId()
{
    return reciptId;
}
void StompProtocol::setReciptId(const int id)
{
    reciptId = id;
}
