#!/bin/bash

# Default values for PORT and MODE
PORT=${1:-7777}
MODE=${2:-tpc}

# Navigate to the server directory
cd /workspaces/SPL251-Assignment3-student-template/server || exit

# Clean and compile the server
mvn clean compile || { echo "Maven compilation failed"; exit 1; }

# Run the server with the specified port and mode
java -cp /workspaces/SPL251-Assignment3-student-template/server/target/classes bgu.spl.net.impl.stomp.StompServer $PORT $MODE
