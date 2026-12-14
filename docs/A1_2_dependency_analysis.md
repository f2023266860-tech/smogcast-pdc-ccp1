# A1.2 – Dependency Analysis and Decomposition Design

## 1. Introduction

SmogCast simulates PM2.5 concentration over a 2D grid representing the Lahore region. At every time step, each grid cell is updated using its four neighboring cells through a five-point stencil with first-order upwind advection.

The computation is repeated for multiple time steps and independent ensemble members. The program also performs hourly reductions to calculate district statistics, population-weighted exposure, threshold exceedance counts, and the top-20 hotspot cells.

The main parallelization opportunities are:
- Parallel updates of independent grid cells.
- Parallel execution of independent ensemble members.
- Parallel calculation of hourly statistics.

## 2. Dependency Analysis

### 2.1 Five-point stencil dependency

For every time step, the updated concentration of a cell depends on:
- Its current concentration.
- Its north neighbor.
- Its south neighbor.
- Its east neighbor.
- Its west neighbor.

All cells read values from the previous time step. Therefore, cells can be updated independently if they all read from the same unchanged input array.

### 2.2 Double buffering

Two concentration arrays are required:

- Current: stores concentration values at time step t.
- Next: stores calculated concentration values at time step t+1.

During an iteration, all cells read from the Current array and write their results into the Next array. After the iteration finishes, the two arrays are swapped.

This prevents race conditions and ensures that every cell uses values from the same previous time step.

An in-place update is rejected because one thread could overwrite a value before another thread reads it. This could produce incorrect and execution-order-dependent results.

### 2.3 Other dependencies

- Grid-cell updates within one time step are independent when double buffering is used.
- Time steps are dependent because step t+1 requires the completed output of step t.
- Ensemble members are independent because each member uses its own perturbed wind forecast and concentration field.
- Hourly statistics depend on the completed concentration field for that hour.
- Final exceedance probabilities require combining results from ensemble members.

## 3. Foster's Four-Step Design Methodology

### 3.1 Partitioning

The main computational task is divided into smaller tasks.

The proposed partitions are:

1. Divide the 2D grid into rows or blocks of cells.
2. Assign different rows or blocks to different processing units.
3. Treat each ensemble member as an independent computational task.
4. Divide hourly statistical calculations into partial sums, maxima, counts, and hotspot candidates.

Grid-cell partitioning provides parallelism within an ensemble member, while ensemble partitioning provides parallelism between independent forecasts.

### 3.2 Communication

Communication requirements depend on the selected platform.

- OpenMP: Threads share the same memory, so grid values do not need explicit message passing. Synchronization is required before swapping arrays.
- MPI: Processes exchange boundary cells (halo data) with neighboring processes after each time step.
- CUDA: Threads communicate through device memory. Block-level reductions and synchronization are required for partial statistical calculations.

Hourly statistics must combine partial results from the different threads, processes, or GPU blocks.

### 3.3 Agglomeration

Small computational tasks are grouped into larger tasks to reduce communication and scheduling overhead.

- OpenMP: Assign contiguous groups of grid rows to threads rather than scheduling individual cells separately.
- MPI: Assign each process a rectangular block of the grid.
- CUDA: Assign a 2D block of neighboring grid cells to each thread block.

For ensemble computation, each member should remain a reasonably large independent task rather than dividing its individual cells into unnecessarily small tasks.

### 3.4 Mapping

The computational tasks are assigned to available hardware resources.

- OpenMP: Map grid rows to CPU threads.
- MPI: Map rectangular grid blocks to separate processes, potentially running on different CPU cores or nodes.
- CUDA: Map grid cells to GPU threads and grid regions to thread blocks.

Ensemble members can also be distributed among available processing resources when sufficient capacity exists.

## 4. Proposed Platform Strategies

### 4.1 OpenMP – Shared-memory parallelization

The proposed OpenMP strategy is row-wise parallelization of the 2D grid.

Each thread receives a group of rows and calculates the next concentration values for its assigned cells.

Design:

- Use two concentration arrays for double buffering.
- Parallelize the outer grid-row loop.
- Let threads read shared current values and write to separate next-array locations.
- Synchronize threads after each time step.
- Swap the current and next arrays after the synchronization.
- Use reductions or thread-local accumulators for hourly statistics.

Communication and synchronization:

Threads share the same address space, so explicit halo messages are unnecessary. A synchronization barrier is needed after each time step before swapping arrays. Hourly reductions combine partial results from all threads.

Reason for selection:

Row-wise parallelization is simple and suitable for the regular grid structure. It
