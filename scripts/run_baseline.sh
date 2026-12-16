#!/usr/bin/env bash
# One-command Phase 1 baseline: build -> verify against both references -> time (5 reps) -> save evidence.
# Usage:  bash scripts/run_baseline.sh          (run from the project root)
set -euo pipefail
cd "$(dirname "$0")/.."
REPS=${REPS:-5}
mkdir -p build evidence results

# 1. Build with fixed flags (these exact flags go in the report)
CXX=${CXX:-g++}
FLAGS="-O2 -std=c++17 -Wall -Iinclude"
$CXX $FLAGS src/serial/smogcast_serial.cpp -o build/smogcast_serial
echo "compiler: $($CXX --version | head -1)"  > evidence/environment.txt
echo "flags:    $FLAGS"                      >> evidence/environment.txt
echo "date:     $(date -Is)"                 >> evidence/environment.txt
echo "machine:  $(uname -srm)"               >> evidence/environment.txt
echo "cpu:      $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | xargs)" >> evidence/environment.txt
echo "cores:    $(nproc)"                    >> evidence/environment.txt
echo "git:      $(git rev-parse --short HEAD 2>/dev/null || echo 'not a git repo')" >> evidence/environment.txt
echo "header md5: $(md5sum include/smog_common.h | cut -d' ' -f1)" >> evidence/environment.txt

# 2. Verify (the pass/fail gate)
verify () {  # tier n members ref
  ./build/smogcast_serial $2 $3 results/mine_$1.txt > /dev/null
  python3 tools/compare.py $4 results/mine_$1.txt | tee evidence/compare_$1.txt
  grep -q "RESULT: PASS" evidence/compare_$1.txt || { echo "GATE FAILED on tier $1"; exit 1; }
}
verify S 120 32 reference/ref_S_n120_M32.txt
verify M 480 4  reference/ref_M_n480_M4.txt

# 3. Determinism check: two runs must give byte-identical output
./build/smogcast_serial 120 32 results/again_S.txt > /dev/null
cmp results/mine_S.txt results/again_S.txt && echo "determinism: identical output on re-run" | tee evidence/determinism.txt

# 4. Timing: whole-program wall clock, REPS repetitions, minimum and median
timeit () {  # tier n members
  : > evidence/times_$1.txt
  for r in $(seq 1 $REPS); do
    s=$(date +%s.%N); ./build/smogcast_serial $2 $3 results/t.txt > /dev/null; e=$(date +%s.%N)
    echo "$e - $s" | bc -l | xargs printf "%.4f\n" >> evidence/times_$1.txt
  done
  sort -n evidence/times_$1.txt | awk -v t=$1 -v m=$3 '{a[NR]=$1} END{printf "tier %s (%d members): min %.4f s  median %.4f s  max %.4f s  (%d reps)\n",t,m,a[1],a[int((NR+1)/2)],a[NR],NR}' | tee -a evidence/timing_summary.txt
}
: > evidence/timing_summary.txt
timeit S 120 32
timeit M 480 4
echo "ALL DONE -- evidence saved in ./evidence"
