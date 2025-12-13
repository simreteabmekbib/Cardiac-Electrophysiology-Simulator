# #!/usr/bin/env python3
# """
# Cardiac Electrophysiology Simulator - Performance Analysis Suite
# Analyzes strong scaling, communication overhead, and MPI+OpenMP performance
# """

# import subprocess
# import re
# import sys
# import os
# import json
# from pathlib import Path
# import numpy as np
# import matplotlib.pyplot as plt
# from matplotlib.ticker import MaxNLocator

# class SimulationRunner:
#     def __init__(self, executable="./cardiacsim", timeout=300):
#         self.executable = executable
#         self.timeout = timeout
        
#     def run(self, n, t, px, py, omp_threads=1, no_comm=False):
#         """Run simulation and extract performance metrics"""
#         cmd = [
#             "mpirun", "-n", str(px * py),
#             self.executable,
#             "-n", str(n),
#             "-t", str(t),
#             "-x", str(px),
#             "-y", str(py),
#             "-omp", str(omp_threads)
#         ]
        
#         if no_comm:
#             cmd.append("-nocomm")
        
#         try:
#             result = subprocess.run(
#                 cmd, 
#                 capture_output=True, 
#                 text=True, 
#                 timeout=self.timeout,
#                 cwd=os.path.dirname(self.executable) or "."
#             )
            
#             # Parse output
#             output = result.stdout + result.stderr
#             metrics = self._parse_output(output)
#             return metrics
            
#         except subprocess.TimeoutExpired:
#             print(f"WARNING: Simulation timed out for n={n}, px={px}, py={py}")
#             return None
#         except Exception as e:
#             print(f"ERROR: {e}")
#             return None
    
#     def _parse_output(self, output):
#         """Extract metrics from simulator output"""
#         metrics = {}
        
#         patterns = {
#             'gflops': r'Sustained Gflops\s*:\s*([\d.]+)',
#             'bandwidth': r'Sustained Bandwidth\s*:\s*([\d.]+)',
#             'elapsed': r'Elapsed Time \(sec\)\s*:\s*([\d.]+)',
#             'iterations': r'Number of Iterations\s*:\s*(\d+)',
#             'l2norm': r'L2norm\s*:\s*([\d.]+)',
#             'max': r'Max\s*:\s*([\d.]+)'
#         }
        
#         for key, pattern in patterns.items():
#             match = re.search(pattern, output)
#             if match:
#                 metrics[key] = float(match.group(1))
        
#         return metrics if metrics else None


# def strong_scaling_study(runner, n=1024, t=100):
#     """Conduct strong scaling study: fix problem, vary process count"""
#     print("\n" + "="*70)
#     print("STRONG SCALING STUDY (N=1024, T=100)")
#     print("="*70)
    
#     results = {
#         '1D': {},  # px varies, py=1
#         '2D': {}   # Both px and py vary
#     }
    
#     # 1D Scaling: processes along columns
#     geometries_1d = [
#         (1, 1), (2, 1), (4, 1), (8, 1), (16, 1)
#     ]
    
#     print("\n1D Geometry (px x py):")
#     print(f"{'Config':<12} {'Procs':<8} {'Time(s)':<12} {'Gflops':<12} {'Speedup':<12}")
#     print("-" * 60)
    
#     baseline_1d = None
#     for px, py in geometries_1d:
#         metrics = runner.run(n, t, px, py, omp_threads=1)
#         if metrics:
#             gflops = metrics.get('gflops', 0)
#             elapsed = metrics.get('elapsed', 0)
#             results['1D'][(px, py)] = metrics
            
#             if baseline_1d is None:
#                 baseline_1d = gflops
#                 speedup = 1.0
#             else:
#                 speedup = gflops / baseline_1d if baseline_1d else 1.0
            
#             print(f"{px}x{py:<10} {px*py:<8} {elapsed:<12.3f} {gflops:<12.2f} {speedup:<12.2f}")
    
#     # 2D Scaling
#     geometries_2d = [
#         (1, 1), (1, 2), (2, 2), (2, 4), (4, 4)
#     ]
    
#     print("\n\n2D Geometry (px x py):")
#     print(f"{'Config':<12} {'Procs':<8} {'Time(s)':<12} {'Gflops':<12} {'Speedup':<12}")
#     print("-" * 60)
    
#     baseline_2d = None
#     for px, py in geometries_2d:
#         metrics = runner.run(n, t, px, py, omp_threads=1)
#         if metrics:
#             gflops = metrics.get('gflops', 0)
#             elapsed = metrics.get('elapsed', 0)
#             results['2D'][(px, py)] = metrics
            
#             if baseline_2d is None:
#                 baseline_2d = gflops
#                 speedup = 1.0
#             else:
#                 speedup = gflops / baseline_2d if baseline_2d else 1.0
            
#             print(f"{px}x{py:<10} {px*py:<8} {elapsed:<12.3f} {gflops:<12.2f} {speedup:<12.2f}")
    
#     return results


# def communication_study(runner, start_n=1024, target_overhead=0.25):
#     """Indirect method: measure communication overhead by disabling it"""
#     print("\n" + "="*70)
#     print("COMMUNICATION OVERHEAD STUDY")
#     print("="*70)
#     print("\nIndirect method: Run with and without communication")
#     print(f"Target communication overhead: {target_overhead*100:.1f}%\n")
    
#     results = []
    
#     n = start_n
#     iteration = 0
    
#     print(f"{'Iter':<6} {'N':<8} {'With Comm':<15} {'No Comm':<15} {'Overhead %':<15}")
#     print("-" * 60)
    
#     while True:
#         # Run with communication
#         metrics_with = runner.run(n, 100, 4, 2, omp_threads=1, no_comm=False)
        
#         # Run without communication
#         metrics_without = runner.run(n, 100, 4, 2, omp_threads=1, no_comm=True)
        
#         if not metrics_with or not metrics_without:
#             break
        
#         time_with = metrics_with.get('elapsed', 0)
#         time_without = metrics_without.get('elapsed', 0)
        
#         if time_with > 0:
#             overhead = (time_with - time_without) / time_with
#         else:
#             overhead = 0
        
#         results.append({
#             'n': n,
#             'time_with': time_with,
#             'time_without': time_without,
#             'overhead': overhead
#         })
        
#         print(f"{iteration:<6} {n:<8} {time_with:<15.3f} {time_without:<15.3f} {overhead*100:<15.1f}%")
        
#         if overhead >= target_overhead:
#             print(f"\nTarget overhead reached at N={n} ({overhead*100:.1f}%)")
#             break
        
#         # Shrink problem by √2
#         n = int(n / np.sqrt(2))
#         iteration += 1
        
#         if n < 100:  # Minimum sensible problem size
#             print("\nMinimum problem size reached")
#             break
    
#     return results


# def hybrid_scaling_study(runner, n=1024, t=100, total_cores=16):
#     """MPI+OpenMP hybrid scaling with fixed total cores"""
#     print("\n" + "="*70)
#     print(f"HYBRID MPI+OpenMP SCALING (N={n}, T={t}, Total Cores={total_cores})")
#     print("="*70)
#     print("\nUsing 1D geometry (px=1, py=num_procs)\n")
    
#     results = {'mpi_only': {}, 'hybrid': {}}
    
#     # Pure MPI
#     print("Pure MPI (1D geometry, py=P, threads=1):")
#     print(f"{'Procs':<8} {'Threads':<10} {'Time(s)':<12} {'Gflops':<12} {'Efficiency':<12}")
#     print("-" * 60)
    
#     mpi_baseline = None
#     for num_procs in [1, 2, 4, 8, 16]:
#         if num_procs > total_cores:
#             continue
        
#         metrics = runner.run(n, t, 1, num_procs, omp_threads=1)
#         if metrics:
#             gflops = metrics.get('gflops', 0)
#             elapsed = metrics.get('elapsed', 0)
#             results['mpi_only'][num_procs] = metrics
            
#             if mpi_baseline is None:
#                 mpi_baseline = gflops
#                 efficiency = 1.0
#             else:
#                 efficiency = gflops / (mpi_baseline * num_procs)
            
#             print(f"{num_procs:<8} {1:<10} {elapsed:<12.3f} {gflops:<12.2f} {efficiency:<12.2%}")
    
#     # Hybrid MPI+OpenMP
#     print("\n\nHybrid MPI+OpenMP (1D geometry, py=P, threads=T):")
#     print(f"{'Procs':<8} {'Threads':<10} {'Time(s)':<12} {'Gflops':<12} {'vs Pure MPI':<12}")
#     print("-" * 60)
    
#     hybrid_configs = [
#         (2, 2), (2, 4), (2, 8),
#         (4, 2), (4, 4),
#         (8, 2),
#     ]
    
#     for num_procs, num_threads in hybrid_configs:
#         if num_procs * num_threads > total_cores:
#             continue
        
#         metrics = runner.run(n, t, 1, num_procs, omp_threads=num_threads)
#         if metrics:
#             gflops = metrics.get('gflops', 0)
#             elapsed = metrics.get('elapsed', 0)
#             results['hybrid'][(num_procs, num_threads)] = metrics
            
#             # Compare to pure MPI with same number of processes
#             if num_procs in results['mpi_only']:
#                 mpi_gflops = results['mpi_only'][num_procs].get('gflops', 1)
#                 improvement = gflops / mpi_gflops
#             else:
#                 improvement = 1.0
            
#             print(f"{num_procs:<8} {num_threads:<10} {elapsed:<12.3f} {gflops:<12.2f} {improvement:<12.2f}x")
    
#     return results


# def generate_plots(strong_results, comm_results, hybrid_results):
#     """Generate performance visualization plots"""
    
#     fig, axes = plt.subplots(2, 2, figsize=(14, 10))
#     fig.suptitle('Cardiac Electrophysiology Simulator - Performance Analysis', 
#                  fontsize=14, fontweight='bold')
    
#     # Plot 1: Strong Scaling Comparison
#     ax = axes[0, 0]
    
#     procs_1d = sorted([px*py for px, py in strong_results['1D'].keys()])
#     gflops_1d = [strong_results['1D'][(p, 1)].get('gflops', 0) for p in [1, 2, 4, 8, 16] if (p, 1) in strong_results['1D']]
#     procs_1d = [1, 2, 4, 8, 16][:len(gflops_1d)]
    
#     ax.plot(procs_1d, gflops_1d, 'o-', linewidth=2, markersize=8, label='1D Geometry')
#     ax.set_xlabel('Number of Processes')
#     ax.set_ylabel('Performance (Gflops)')
#     ax.set_title('Strong Scaling (N=1024, T=100)')
#     ax.grid(True, alpha=0.3)
#     ax.legend()
#     ax.xaxis.set_major_locator(MaxNLocator(integer=True))
    
#     # Plot 2: Communication Overhead
#     ax = axes[0, 1]
#     if comm_results:
#         ns = [r['n'] for r in comm_results]
#         overheads = [r['overhead']*100 for r in comm_results]
#         ax.plot(ns, overheads, 's-', linewidth=2, markersize=8, color='red')
#         ax.axhline(y=25, color='green', linestyle='--', label='Target (25%)')
#         ax.set_xlabel('Grid Size (N)')
#         ax.set_ylabel('Communication Overhead (%)')
#         ax.set_title('Communication Overhead vs Problem Size')
#         ax.grid(True, alpha=0.3)
#         ax.legend()
    
#     # Plot 3: Hybrid Performance
#     ax = axes[1, 0]
#     if 'mpi_only' in hybrid_results and hybrid_results['mpi_only']:
#         procs_mpi = sorted(hybrid_results['mpi_only'].keys())
#         gflops_mpi = [hybrid_results['mpi_only'][p].get('gflops', 0) for p in procs_mpi]
#         ax.plot(procs_mpi, gflops_mpi, 'o-', linewidth=2, markersize=8, label='Pure MPI')
    
#     if 'hybrid' in hybrid_results and hybrid_results['hybrid']:
#         for (p, t) in hybrid_results['hybrid'].keys():
#             ax.scatter(p, hybrid_results['hybrid'][(p, t)].get('gflops', 0), 
#                       s=100, label=f'MPI:{p} OMP:{t}', alpha=0.7)
    
#     ax.set_xlabel('MPI Processes')
#     ax.set_ylabel('Performance (Gflops)')
#     ax.set_title('MPI vs Hybrid MPI+OpenMP')
#     ax.grid(True, alpha=0.3)
#     ax.legend(fontsize=8)
    
#     # Plot 4: Speedup
#     ax = axes[1, 1]
#     if strong_results['1D']:
#         baseline_gflops = strong_results['1D'][(1, 1)].get('gflops', 1)
#         procs = sorted([p for p, _ in strong_results['1D'].keys()])
#         speedups = []
#         for p, _ in sorted(strong_results['1D'].keys()):
#             gflops = strong_results['1D'][(p, _)].get('gflops', baseline_gflops)
#             speedups.append(gflops / baseline_gflops)
        
#         ax.plot(procs, speedups, 'o-', linewidth=2, markersize=8, label='Actual')
#         ax.plot(procs, procs, 's--', linewidth=2, markersize=6, alpha=0.5, label='Ideal')
#         ax.set_xlabel('Number of Processes')
#         ax.set_ylabel('Speedup')
#         ax.set_title('Speedup vs Ideal Scaling')
#         ax.grid(True, alpha=0.3)
#         ax.legend()
#         ax.xaxis.set_major_locator(MaxNLocator(integer=True))
    
#     plt.tight_layout()
#     plt.savefig('performance_analysis.png', dpi=150, bbox_inches='tight')
#     print("\n✓ Saved performance_analysis.png")
#     plt.show()


# def main():
#     if len(sys.argv) > 1:
#         executable = sys.argv[1]
#     else:
#         executable = "./cardiacsim"
    
#     if not os.path.exists(executable):
#         print(f"ERROR: Executable not found: {executable}")
#         print("Please compile with: make")
#         sys.exit(1)
    
#     runner = SimulationRunner(executable)
    
#     # Run studies
#     strong_results = strong_scaling_study(runner, n=1024, t=100)
#     comm_results = communication_study(runner)
#     hybrid_results = hybrid_scaling_study(runner, n=1024, t=100)
    
#     # Save results
#     results_dict = {
#         'strong_scaling': strong_results,
#         'communication': comm_results,
#         'hybrid': hybrid_results
#     }
    
#     with open('performance_results.json', 'w') as f:
#         json.dump(results_dict, f, indent=2, default=str)
#     print("\n✓ Saved performance_results.json")
    
#     # Generate plots
#     try:
#         generate_plots(strong_results, comm_results, hybrid_results)
#     except Exception as e:
#         print(f"Warning: Could not generate plots: {e}")
    
#     print("\n" + "="*70)
#     print("ANALYSIS COMPLETE")
#     print("="*70)


# if __name__ == '__main__':
#     main()

#!/usr/bin/env python3
"""
Cardiac Electrophysiology Simulator - Performance Analysis Suite
Analyzes strong scaling, communication overhead, and MPI+OpenMP performance
"""

import subprocess
import re
import sys
import os
import json
from pathlib import Path
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator

class SimulationRunner:
    def __init__(self, executable="./cardiacsim", timeout=300):
        self.executable = executable
        self.timeout = timeout
        
    def run(self, n, t, px, py, omp_threads=1, no_comm=False):
        """Run simulation and extract performance metrics"""
        cmd = [
            "mpirun", "-n", str(px * py),
            self.executable,
            "-n", str(n),
            "-t", str(t),
            "-x", str(px),
            "-y", str(py),
            "-omp", str(omp_threads)
        ]
        
        if no_comm:
            cmd.append("-nocomm")
        
        try:
            result = subprocess.run(
                cmd, 
                capture_output=True, 
                text=True, 
                timeout=self.timeout,
                cwd=os.path.dirname(self.executable) or "."
            )
            
            # Parse output
            output = result.stdout + result.stderr
            metrics = self._parse_output(output)
            return metrics
            
        except subprocess.TimeoutExpired:
            print(f"WARNING: Simulation timed out for n={n}, px={px}, py={py}")
            return None
        except Exception as e:
            print(f"ERROR: {e}")
            return None
    
    def _parse_output(self, output):
        """Extract metrics from simulator output"""
        metrics = {}
        
        patterns = {
            'gflops': r'Sustained Gflops\s*:\s*([\d.]+)',
            'bandwidth': r'Sustained Bandwidth\s*:\s*([\d.]+)',
            'elapsed': r'Elapsed Time \(sec\)\s*:\s*([\d.]+)',
            'iterations': r'Number of Iterations\s*:\s*(\d+)',
            'l2norm': r'L2norm\s*:\s*([\d.]+)',
            'max': r'Max\s*:\s*([\d.]+)'
        }
        
        for key, pattern in patterns.items():
            match = re.search(pattern, output)
            if match:
                metrics[key] = float(match.group(1))
        
        return metrics if metrics else None


def strong_scaling_study(runner, n=1024, t=100):
    """Conduct strong scaling study: fix problem, vary process count"""
    print("\n" + "="*70)
    print("STRONG SCALING STUDY (N=1024, T=100)")
    print("="*70)
    
    results = {
        '1D': {},  # px varies, py=1
        '2D': {}   # Both px and py vary
    }
    
    # 1D Scaling: processes along columns
    geometries_1d = [
        (1, 1), (2, 1), (4, 1), (8, 1), (16, 1)
    ]
    
    print("\n1D Geometry (px x py):")
    print(f"{'Config':<12} {'Procs':<8} {'Time(s)':<12} {'Gflops':<12} {'Speedup':<12}")
    print("-" * 60)
    
    baseline_1d = None
    for px, py in geometries_1d:
        metrics = runner.run(n, t, px, py, omp_threads=1)
        if metrics:
            gflops = metrics.get('gflops', 0)
            elapsed = metrics.get('elapsed', 0)
            results['1D'][(px, py)] = metrics
            
            if baseline_1d is None:
                baseline_1d = gflops
                speedup = 1.0
            else:
                speedup = gflops / baseline_1d if baseline_1d else 1.0
            
            print(f"{px}x{py:<10} {px*py:<8} {elapsed:<12.3f} {gflops:<12.2f} {speedup:<12.2f}")
    
    # 2D Scaling
    geometries_2d = [
        (1, 1), (1, 2), (2, 2), (2, 4), (4, 4)
    ]
    
    print("\n\n2D Geometry (px x py):")
    print(f"{'Config':<12} {'Procs':<8} {'Time(s)':<12} {'Gflops':<12} {'Speedup':<12}")
    print("-" * 60)
    
    baseline_2d = None
    for px, py in geometries_2d:
        metrics = runner.run(n, t, px, py, omp_threads=1)
        if metrics:
            gflops = metrics.get('gflops', 0)
            elapsed = metrics.get('elapsed', 0)
            results['2D'][(px, py)] = metrics
            
            if baseline_2d is None:
                baseline_2d = gflops
                speedup = 1.0
            else:
                speedup = gflops / baseline_2d if baseline_2d else 1.0
            
            print(f"{px}x{py:<10} {px*py:<8} {elapsed:<12.3f} {gflops:<12.2f} {speedup:<12.2f}")
    
    return results


def communication_study(runner, start_n=1024, target_overhead=0.25):
    """Indirect method: measure communication overhead by disabling it"""
    print("\n" + "="*70)
    print("COMMUNICATION OVERHEAD STUDY")
    print("="*70)
    print("\nIndirect method: Run with and without communication")
    print(f"Target communication overhead: {target_overhead*100:.1f}%\n")
    
    results = []
    
    n = start_n
    iteration = 0
    
    print(f"{'Iter':<6} {'N':<8} {'With Comm':<15} {'No Comm':<15} {'Overhead %':<15}")
    print("-" * 60)
    
    while True:
        # Run with communication
        metrics_with = runner.run(n, 100, 4, 2, omp_threads=1, no_comm=False)
        
        # Run without communication
        metrics_without = runner.run(n, 100, 4, 2, omp_threads=1, no_comm=True)
        
        if not metrics_with or not metrics_without:
            break
        
        time_with = metrics_with.get('elapsed', 0)
        time_without = metrics_without.get('elapsed', 0)
        
        if time_with > 0:
            overhead = (time_with - time_without) / time_with
        else:
            overhead = 0
        
        results.append({
            'n': n,
            'time_with': time_with,
            'time_without': time_without,
            'overhead': overhead
        })
        
        print(f"{iteration:<6} {n:<8} {time_with:<15.3f} {time_without:<15.3f} {overhead*100:<15.1f}%")
        
        if overhead >= target_overhead:
            print(f"\nTarget overhead reached at N={n} ({overhead*100:.1f}%)")
            break
        
        # Shrink problem by √2
        n = int(n / np.sqrt(2))
        iteration += 1
        
        if n < 100:  # Minimum sensible problem size
            print("\nMinimum problem size reached")
            break
    
    return results


def hybrid_scaling_study(runner, n=1024, t=100, total_cores=16):
    """MPI+OpenMP hybrid scaling with fixed total cores"""
    print("\n" + "="*70)
    print(f"HYBRID MPI+OpenMP SCALING (N={n}, T={t}, Total Cores={total_cores})")
    print("="*70)
    print("\nUsing 1D geometry (px=1, py=num_procs)\n")
    
    results = {'mpi_only': {}, 'hybrid': {}}
    
    # Pure MPI
    print("Pure MPI (1D geometry, py=P, threads=1):")
    print(f"{'Procs':<8} {'Threads':<10} {'Time(s)':<12} {'Gflops':<12} {'Efficiency':<12}")
    print("-" * 60)
    
    mpi_baseline = None
    for num_procs in [1, 2, 4, 8, 16]:
        if num_procs > total_cores:
            continue
        
        metrics = runner.run(n, t, 1, num_procs, omp_threads=1)
        if metrics:
            gflops = metrics.get('gflops', 0)
            elapsed = metrics.get('elapsed', 0)
            results['mpi_only'][num_procs] = metrics
            
            if mpi_baseline is None:
                mpi_baseline = gflops
                efficiency = 1.0
            else:
                efficiency = gflops / (mpi_baseline * num_procs)
            
            print(f"{num_procs:<8} {1:<10} {elapsed:<12.3f} {gflops:<12.2f} {efficiency:<12.2%}")
    
    # Hybrid MPI+OpenMP
    print("\n\nHybrid MPI+OpenMP (1D geometry, py=P, threads=T):")
    print(f"{'Procs':<8} {'Threads':<10} {'Time(s)':<12} {'Gflops':<12} {'vs Pure MPI':<12}")
    print("-" * 60)
    
    hybrid_configs = [
        (2, 2), (2, 4), (2, 8),
        (4, 2), (4, 4),
        (8, 2),
    ]
    
    for num_procs, num_threads in hybrid_configs:
        if num_procs * num_threads > total_cores:
            continue
        
        metrics = runner.run(n, t, 1, num_procs, omp_threads=num_threads)
        if metrics:
            gflops = metrics.get('gflops', 0)
            elapsed = metrics.get('elapsed', 0)
            results['hybrid'][(num_procs, num_threads)] = metrics
            
            # Compare to pure MPI with same number of processes
            if num_procs in results['mpi_only']:
                mpi_gflops = results['mpi_only'][num_procs].get('gflops', 1)
                improvement = gflops / mpi_gflops
            else:
                improvement = 1.0
            
            print(f"{num_procs:<8} {num_threads:<10} {elapsed:<12.3f} {gflops:<12.2f} {improvement:<12.2f}x")
    
    return results


def generate_plots(strong_results, comm_results, hybrid_results):
    """Generate performance visualization plots"""
    
    fig, axes = plt.subplots(2, 2, figsize=(14, 10))
    fig.suptitle('Cardiac Electrophysiology Simulator - Performance Analysis', 
                 fontsize=14, fontweight='bold')
    
    # Plot 1: Strong Scaling Comparison
    ax = axes[0, 0]
    
    if '1D' in strong_results and strong_results['1D']:
        procs_1d = []
        gflops_1d = []
        for (px, py) in sorted(strong_results['1D'].keys()):
            if py == 1:  # 1D geometry
                procs_1d.append(px * py)
                gflops_1d.append(strong_results['1D'][(px, py)].get('gflops', 0))
        
        if procs_1d and gflops_1d:
            ax.plot(procs_1d, gflops_1d, 'o-', linewidth=2, markersize=8, label='1D Geometry')
    
    ax.set_xlabel('Number of Processes')
    ax.set_ylabel('Performance (Gflops)')
    ax.set_title('Strong Scaling (N=1024, T=100)')
    ax.grid(True, alpha=0.3)
    ax.legend()
    ax.xaxis.set_major_locator(MaxNLocator(integer=True))
    
    # Plot 2: Communication Overhead
    ax = axes[0, 1]
    if comm_results:
        ns = [r['n'] for r in comm_results]
        overheads = [r['overhead']*100 for r in comm_results]
        ax.plot(ns, overheads, 's-', linewidth=2, markersize=8, color='red')
        ax.axhline(y=25, color='green', linestyle='--', label='Target (25%)')
        ax.set_xlabel('Grid Size (N)')
        ax.set_ylabel('Communication Overhead (%)')
        ax.set_title('Communication Overhead vs Problem Size')
        ax.grid(True, alpha=0.3)
        ax.legend()
    
    # Plot 3: Hybrid Performance
    ax = axes[1, 0]
    if 'mpi_only' in hybrid_results and hybrid_results['mpi_only']:
        procs_mpi = sorted(hybrid_results['mpi_only'].keys())
        gflops_mpi = [hybrid_results['mpi_only'][p].get('gflops', 0) for p in procs_mpi]
        ax.plot(procs_mpi, gflops_mpi, 'o-', linewidth=2, markersize=8, label='Pure MPI')
    
    if 'hybrid' in hybrid_results and hybrid_results['hybrid']:
        configs = sorted(hybrid_results['hybrid'].keys())
        for config in configs:
            p, t = config
            gflops = hybrid_results['hybrid'][config].get('gflops', 0)
            ax.scatter(p, gflops, s=100, alpha=0.7, label=f'MPI:{p} OMP:{t}')
    
    ax.set_xlabel('MPI Processes')
    ax.set_ylabel('Performance (Gflops)')
    ax.set_title('MPI vs Hybrid MPI+OpenMP')
    ax.grid(True, alpha=0.3)
    if 'mpi_only' in hybrid_results or 'hybrid' in hybrid_results:
        ax.legend(fontsize=8)
    
    # Plot 4: Speedup
    ax = axes[1, 1]
    if strong_results['1D']:
        baseline_gflops = None
        procs = []
        speedups = []
        
        for (px, py) in sorted(strong_results['1D'].keys()):
            if py == 1:  # 1D geometry
                gflops = strong_results['1D'][(px, py)].get('gflops', 0)
                if baseline_gflops is None:
                    baseline_gflops = gflops
                procs.append(px)
                speedups.append(gflops / baseline_gflops if baseline_gflops else 1.0)
        
        if procs and speedups and baseline_gflops:
            ax.plot(procs, speedups, 'o-', linewidth=2, markersize=8, label='Actual')
            ax.plot(procs, procs, 's--', linewidth=2, markersize=6, alpha=0.5, label='Ideal')
            ax.set_xlabel('Number of Processes')
            ax.set_ylabel('Speedup')
            ax.set_title('Speedup vs Ideal Scaling')
            ax.grid(True, alpha=0.3)
            ax.legend()
            ax.xaxis.set_major_locator(MaxNLocator(integer=True))
    
    plt.tight_layout()
    plt.savefig('performance_analysis.png', dpi=150, bbox_inches='tight')
    print("\n✓ Saved performance_analysis.png")
    plt.show()


def main():
    if len(sys.argv) > 1:
        executable = sys.argv[1]
    else:
        executable = "./cardiacsim"
    
    if not os.path.exists(executable):
        print(f"ERROR: Executable not found: {executable}")
        print("Please compile with: make")
        sys.exit(1)
    
    runner = SimulationRunner(executable)
    
    # Run studies
    strong_results = strong_scaling_study(runner, n=1024, t=100)
    comm_results = communication_study(runner)
    hybrid_results = hybrid_scaling_study(runner, n=1024, t=100)
    
    # Convert tuple keys to strings for JSON serialization
    def convert_keys(d):
        """Convert tuple keys to string keys for JSON"""
        if isinstance(d, dict):
            new_dict = {}
            for k, v in d.items():
                if isinstance(k, tuple):
                    new_key = f"{k[0]}x{k[1]}"
                else:
                    new_key = str(k)
                new_dict[new_key] = convert_keys(v)
            return new_dict
        elif isinstance(d, list):
            return [convert_keys(item) for item in d]
        else:
            return d
    
    results_dict = {
        'strong_scaling': convert_keys(strong_results),
        'communication': comm_results,
        'hybrid': convert_keys(hybrid_results)
    }
    
    with open('performance_results.json', 'w') as f:
        json.dump(results_dict, f, indent=2, default=str)
    print("\n✓ Saved performance_results.json")
    
    # Generate plots
    try:
        generate_plots(strong_results, comm_results, hybrid_results)
    except Exception as e:
        print(f"Warning: Could not generate plots: {e}")
    
    print("\n" + "="*70)
    print("ANALYSIS COMPLETE")
    print("="*70)


if __name__ == '__main__':
    main()