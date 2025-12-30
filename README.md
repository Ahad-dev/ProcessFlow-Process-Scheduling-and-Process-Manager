# Advanced CPU Scheduling & Process Manager

A comprehensive CPU scheduling simulator and process manager implemented in C for Linux (Ubuntu). This project demonstrates core Operating System concepts including CPU scheduling algorithms, inter-process communication, shared memory, and thread synchronization.

## Features

### CPU Scheduling Algorithms
- **FCFS (First Come First Serve)**: Non-preemptive scheduling based on arrival order
- **SJF (Shortest Job First)**: 
  - Non-preemptive: Selects shortest burst time among ready processes
  - Preemptive (SRTF): Preempts if a shorter job arrives
- **Priority Scheduling**:
  - Non-preemptive: Lower priority value = higher priority
  - Preemptive: Higher priority process can preempt current process
- **Round Robin**: Time-sharing with configurable time quantum
- **Multilevel Queue (MLQ)**: Fixed priority queues with different scheduling policies
  - Queue 0 (Priority 0-2): System processes, Round Robin (quantum=2)
  - Queue 1 (Priority 3-5): Interactive processes, Round Robin (quantum=4)
  - Queue 2 (Priority 6+): Batch processes, FCFS
- **Multilevel Feedback Queue (MLFQ)**: Dynamic priority with feedback
  - Processes start in highest priority queue
  - Demotion on full quantum usage
  - Periodic priority boost to prevent starvation

### System Features
- **Process Management**: Dynamic process creation and lifecycle management
- **Shared Memory**: POSIX shared memory for process table (for fork/exec mode)
- **Synchronization**: pthread mutexes and POSIX named semaphores
- **Metrics Collection**: Waiting time, turnaround time, response time, CPU utilization
- **Gantt Chart Visualization**: ASCII-based timeline of process execution
- **Interactive UI**: Menu-driven console interface
- **Batch Mode**: Run scenarios from files
- **Algorithm Comparison**: Run all algorithms on a scenario and get a recommendation for the best one based on weighted performance metrics

## Project Structure

```
cpu-scheduler/
├── include/
│   ├── process.h         # Process data structure
│   ├── process_table.h   # Process table with shared memory
│   ├── scheduler.h       # Scheduler orchestration
│   ├── ipc.h             # Inter-process communication
│   ├── ui.h              # User interface
│   ├── metrics.h         # Performance metrics
│   └── compare.h         # Algorithm comparison & recommendation
├── src/
│   ├── main.c            # Entry point
│   ├── process.c         # Process management
│   ├── process_table.c   # Process table operations
│   ├── scheduler.c       # Scheduler framework
│   ├── fcfs.c            # FCFS algorithm
│   ├── sjf.c             # SJF algorithm
│   ├── priority.c        # Priority scheduling
│   ├── rr.c              # Round Robin algorithm
│   ├── mlq.c             # Multilevel Queue algorithm
│   ├── mlfq.c            # Multilevel Feedback Queue algorithm
│   ├── compare.c         # Algorithm comparison & recommendation
│   ├── ipc.c             # IPC implementation
│   ├── ui.c              # Console UI
│   └── metrics.c         # Metrics and Gantt chart
├── tests/
│   └── test_scheduler.c  # Unit tests
├── examples/
│   ├── sample1.csv       # Sample scenario (CSV)
│   └── sample2.json      # Sample scenario (JSON)
├── Makefile
└── README.md
```

## Requirements

- **Operating System**: Linux (Ubuntu 18.04+ recommended)
- **Compiler**: GCC with C99 support
- **Libraries**: 
  - POSIX threads (pthread)
  - POSIX real-time extensions (librt)

## Building

### Quick Start

```bash
# Clone or extract the project
cd cpu-scheduler

# Build the project
make

# Run the program
make run
```

### Build Targets

```bash
make          # Build main executable
make all      # Build everything including tests
make run      # Build and run
make test     # Build and run unit tests
make demo     # Run with sample scenario
make clean    # Remove build artifacts
make clean-ipc # Clean shared memory resources (after crash)
make debug    # Build with debugging symbols
make release  # Build optimized version
```

## Usage

### Interactive Mode

```bash
./bin/cpu_scheduler
```

This launches the menu-driven interface:
1. Add Process - Enter arrival time, burst time, and priority
2. View Process Table - Display all processes
3. Run FCFS - Execute First Come First Serve
4. Run SJF - Execute Shortest Job First
5. Run Priority - Execute Priority Scheduling
6. Run Round Robin - Execute Round Robin
7. Set Time Quantum - Configure RR quantum
8. Toggle Mode - Switch simulation/real mode
9. Clear Process Table
10. Load Sample Processes
0. Exit

### Batch Mode

```bash
# Run specific algorithm on scenario file
./bin/cpu_scheduler --scenario examples/sample1.csv --algorithm fcfs

# Run Round Robin with specific quantum
./bin/cpu_scheduler --scenario examples/sample1.csv --algorithm rr --quantum 4

# Run with verbose output
./bin/cpu_scheduler --scenario examples/sample1.csv --algorithm sjf-p --verbose
```

### Command Line Options

| Option | Description |
|--------|-------------|
| `--help, -h` | Show help message |
| `--scenario FILE` | Load processes from file |
| `--algorithm ALG` | Algorithm: fcfs, sjf, sjf-p, priority, priority-p, rr, mlq, mlfq |
| `--quantum N` | Time quantum for Round Robin (default: 4) |
| `--mode MODE` | Mode: simulation or real |
| `--verbose` | Enable verbose output |

### Scenario File Formats

**CSV Format** (sample1.csv):
```csv
# arrival,burst,priority
0,5,2
1,3,1
2,8,4
3,6,3
```

**JSON Format** (sample2.json):
```json
{
  "processes": [
    {"arrival": 0, "burst": 5, "priority": 2},
    {"arrival": 1, "burst": 3, "priority": 1},
    {"arrival": 2, "burst": 8, "priority": 4},
    {"arrival": 3, "burst": 6, "priority": 3}
  ]
}
```

## Example Output

```
========================================
Running: Round Robin
========================================

Starting Round Robin scheduling with 4 processes, quantum=4...

Time 0: P1 starts/resumes (remaining=5, quantum=4)
Time 4: P1 quantum expired (remaining=1)
Time 4: P2 starts/resumes (remaining=3, quantum=4)
Time 7: P2 completed
...

╔════════════════════════════════════════════════════════════════════╗
║                         GANTT CHART                                ║
╚════════════════════════════════════════════════════════════════════╝

┌────┬───┬────┬───┬────┬───┬───┐
│ P1 │P2 │ P3 │P4 │ P1 │P3 │P4 │
└────┴───┴────┴───┴────┴───┴───┘
0    4   7   11  15  16  20  22

╔═══════╦═════════╦═══════╦════════════╦════════════╦═════════╦══════════╗
║ PID   ║ Arrival ║ Burst ║ Completion ║ Turnaround ║ Waiting ║ Response ║
╠═══════╬═════════╬═══════╬════════════╬════════════╬═════════╬══════════╣
║  P1   ║    0    ║   5   ║     16     ║     16     ║   11    ║     0    ║
║  P2   ║    1    ║   3   ║      7     ║      6     ║    3    ║     3    ║
║  P3   ║    2    ║   8   ║     20     ║     18     ║   10    ║     5    ║
║  P4   ║    3    ║   6   ║     22     ║     19     ║   13    ║     8    ║
╚═══════╩═════════╩═══════╩════════════╩════════════╩═════════╩══════════╝

╔════════════════════════════════════════════════════════════════════╗
║               SCHEDULING METRICS REPORT                            ║
╠════════════════════════════════════════════════════════════════════╣
║ Algorithm: Round Robin                                             ║
╠════════════════════════════════════════════════════════════════════╣
║ Total Simulation Time:                22 time units                ║
║ CPU Utilization:                  100.00 %                         ║
╠════════════════════════════════════════════════════════════════════╣
║ Average Waiting Time:              9.25 time units                 ║
║ Average Turnaround Time:          14.75 time units                 ║
║ Average Response Time:             4.00 time units                 ║
╚════════════════════════════════════════════════════════════════════╝
```

## OS Concepts Demonstrated

### 1. CPU Scheduling
- Multiple scheduling algorithms with different characteristics
- Preemptive vs non-preemptive scheduling
- Ready queue management

### 2. Process Management
- Process states (READY, RUNNING, WAITING, TERMINATED)
- Process Control Block (PCB) implementation
- Dynamic process creation and termination

### 3. Inter-Process Communication (IPC)
- POSIX shared memory (shm_open, mmap)
- Named semaphores for synchronization
- Optional POSIX message queues

### 4. Synchronization
- pthread mutexes for thread safety
- Semaphores for cross-process synchronization
- Condition variables for process scheduling signals

### 5. Memory Management
- Dynamic allocation of process structures
- Memory tracking and statistics
- Proper cleanup and resource deallocation

## Testing

```bash
# Run all tests
make test

# Expected output includes tests for:
# - FCFS with known results
# - SJF (preemptive and non-preemptive)
# - Priority scheduling
# - Round Robin with different quanta
```

## Troubleshooting

### Shared Memory Issues
If the program crashes, shared memory resources may not be cleaned up:
```bash
make clean-ipc
# Or manually:
rm -f /dev/shm/cpu_scheduler_*
rm -f /dev/shm/sem.cpu_scheduler_*
```

### Permission Denied
Ensure you have permissions to create shared memory:
```bash
ls -la /dev/shm/
```

### Build Errors
Make sure required packages are installed:
```bash
sudo apt-get update
sudo apt-get install build-essential
```

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Run tests: `make test`
5. Submit a pull request

## License

This project is for educational purposes. Feel free to use and modify for learning.

## References

- Operating System Concepts by Silberschatz, Galvin, Gagne
- Advanced Programming in the UNIX Environment by W. Richard Stevens
- POSIX Programmer's Guide by Donald Lewine
