#!/bin/bash
# A1.4 evidence: function-level profile (gprof) of the serial baseline on tier S, 32 members.
# -fno-inline keeps the stencil, source, statistics and output functions separate so gprof can see them.
cd "$(dirname "$0")/.."
T=$(mktemp -d)
g++ -O2 -pg -fno-inline -std=c++17 -Iinclude src/serial/smogcast_serial.cpp -o $T/prof || exit 1
( cd $T && ./prof 120 32 $T/o.txt 2>/dev/null && gprof -b -p ./prof gmon.out 2>/dev/null | sed -n "1,9p" | cut -c1-110 )
rm -rf $T
