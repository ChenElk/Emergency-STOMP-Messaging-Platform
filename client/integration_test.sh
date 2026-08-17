#!/bin/bash
cd "$(dirname "$0")" || exit

# Clean old log/summary files
rm -f alice.log bob.log summary.txt

echo "Starting Alice client..."
(
  echo "login 127.0.0.1:7777 alice a"
  sleep 1
  echo "join police"
  sleep 6
  echo "summary police bob summary.txt"
  sleep 1
  echo "logout"
) | ./bin/StompEMIClient > alice.log 2>&1 &
ALICE_PID=$!

sleep 2 # Let Alice join first

echo "Starting Bob client and reporting events..."
(
  echo "login 127.0.0.1:7777 bob b"
  sleep 1
  echo "join police"
  sleep 1
  echo "report data/events1.json"
  sleep 2
  echo "logout"
) | ./bin/StompEMIClient > bob.log 2>&1 &
BOB_PID=$!

echo "Waiting for clients to finish..."
wait $ALICE_PID
wait $BOB_PID

echo "Done! Checking results..."
if [ -f summary.txt ]; then
  echo "SUCCESS: summary.txt was created!"
  echo "--- summary.txt content ---"
  cat summary.txt
  echo "---------------------------"
else
  echo "FAILURE: summary.txt was not created!"
fi
