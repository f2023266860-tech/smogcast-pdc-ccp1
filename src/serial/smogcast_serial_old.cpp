
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <cstddef>

#include "smog_common.h"

int main(int argc, char* argv[]) {

    // Check command-line arguments
    if (argc != 4) {
        std::fprintf(stderr,
                     "Usage: %s <grid_size> <members> <output_file>\n",
                     argv[0]);
        return 1;
    }

    int n = std::atoi(argv[1]);
    int members = std::atoi(argv[2]);
    const char* output_file = argv[3];

    // Validate input
    if (n <= 0 || members < 1 || members > 32) {
        std::fprintf(stderr,
                     "Error: grid size must be positive and members must be 1-32.\n");
        return 1;
    }

    // Get grid parameters from instructor's header
    Grid grid = make_grid(n);

    const double dx = grid.dx;
    const double dt = grid.dt;
    const int steps_per_hour = grid.steps_per_hour;

    const int width = n + 2;
    const std::size_t cells =
        static_cast<std::size_t>(width) * width;

    // Allocate two concentration grids (double buffering)
    std::vector<double> C(cells, CBG);
    std::vector<double> Cnew(cells, CBG);

    // Emission source array
    std::vector<double> S(cells, 0.0);

    // Maximum end-of-hour concentration for each cell
    std::vector<double> peak(cells, 0.0);

    // Number of members whose 48-hour peak exceeds TAU2 at each cell
    std::vector<unsigned int> exceedance(cells, 0);

    // Open output file
    FILE* out = std::fopen(output_file, "w");

    if (out == nullptr) {
        std::perror("Error opening output file");
        return 1;
    }

    // Process every ensemble member
    for (int m = 0; m < members; m++) {

        // Reset both concentration grids for this member
        std::fill(C.begin(), C.end(), CBG);
        std::fill(Cnew.begin(), Cnew.end(), CBG);

        // Reset 48-hour peak for this member
        std::fill(peak.begin(), peak.end(), 0.0);

        // Process all 48 forecast hours
        for (int h = 0; h < HOURS; h++) {

            // Get wind for this member and hour
            double u, v;
            wind(m, h, &u, &v);

            // Fill emission source for this hour
            fill_source(S.data(), n, n, 0, dx, h);

            // Set boundary conditions in BOTH grids
            set_ghosts(C.data(), n, n, 1, 1, h);
            set_ghosts(Cnew.data(), n, n, 1, 1, h);

            // Perform all time steps in this hour
            for (int step = 0; step < steps_per_hour; step++) {

                // Update every interior grid cell
                for (int j = 1; j <= n; j++) {

                    const std::size_t row =
                        static_cast<std::size_t>(j) * width;

                    for (int i = 1; i <= n; i++) {

                        const std::size_t idx = row + i;

                        const double center = C[idx];

                        // Diffusion term
                        const double D =
                            KDIFF *
                            (C[idx + 1] +
                             C[idx - 1] +
                             C[idx + width] +
                             C[idx - width] -
                             4.0 * center) /
                            (dx * dx);

                        // Advection term in x direction
                        const double Ax =
                            (u > 0.0)
                            ? u * (center - C[idx - 1]) / dx
                            : u * (C[idx + 1] - center) / dx;

                        // Advection term in y direction
                        const double Ay =
                            (v > 0.0)
                            ? v * (center - C[idx - width]) / dx
                            : v * (C[idx + width] - center) / dx;

                        // Decay term
                        const double decay = LAMBDA * center;

                        // Complete concentration update
                        Cnew[idx] =
                            center +
                            dt * (D - Ax - Ay - decay + S[idx]);
                    }
                }

                // Swap old and new grids
                C.swap(Cnew);
            }

            // Calculate statistics after the final step of this hour
            Stats stats;
            stats_zero(&stats);

           
             accum_stats(C.data(), n, n, 1, dx, &stats);
            // Write statistics using instructor's output function
            // Hour labels must be 1 through 48
            write_stats(out, m, h + 1, &stats, n, dx);

            // Update the 48-hour peak using END-OF-HOUR values only
            for (int j = 1; j <= n; j++) {

                const std::size_t row =
                    static_cast<std::size_t>(j) * width;

                for (int i = 1; i <= n; i++) {

                    const std::size_t idx = row + i;

                    if (C[idx] > peak[idx]) {
                        peak[idx] = C[idx];
                    }
                }
            }
        }

        // After all 48 hours, update the exceedance map
        // This is done once per member
        for (int j = 1; j <= n; j++) {

            const std::size_t row =
                static_cast<std::size_t>(j) * width;

            for (int i = 1; i <= n; i++) {

                const std::size_t idx = row + i;

                if (peak[idx] > TAU2) {
                    exceedance[idx]++;
                }
            }
        }

    } // End of all members

    // Sum exceedances across ALL members and ALL interior cells
    long prob_sum = 0;

    for (int j = 1; j <= n; j++) {

        const std::size_t row =
            static_cast<std::size_t>(j) * width;

        for (int i = 1; i <= n; i++) {

            const std::size_t idx = row + i;

            prob_sum += exceedance[idx];
        }
    }

    // Write final probability sum
    std::fprintf(out, "# prob_sum %ld\n", prob_sum);

    // Close output file
    std::fclose(out);

    std::printf("Simulation completed successfully.\n");
    std::printf("Grid size: %d x %d\n", n, n);
    std::printf("Members: %d\n", members);
    std::printf("Steps per hour: %d\n", steps_per_hour);
    std::printf("Total time steps per member: %d\n",
                HOURS * steps_per_hour);
    std::printf("prob_sum: %ld\n", prob_sum);
    std::printf("Output file: %s\n", output_file);

    return 0;
}

