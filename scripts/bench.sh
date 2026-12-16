#!/bin/bash
# Timing methodology: wall-clock CLOCK_MONOTONIC inside the program, 5 repetitions (tier L: 3),
# minimum and median reported. Run on an idle machine. Usage: scripts/bench.sh [--with-L]
cd "$(dirname "$0")/.."
g++ -O3 -std=c++17 -Iinclude src/serial/smogcast_serial.cpp -o src/serial/smogcast_serial || exit 1
BIN=./src/serial/smogcast_serial
{ echo "date: $(date)"; lscpu | grep -E 'Model name|^CPU\(s\)|L1d|L2|L3'; g++ --version | head -1
  echo "flags: -O3 -std=c++17"; echo "uptime/load: $(uptime)"; } | tee bench_env.txt
summ() {
  : > /tmp/t_$1.txt
  for r in $(seq 1 $4); do $BIN $2 $3 /tmp/o.txt 2>&1 | grep TIME >> /tmp/t_$1.txt; done
  for f in total stencil host stats_out; do
    vals=$(sed -n "s/.*$f=\([0-9.]*\).*/\1/p" /tmp/t_$1.txt | sort -n)
    min=$(echo "$vals" | head -1); med=$(echo "$vals" | awk '{a[NR]=$1} END{print a[int((NR+1)/2)]}')
    echo "tier $1 n=$2 members=$3 reps=$4 $f: min=$min median=$med"
  done
}
summ S 120 32 5 | tee bench_results.txt
summ M 480 4 5 | tee -a bench_results.txt
[ "$1" == "--with-L" ] && summ L 1200 1 3 | tee -a bench_results.txt
echo "saved: bench_env.txt bench_results.txt"
