# Cardiac Electrophysiology Simulation – Aliev-Panfilov Model

Parallel implementation using **MPI** and **OpenMP** of the Aliev-Panfilov heart electrophysiology simulator.

This project was developed as part of a parallel computing assignment (based on Lecture 12 material).  
The goal is to simulate the propagation of electrical signals in idealized heart tissue using a simple two-variable cell model, while achieving good strong scaling and reasonable hybrid MPI+OpenMP performance.

## Project Overview

Simulations play an important role in science, medicine, and engineering. A cardiac electrophysiology simulator can be used for clinical diagnostic and therapeutic purposes. Cell simulators entail solving a coupled set of equations: a system of **Ordinary Differential Equations (ODEs)** together with **Partial Differential Equations (PDEs)**.

This simulator models the propagation of electrical signals in the heart using the **Aliev-Panfilov model** — a simplified two-variable model (excitation *E* and recovery *R*) that can account for complex behavior such as spiral wave breakup and formation of elaborate patterns. Spiral waves are associated with life-threatening conditions such as **ventricular fibrillation**.

### Key Features

- MPI-based 2D domain decomposition (supports 1D and 2D processor grids)
- Hybrid MPI + OpenMP parallelization
- Non-blocking ghost cell exchanges (rows & columns)
- Mirror (reflective) boundary conditions
- Performance counters: GFLOPS, memory bandwidth, communication overhead
- Optional no-communication mode (`-nocomm`) for overhead studies
- Automated performance analysis suite (`analysis.py`)
- Visualization of scaling, communication overhead, and hybrid performance

## Project Structure

```
.
├── OptimizedCardiac.c        # Main optimized MPI+OpenMP implementation
├── analysis.py               # Automated benchmark runner & plot generator
├── performance_results.json  # Raw performance data from runs
├── performance_analysis.png  # Generated performance plots (strong scaling, hybrid, overhead)
├── Makefile                  # Build instructions
├── run_tests.sh              # Example batch script (optional)
├── README.md                 # This file
└── ... (other build artifacts)
```

## Prerequisites

- Linux (Ubuntu recommended)
- GCC / G++ with OpenMP support
- OpenMPI (development libraries)
- Python 3 + matplotlib, numpy, scipy (for analysis & plotting)

Install dependencies on Ubuntu:

```bash
sudo apt update
sudo apt install -y build-essential g++ libopenmpi-dev openmpi-bin python3 python3-pip gnuplot
pip3 install matplotlib numpy
```

## Building the Simulator

```bash
# Clean previous build (optional)
make clean

# Build optimized version
make
```

or directly:

```bash
mpic++ -O3 -march=native -fopenmp -o OptimizedCardiac OptimizedCardiac.c -lm
```

## Usage

### Basic run (single process, no plot)

```bash
mpirun -np 1 ./OptimizedCardiac -n 512 -t 200
```

### Typical benchmark command (8 processes, 2×4 geometry, 4 threads per process)

```bash
mpirun -np 8 ./OptimizedCardiac -n 1024 -t 100 -x 2 -y 4 -omp 4
```

### Common command-line options

| Flag       | Meaning                              | Example value     |
|------------|--------------------------------------|-------------------|
| `-n`       | Grid size (N×N)                      | 1024             |
| `-t`       | Simulated time                       | 100              |
| `-x`       | Number of processes in x-direction   | 2                |
| `-y`       | Number of processes in y-direction   | 4                |
| `-omp`     | OpenMP threads per MPI process       | 4                |
| `-nocomm`  | Disable ghost cell communication     | (flag)           |
| `-p`       | Plot frequency (0 = disable)         | 0                |

## Performance Analysis

Run the full analysis suite:

```bash
python3 analysis.py ./OptimizedCardiac
```

This script will:

- Perform strong scaling tests (1D and 2D geometries)
- Measure communication overhead by reducing problem size
- Compare pure MPI vs hybrid MPI+OpenMP configurations
- Generate `performance_analysis.png` and save raw data to `performance_results.json`

Example plots generated:

- Strong scaling (GFLOPS vs number of processes)
- Communication overhead (%) vs grid size
- MPI-only vs hybrid performance comparison
- Actual vs ideal speedup

## Results Summary (example from N=1024, T=100)

- **Peak performance** (8 processes, 2D geometry): ~11.9 GFLOPS
- **Best hybrid configuration** (often 2×4 or 4×4 MPI×OMP): ~11.6–11.9 GFLOPS
- **Communication overhead** becomes dominant below ~700×700 grid size
- **Correctness** verified: consistent L2 norm ≈ 0.498 and max value ≈ 0.979 across all runs

## References

- Aliev, R. R., & Panfilov, A. V. (1996). A simple two-variable model of cardiac excitation.
- Lecture 12 notes (course-specific material on parallel cardiac simulation)

## License

This project was developed for educational purposes as part of a university assignment.

Feel free to use, modify, and learn from the code.

Happy simulating!  
Simreteab – Dec 2025