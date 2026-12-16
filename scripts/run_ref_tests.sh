#!/bin/bash
# One command: build, run tiers S and M, compare with the instructor's references.
set -e
cd "$(dirname "$0")/.."
g++ -O3 -std=c++17 -Wall -Wextra -Iinclude src/serial/smogcast_serial.cpp -o src/serial/smogcast_serial
./src/serial/smogcast_serial 120 32 results_S.txt && python3 tools/compare.py reference/ref_S_n120_M32.txt results_S.txt
./src/serial/smogcast_serial 480 4  results_M.txt && python3 tools/compare.py reference/ref_M_n480_M4.txt  results_M.txt
echo "BOTH TIERS PASSED"
