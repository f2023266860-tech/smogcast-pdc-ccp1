#!/bin/bash
# A1.2 evidence: an in-place stencil update (one array, no double buffering) must FAIL the oracle.
# The wrong variant is generated from the real solver at test time, so it is never committed.
cd "$(dirname "$0")/.."
T=$(mktemp -d)
sed -e 's/step(C, Cn, Sp, n, w, k, dt);/step(C, C, Sp, n, w, k, dt);/' \
    -e 's/double \*tmp = C; C = Cn; Cn = tmp;//' \
    -e 's/__restrict//g' src/serial/smogcast_serial.cpp > $T/inplace.cpp
g++ -O3 -std=c++17 -Iinclude $T/inplace.cpp -o $T/inplace || exit 1
$T/inplace 120 32 $T/inplace_S.txt 2>/dev/null
python3 tools/compare.py reference/ref_S_n120_M32.txt $T/inplace_S.txt | grep -E "rows:|worst|FAIL|RESULT" | cut -c1-170
rm -rf $T
