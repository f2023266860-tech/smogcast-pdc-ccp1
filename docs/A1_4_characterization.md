# A1.4 Baseline characterization and model

## 4. Baseline timings

| Tier (members) | Total min / median (s) | Stencil min (s) | Host work min (s) | Stats + output min (s) | ns per cell update (stencil) |
|---|---|---|---|---|---|
| S (32) | 1.006 / 1.017 | 0.796 | 0.055 | 0.150 | 1.440 |
| M (4) | 12.479 / 12.669 | 11.274 | 0.895 | 0.273 | 2.338 |
| L (1) | 60.474 / 61.563 | 54.963 | 5.071 | 0.434 | 2.485 |

Run-to-run spread on a shared machine can be tens of percent, which is why the minimum is reported with the median beside it.

## 5. Characterization and model (A1.4)

## 5.1 Profile (hotspot)

| Tier | Stencil share | Per-hour host work share | Statistics + output share |
|---|---|---|---|
| S | 79.1% | 5.5% | 14.9% |
| M | 90.3% | 7.2% | 2.2% |
| L | 90.9% | 8.4% | 0.7% |

The stencil is the hotspot (79% to 91% of the time). At tier S the non-stencil work is already 21% of the run, and it matters for scaling because it does not shrink with the stencil.

Function-level profile (`scripts/profile_gprof.sh`: gprof, tier S, 32 members, `-O2 -pg -fno-inline` so the functions stay separate):

```
Flat profile:

Each sample counts as 0.01 seconds.
  %   cumulative   self              self     total
 time   seconds   seconds    calls  us/call  us/call  name
 65.87      0.83     0.83    38400    21.61    21.61  step(double const*, double*, double const*, int, int, Co
 19.84      1.08     0.25                             main
  8.73      1.19     0.11 67613783     0.00     0.00  write_stats(_IO_FILE*, int, int, Stats const*, int, doub
  3.17      1.23     0.04                             _init
```

gprof attributes 65.87% of the sampled time to the stencil function `step`; `main` (19.8% here) holds the statistics loop and the per-hour host work, and `write_stats` (output formatting) takes about 8.7%. The stencil share is lower than the 79% measured with timers because the gprof build uses -O2 with profiling and no inlining, which changes the balance, and time inside the math library (exp, pow) is not sampled by gprof; the timers above are therefore the reference for the shares, and gprof confirms the ranking: the stencil first, then the per-hour work and statistics.

## 5.2 Work, memory and communication model

* **Work:** W = n^2 x steps x members cell updates (table in 3.1).
* **Per cell update:** 11 floating-point operations (6 multiplications, 5 additions) and at least 32 bytes of memory traffic (read C, read S, write C_new, plus write-allocate): arithmetic intensity about 0.34 flop/byte.
* **Rates:** stencil time per cell update is 1.440 ns at tier S (three arrays, 0.36 MB in total), 2.338 ns at tier M (5.3 MB in total) and 2.485 ns at tier L (35 MB in total). In bandwidth terms that is 22 GB/s, 14 GB/s and 13 GB/s: the serial code slows down as its working set grows past the cache levels of this CPU (L2 512 KiB (2 instances), L3 3 MiB (1 instance)), so it is limited by memory, not by arithmetic.
* **Model:** stencil time = W x t_cell(level), with t_cell taken from the tier whose working set matches. Calibrated on tiers S and M, it predicts the tier L stencil time as 51.7 s against 55.0 s measured: error -6%.
* **Communication:** none in serial. For MPI slabs t_comm per step is about 2 (alpha + 8n/B) with alpha about 5 µs and B about 10 GB/s (assumed; measured with a ping-pong in Phase 2).

## 5.3 Serial-fraction bound (Amdahl)

If only the stencil is parallelized, the rest (per-hour host work, statistics and output) stays serial with fraction f:

| Tier | f | Bound 1/f | Speedup at 8 | Speedup at 16 |
|---|---|---|---|---|
| S | 0.209 | 4.8 | 3.25 | 3.87 |
| M | 0.097 | 10.4 | 4.77 | 6.54 |
| L | 0.091 | 11.0 | 4.88 | 6.76 |

Parallelizing the host work (source field per cell) and the statistics (reductions) as well removes most of this fraction; what remains is output formatting and the all-reduce, to be measured in Phase 2. This is why Phase 2 parallelizes all three parts, not the stencil alone.

## 5.4 Feasibility from the baseline (serial, this machine)

Time for the whole product, serial: T = host_once + members x (stencil + statistics per member); at tier XL the cell updates are extrapolated at the tier L rate.

| Configuration | Serial time (s) | Required speedup for the 3000 s compute budget |
|---|---|---|
| Tier M, 16 members | 47 | none |
| Tier M, 32 members | 93 | none |
| Tier L, 16 members | 891 | none |
| Tier L, 32 members | 1778 (30 min) | none, margin 1.7x |
| Tier XL, 16 members | 9146 (2.5 h) | 3.0x |
| Tier XL, 32 members | 18293 (5.1 h) | 6.1x |

R1 alone is therefore not the hard requirement below tier XL; it becomes binding at XL, where node-hours (R6) and the GPU window then decide the platform. Official numbers must be re-measured on the course platform.

**Do-not-parallelize case:** tier S, one member, takes 24.9 ms for the stencil (20.7 µs per step). A thread barrier (a few µs) is already a visible fraction of that, an MPI halo exchange (at least 10 µs) is about half of it, and MPI launch time (tens of ms) is of the same order as the whole run. The 1 km quick-look run should stay serial.

## 5.5 Falsifiable predictions (tested in Phase 2 and 3)

| Platform | Prediction | Basis |
|---|---|---|
| OpenMP | Tier S, one member, 4 threads: speedup at most 2.5x, efficiency below 65% (step time 20.7 µs; compute 5.2 µs per thread plus an assumed 3 µs barrier) | Section 5.4 |
| OpenMP | Tier M, 4 threads: speedup between 2x and 6.5x; values above 4x are possible only if each thread's slab becomes cache-resident (rate at tier S is 1.6x better than at tier M) | Rates in 5.2 |
| OpenMP | Tier L, p threads: speedup = min(0.9 p, B_node / 13 GB/s), where B_node is the node's memory bandwidth measured with STREAM (Phase 2) | The serial code already streams 13 GB/s |
| MPI | Tier L, 8 ranks: parallel efficiency at least 88% (communication about 3% of compute) | 2.3 |
| MPI | Tier S, 8 ranks, one member: slower than serial | Communication larger than compute per step |
| MPI | Ensemble-only, 16 workers, 16 members: within 5% of 16x | No communication |
| CUDA | Tier L, one member: about 70x to 92x serial. Assumption: the RTX 5090 on the lab machine sustains about 50% of its published memory bandwidth (to be verified with a bandwidth test), about 24 to 32 bytes per cell update gives 28 to 37 Gcell/s against 0.40 Gcell/s serial | Bandwidth model |
| CUDA | Tier XL, 32 members: about 236 s of GPU time, inside the 30-minute window | 7e12 updates at 30 Gcell/s |

Thread and process counts above 4 refer to the course platform: the development laptop has two physical cores (four hardware threads), so tests on it use p of 4 or fewer.

If a measured speedup differs from its prediction by more than 25%, the Phase 3 diagnosis (A3.1) must explain why.

