# Advanced CPU Scheduling & Process Manager
## Project Report

---

## Table of Contents
1. [Introduction](#1-introduction)
2. [Project Features](#2-project-features)
3. [Scheduling Algorithms Implemented](#3-scheduling-algorithms-implemented)
4. [Operating System Concepts Used](#4-operating-system-concepts-used)
5. [Algorithm Analysis & Best Use Cases](#5-algorithm-analysis--best-use-cases)
6. [Implementation Architecture](#6-implementation-architecture)
7. [Conclusion](#7-conclusion)

---

## 1. Introduction

### 1.1 Project Overview

This project is a comprehensive **CPU Scheduling Simulator and Process Manager** implemented in C for Linux/Ubuntu. It provides a hands-on demonstration of core Operating System concepts, allowing users to understand how different CPU scheduling algorithms behave under various workloads.

### 1.2 Objectives

- Implement and compare multiple CPU scheduling algorithms
- Demonstrate Inter-Process Communication (IPC) mechanisms
- Provide visual representation of scheduling through Gantt charts
- Collect and analyze performance metrics
- Recommend optimal algorithms for different scenarios

### 1.3 Motivation

CPU scheduling is a fundamental concept in operating systems that directly impacts system performance, responsiveness, and resource utilization. This project bridges the gap between theoretical knowledge and practical implementation, providing:

- **Educational Value**: Students can visualize how scheduling decisions affect process execution
- **Comparative Analysis**: The built-in comparison tool helps understand trade-offs between algorithms
- **Real-world Applicability**: Supports both simulation and real process execution modes

---

## 2. Project Features

### 2.1 Core Features

| Feature | Description |
|---------|-------------|
| **8 Scheduling Algorithms** | FCFS, SJF (NP/P), Priority (NP/P), Round Robin, MLQ, MLFQ |
| **Interactive UI** | Menu-driven console interface with real-time feedback |
| **Batch Mode** | Execute scenarios from CSV/JSON files via command line |
| **Performance Metrics** | Waiting time, turnaround time, response time, CPU utilization |
| **Gantt Chart** | ASCII-based visualization of process execution timeline |
| **Algorithm Comparison** | Run all algorithms and get recommendations |

### 2.2 Advanced Features

| Feature | Description |
|---------|-------------|
| **Shared Memory Support** | POSIX shared memory for process table (fork/exec mode) |
| **Thread Synchronization** | pthread mutexes and condition variables |
| **Named Semaphores** | Cross-process synchronization |
| **Scenario Analysis** | Analyzes process characteristics before running algorithms |
| **Weighted Recommendations** | Uses scoring (40% waiting, 35% turnaround, 25% response) |

### 2.3 User Interface

```
╔════════════════════════════════════════════════════════════════════╗
║           ADVANCED CPU SCHEDULING & PROCESS MANAGER                ║
╠════════════════════════════════════════════════════════════════════╣
║  1. Add Process                                                    ║
║  2. View Process Table                                             ║
║  3-8. Run Scheduling Algorithms                                    ║
║  9. ★ Compare All & Recommend Best Algorithm ★                     ║
║  10-14. Configuration & File Operations                            ║
╚════════════════════════════════════════════════════════════════════╝
```

---

## 3. Scheduling Algorithms Implemented

### 3.1 First Come First Serve (FCFS)

**Type**: Non-preemptive

**Description**: Processes are executed in the order they arrive in the ready queue.

**Implementation Details**:
- Maintains arrival order using process arrival time
- No context switching overhead
- Simple but can cause convoy effect

```
Process Order: P1 (arrival=0) → P2 (arrival=1) → P3 (arrival=2)
Execution:     |----P1----|----P2----|----P3----|
```

---

### 3.2 Shortest Job First (SJF)

**Type**: Non-preemptive and Preemptive (SRTF)

**Description**: Selects the process with the smallest burst time.

**Non-Preemptive SJF**:
- Once a process starts, it runs to completion
- Optimal for minimizing average waiting time when all processes arrive together

**Preemptive SJF (Shortest Remaining Time First - SRTF)**:
- Currently running process can be preempted if a new process arrives with shorter burst time
- Provides better average waiting time for staggered arrivals

---

### 3.3 Priority Scheduling

**Type**: Non-preemptive and Preemptive

**Description**: Each process is assigned a priority; lower numerical value = higher priority.

**Non-Preemptive Priority**:
- Highest priority process runs to completion
- Can cause starvation of low-priority processes

**Preemptive Priority**:
- Higher priority process can preempt running process
- More responsive to urgent tasks

---

### 3.4 Round Robin (RR)

**Type**: Preemptive (Time-sliced)

**Description**: Each process gets a fixed time quantum; processes cycle through the ready queue.

**Implementation Details**:
- Uses circular queue data structure
- Configurable time quantum (default: 4)
- Provides fair CPU distribution

```
Quantum = 2
P1: |==|  |==|  |==|
P2:    |==|  |==|
P3:       |==|  |==|
```

---

### 3.5 Multilevel Queue (MLQ)

**Type**: Preemptive between queues

**Description**: Processes are permanently assigned to fixed priority queues based on their priority value.

**Queue Configuration**:

| Queue | Priority Range | Algorithm | Time Quantum |
|-------|---------------|-----------|--------------|
| 0 (System) | 0-2 | Round Robin | 2 |
| 1 (Interactive) | 3-5 | Round Robin | 4 |
| 2 (Batch) | 6+ | FCFS | N/A |

**Key Characteristics**:
- Absolute priority between queues
- No movement between queues
- Higher queue must be empty before lower queue runs

---

### 3.6 Multilevel Feedback Queue (MLFQ)

**Type**: Preemptive with dynamic priority

**Description**: Processes can move between queues based on their behavior (CPU-bound vs I/O-bound).

**Queue Configuration**:

| Queue | Time Quantum | Description |
|-------|--------------|-------------|
| 0 | 2 | Highest priority, new processes start here |
| 1 | 4 | Medium priority |
| 2 | 8 | Lowest priority |

**Rules**:
1. All new processes enter Queue 0
2. If a process uses its entire quantum → demote to lower queue
3. If a process yields before quantum expires → stay in current queue
4. **Priority Boost**: Every 20 time units, all processes return to Queue 0 (prevents starvation)

---

## 4. Operating System Concepts Used

### 4.1 Process Management

| Concept | Implementation |
|---------|---------------|
| **Process Control Block (PCB)** | `struct Process` with ID, PID, burst time, priority, state, etc. |
| **Process States** | READY, RUNNING, WAITING, TERMINATED |
| **State Transitions** | Managed by scheduler based on algorithm rules |
| **Process Table** | `struct ProcessTable` with dynamic array of processes |

### 4.2 CPU Scheduling

| Concept | Implementation |
|---------|---------------|
| **Dispatcher** | `scheduler_run()` function dispatches to algorithm implementations |
| **Context Switching** | Simulated by updating process states and recording Gantt chart entries |
| **Preemption** | Implemented in SRTF, Priority-P, RR, MLQ, MLFQ |
| **Arrival Queue** | Processes sorted by arrival time before scheduling |

### 4.3 Inter-Process Communication (IPC)

| Mechanism | Usage |
|-----------|-------|
| **POSIX Shared Memory** | `shm_open()`, `mmap()` for process table in real mode |
| **Named Semaphores** | `sem_open()`, `sem_wait()`, `sem_post()` for synchronization |
| **Message Queues** | Optional support via `mqueue.h` |

### 4.4 Thread Synchronization

| Mechanism | Usage |
|-----------|-------|
| **pthread Mutex** | Protects process table operations |
| **Mutex Attributes** | `PTHREAD_PROCESS_SHARED` for cross-process mutexes |
| **Condition Variables** | Scheduler synchronization |

### 4.5 Memory Management

| Concept | Implementation |
|---------|---------------|
| **Dynamic Allocation** | `malloc()`, `free()` with cleanup functions |
| **Memory Mapping** | `mmap()` for shared memory regions |
| **Resource Tracking** | Global tracking of IPC resources for cleanup |

---

## 5. Algorithm Analysis & Best Use Cases

### 5.1 Comparison Matrix

| Algorithm | Waiting Time | Response Time | Throughput | Fairness | Starvation |
|-----------|:------------:|:-------------:|:----------:|:--------:|:----------:|
| FCFS | Poor | Poor | Medium | Fair | No |
| SJF-NP | Optimal* | Poor | High | Unfair | Yes |
| SRTF | Good | Good | High | Unfair | Yes |
| Priority-NP | Variable | Poor | Variable | Unfair | Yes |
| Priority-P | Variable | Good | Variable | Unfair | Yes |
| Round Robin | Medium | Excellent | Medium | Excellent | No |
| MLQ | Good | Good | High | Moderate | Possible |
| MLFQ | Good | Excellent | High | Good | No |

*\*Optimal when all processes arrive at the same time*

---

### 5.2 When to Use Each Algorithm

#### FCFS (First Come First Serve)
**Best For**:
- Batch processing systems
- When all processes have similar burst times
- Simple embedded systems
- Background job processing

**Avoid When**:
- Interactive systems requiring quick response
- Processes have highly variable burst times
- Short jobs may get stuck behind long jobs (convoy effect)

---

#### SJF / SRTF (Shortest Job First)
**Best For**:
- Minimizing average waiting time
- Batch systems where burst times are known in advance
- Workloads with high variance in burst times

**Avoid When**:
- Burst times are unknown (requires estimation)
- Long processes need guaranteed completion
- Starvation of long jobs is unacceptable

---

#### Priority Scheduling
**Best For**:
- Real-time systems with different urgency levels
- Systems with clear task importance hierarchy
- Mixed workloads (system vs user processes)

**Avoid When**:
- All processes have equal importance
- Low-priority processes must complete in reasonable time
- Combined with aging mechanism if starvation is concern

---

#### Round Robin
**Best For**:
- Time-sharing systems
- Interactive systems (terminals, GUI)
- When fairness is paramount
- Multiple users sharing resources

**Quantum Selection**:
- **Small quantum (2-4)**: Better response time, more context switches
- **Large quantum (8+)**: Better throughput, approaches FCFS behavior

---

#### Multilevel Queue (MLQ)
**Best For**:
- Systems with distinct process categories
- Mixed real-time and batch workloads
- When process characteristics are known at creation

**Example Use Case**:
- Operating system scheduling (system, interactive, batch queues)
- Priority traffic in networking

---

#### Multilevel Feedback Queue (MLFQ)
**Best For**:
- General-purpose operating systems
- Unknown process behavior (learns from execution)
- Balancing responsiveness and throughput
- Preventing starvation with priority boost

**Why MLFQ is Widely Used**:
- Automatically adapts to process behavior
- Short/interactive processes stay in high-priority queues
- Long/CPU-bound processes gradually move to lower queues
- Periodic boost prevents starvation

---

### 5.3 Decision Flowchart

```
                    Start
                      │
         ┌────────────┴────────────┐
         │ Do you know burst times? │
         └────────────┬────────────┘
                ┌─────┴─────┐
               Yes          No
                │            │
    ┌───────────┴───┐    ┌──┴──────────────┐
    │ Need fairness? │    │ Need quick       │
    └───────┬───────┘    │ response?        │
      ┌─────┴─────┐      └────────┬─────────┘
     Yes          No         ┌────┴────┐
      │            │        Yes         No
      ↓            ↓         │          │
  Round Robin   SJF/SRTF     ↓          ↓
                           MLFQ       FCFS
                           
         ┌────────────┴────────────┐
         │ Have priority levels?    │
         └────────────┬────────────┘
                ┌─────┴─────┐
               Yes          No
                │            │
                ↓            ↓
         MLQ or Priority  Round Robin
              Scheduling    or MLFQ
```

---

## 6. Implementation Architecture

### 6.1 Module Structure

```
┌─────────────────────────────────────────────────────────────┐
│                        main.c                               │
│              (Entry point, signal handling)                 │
└─────────────────────────┬───────────────────────────────────┘
                          │
          ┌───────────────┼───────────────┐
          ▼               ▼               ▼
    ┌──────────┐    ┌──────────┐    ┌──────────┐
    │  ui.c    │    │scheduler │    │ compare  │
    │  (Menu,  │    │   .c     │    │   .c     │
    │  Input)  │    │(Dispatch)│    │(Analysis)│
    └────┬─────┘    └────┬─────┘    └────┬─────┘
         │               │               │
         └───────────────┼───────────────┘
                         │
    ┌────────────────────┼────────────────────┐
    ▼                    ▼                    ▼
┌────────┐         ┌──────────┐         ┌──────────┐
│ fcfs.c │         │  sjf.c   │         │   rr.c   │
│        │         │          │         │          │
└────────┘         └──────────┘         └──────────┘
┌────────┐         ┌──────────┐
│priority│         │ mlq.c    │  ┌──────────┐
│  .c    │         │ mlfq.c   │  │metrics.c │
└────────┘         └──────────┘  └──────────┘
                         │
          ┌──────────────┼──────────────┐
          ▼              ▼              ▼
    ┌──────────┐   ┌──────────┐   ┌──────────┐
    │process.c │   │process_  │   │  ipc.c   │
    │          │   │table.c   │   │          │
    └──────────┘   └──────────┘   └──────────┘
```

### 6.2 Data Flow

```
Scenario File ──▶ Load Processes ──▶ Process Table
                                          │
                                          ▼
                              ┌───────────────────┐
                              │  Scheduler Context │
                              │  • Process Table   │
                              │  • Configuration   │
                              │  • Metrics         │
                              │  • Gantt Chart     │
                              └─────────┬─────────┘
                                        │
                    ┌───────────────────┼───────────────────┐
                    ▼                   ▼                   ▼
              Algorithm 1         Algorithm 2         Algorithm N
                    │                   │                   │
                    └───────────────────┼───────────────────┘
                                        ▼
                              ┌───────────────────┐
                              │  Results          │
                              │  • Gantt Chart    │
                              │  • Metrics        │
                              │  • Recommendation │
                              └───────────────────┘
```

---

## 7. Conclusion

### 7.1 Key Achievements

1. **Comprehensive Implementation**: Successfully implemented 8 different CPU scheduling algorithms with both preemptive and non-preemptive variants

2. **Real OS Concepts**: Demonstrated practical use of:
   - POSIX shared memory and semaphores
   - Thread synchronization with mutexes
   - Process state management

3. **Analysis Tools**: Built-in comparison and recommendation system helps users understand algorithm trade-offs

4. **Extensible Design**: Modular architecture allows easy addition of new algorithms

### 7.2 Learning Outcomes

- Understanding of how scheduling decisions impact system performance
- Hands-on experience with IPC mechanisms
- Appreciation for trade-offs in algorithm design
- Practical C programming for systems software

### 7.3 Future Enhancements

- Add real-time scheduling algorithms (Rate Monotonic, EDF)
- Implement I/O burst simulation
- Add graphical Gantt chart visualization
- Support for multi-core scheduling simulation
- Network-based distributed scheduling

---

## Appendix: Usage Examples

### Running with Scenario File
```bash
./bin/cpu_scheduler --scenario scenarios/test_10_mixed.csv --algorithm mlfq
```

### Algorithm Comparison
```bash
./bin/cpu_scheduler
# Select option 13 to load sample processes
# Select option 9 to compare all algorithms
```

### Available Algorithms
| Command Line | Algorithm |
|--------------|-----------|
| `fcfs` | First Come First Serve |
| `sjf` | Shortest Job First (Non-preemptive) |
| `sjf-p` or `srtf` | Shortest Remaining Time First |
| `priority` | Priority (Non-preemptive) |
| `priority-p` | Priority (Preemptive) |
| `rr` | Round Robin |
| `mlq` | Multilevel Queue |
| `mlfq` | Multilevel Feedback Queue |

---

*Report Generated: December 2024*
*Advanced CPU Scheduling & Process Manager v1.0*
