#include <iostream>
#include "../include/StompProtocol.h"

int main(int argc, char *argv[]) {
    //create a protocol instance
    StompProtocol protocol;

    //execute the run method in the protocol
    protocol.run();
    return 0;
}