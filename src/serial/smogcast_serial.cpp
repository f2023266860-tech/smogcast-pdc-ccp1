// SmogCast CCP-1 serial baseline (Phase 1, A1.3).
// Usage: smogcast_serial n members outfile      e.g. ./smogcast_serial 120 32 mine_S.txt
// Uses the instructor's smog_common.h unchanged (inputs, ghost ring, output line).
// Update (spec): C' = C + dt*(D - Ax - Ay - lambda*C + S), 5-point stencil, first-order upwind,
// double buffered. Layout C[j*(n+2)+i]: i = x (west->east), j = y (south->north).
// Speed-ups that keep the result within ~1e-13 of the reference:
//   * the wind is uniform per hour, so the upwind branch is hoisted out of the cell loop and the
//     update is written as fixed per-hour coefficients (no divisions in the inner loop);
//   * the emission field depends on (cell, hour) only, so it is computed once and reused by all
//     members (memory-capped);
//   * district and population per cell are precomputed once; the statistics use the same cell
//     order as accum_stats, so they are bit-identical to the header's.
#include "smog_common.h"
#include <time.h>
#include <vector>
#include <algorithm>

static double now() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + 1e-9 * t.tv_nsec; }

struct Coef { double cc, cW, cE, cS, cN; };

static void step(const double *__restrict C, double *__restrict Cn, const double *__restrict S,
                 int n, int w, const Coef &k, double dt) {
    for (int j = 1; j <= n; j++) {
        const double *row = C + (size_t)j * w, *rs = row - w, *rn = row + w;
        const double *src = S + (size_t)j * w;
        double *o = Cn + (size_t)j * w;
        for (int i = 1; i <= n; i++)
            o[i] = k.cc * row[i] + k.cW * row[i - 1] + k.cE * row[i + 1] + k.cS * rs[i] + k.cN * rn[i] + dt * src[i];
    }
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: %s n members outfile\n", argv[0]); return 2; }
    const int n = atoi(argv[1]), M = atoi(argv[2]);
    FILE *out = fopen(argv[3], "w");
    if (!out) { perror(argv[3]); return 2; }

    const Grid g = make_grid(n);
    const int w = n + 2;
    const size_t tot = (size_t)w * w;
    const double dx = g.dx, dt = g.dt;
    std::vector<double> A(tot), B(tot), peak(tot), S(tot, 0.0);
    std::vector<int> dist(tot, 0); std::vector<double> pop(tot, 0.0);
    for (int j = 1; j <= n; j++) for (int i = 1; i <= n; i++) {
        dist[(size_t)j * w + i] = district(i, j, n);
        pop[(size_t)j * w + i] = population((i - 0.5) * dx, (j - 0.5) * dx);
    }
    // cache of the 48 hourly emission fields, if it fits in ~600 MB and is reused (M > 1)
    const bool cache = M > 1 && (double)tot * 8 * HOURS < 600e6;
    std::vector<std::vector<double>> Sc;
    if (cache) Sc.assign(HOURS, std::vector<double>());

    long prob_sum = 0;
    double t_stencil = 0, t_host = 0, t_stats = 0;
    const double t_start = now();
    const double kd = KDIFF / (dx * dx);

    for (int m = 0; m < M; m++) {
        std::fill(A.begin(), A.end(), CBG); std::fill(B.begin(), B.end(), CBG);
        std::fill(peak.begin(), peak.end(), 0.0);
        double *C = A.data(), *Cn = B.data();
        for (int h = 0; h < HOURS; h++) {
            double t0 = now();
            double u, v; wind(m, h, &u, &v);
            const double *Sp;
            if (cache) {
                if (Sc[h].empty()) { Sc[h].assign(tot, 0.0); fill_source(Sc[h].data(), n, n, 1, dx, h); }
                Sp = Sc[h].data();
            } else { fill_source(S.data(), n, n, 1, dx, h); Sp = S.data(); }
            set_ghosts(C, n, n, 1, 1, h); set_ghosts(Cn, n, n, 1, 1, h);   // both buffers
            double ux = dt * u / dx, vy = dt * v / dx, kdt = dt * kd;
            Coef k; k.cc = 1.0 - dt * (4.0 * kd + LAMBDA);
            k.cW = kdt; k.cE = kdt; k.cS = kdt; k.cN = kdt;
            if (u > 0) { k.cc -= ux; k.cW += ux; } else { k.cc += ux; k.cE -= ux; }
            if (v > 0) { k.cc -= vy; k.cS += vy; } else { k.cc += vy; k.cN -= vy; }
            double t1 = now(); t_host += t1 - t0;

            for (int s = 0; s < g.steps_per_hour; s++) {
                step(C, Cn, Sp, n, w, k, dt);
                double *tmp = C; C = Cn; Cn = tmp;
            }
            double t2 = now(); t_stencil += t2 - t1;

            Stats st; stats_zero(&st);                       // same order/values as accum_stats
            for (int j = 1; j <= n; j++)
                for (int i = 1; i <= n; i++) {
                    size_t q = (size_t)j * w + i; double c = C[q]; int d = dist[q];
                    st.dsum[d] += c; if (c > st.dmax[d]) st.dmax[d] = c;
                    st.expo += pop[q] * c;
                    st.exc[0] += (c > TAU1); st.exc[1] += (c > TAU2);
                    st.border[0] += (fabs(c - TAU1) < BAND); st.border[1] += (fabs(c - TAU2) < BAND);
                    if (c > peak[q]) peak[q] = c;            // 48-hour peak: end-of-hour fields only
                }
            write_stats(out, m, h + 1, &st, n, dx);
            t_stats += now() - t2;
        }
        for (int j = 1; j <= n; j++) for (int i = 1; i <= n; i++) prob_sum += (peak[(size_t)j * w + i] > TAU2);
    }
    fprintf(out, "# prob_sum %ld\n", prob_sum);
    fclose(out);
    fprintf(stderr, "n=%d members=%d steps/h=%d dt=%.3f prob_sum=%ld\n", n, M, g.steps_per_hour, dt, prob_sum);
    fprintf(stderr, "TIME total=%.4f stencil=%.4f host=%.4f stats_out=%.4f\n", now() - t_start, t_stencil, t_host, t_stats);
    return 0;
}
