#!/bin/sh
# Checks that need no hardware. Needs g++. The radio messages and the payload formatter are tested in
# the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++11 -O1 -Wall -Wextra tests/test_pulse_logic.cpp -o "$out/logic"
"$out/logic"
# The sketch itself, with stand-ins for the board, the sensor, the screen and sensor_node.h
cp firmware/pulse_monitor/*.ino firmware/pulse_monitor/*.h "$out"
cp tests/fake_node/*.h tests/signals.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -O1 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
