#include <iostream>
#include "../include/StompProtocol.h"

int main(int argc, char *argv[]) {
    //create a protocol instance
    StompProtocol protocol;

    //execute the run method in the protocol
    protocol.run();
    cout<< "client is running" <<endl;
    return 0;
}