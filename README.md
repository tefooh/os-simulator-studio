# OS Simulator Studio

[![CI](https://github.com/tefooh/os-simulator-studio/actions/workflows/ci.yml/badge.svg)](https://github.com/tefooh/os-simulator-studio/actions/workflows/ci.yml)

Run CPU scheduling, virtual memory, and deadlock experiments through a C++20 CLI or a browser-based desktop. The dashboard runs the same native simulator and displays the workload, trace, and results together.

![OS Simulator Studio desktop showing the Round Robin timelines for quanta 2 and 4](docs/screenshots/round-robin.png)

## Experiments

| Module | Algorithms and output |
| --- | --- |
| CPU scheduling | Round Robin, non-preemptive SJF, non-preemptive priority, and three-level MLFQ. Compare timelines, waiting and response times, turnaround, utilization, and throughput. |
| Virtual memory | Walk sparse, hierarchical page tables. Compare FIFO and LRU using page hits, faults, evictions, and frame contents for each reference. |
| Deadlock detection | Build a wait-for graph for single-instance resources. Report cycle witnesses, processes in cycles, processes blocked behind cycles, and processes that can finish. |

<details>
<summary>Virtual memory and deadlock screenshots</summary>

![Virtual memory preset showing the FIFO and LRU trace and page-table configuration](docs/screenshots/virtual-memory.png)

![Deadlock preset showing a cycle witness and the classification of each process](docs/screenshots/deadlock.png)

</details>

## Run locally

### Desktop on Windows

Install [Node.js 24](https://nodejs.org/) and put [Zig](https://ziglang.org/download/) or a C++20 `g++` on `PATH`. Double-click `dashboard/Launch Dashboard.cmd`. The first launch builds the simulator and desktop from source. Open the desktop at `http://127.0.0.1:4320/` or the standalone dashboard at `http://127.0.0.1:4319/`.

In **CPU Scheduling**, select **4 units**, then **Run simulator**. With the staggered workload, P1’s first slice grows from 2 to 4 units. The comparison shows both runs using the same input file.

### Command line

Install CMake 3.20+ and a C++20 toolchain. From the repository root, run the following commands.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure

./build/os_sim schedule inputs/sched_staggered.txt
./build/os_sim paging inputs/paging_demo.txt
./build/os_sim deadlock inputs/deadlock_tail.txt
./build/os_experiments inputs build/experiment-results
```

With a multi-config Windows generator such as Visual Studio, the executables are in `build/Release/` and end in `.exe`. The [dashboard guide](dashboard/README.md) covers manual startup with a CMake-built binary and the development workflow on Linux or macOS.

## Reproduce the results

- **Round Robin on staggered arrivals.** Increasing the quantum from 2 to 4 raised average response time from 2.0 to 4.0 units and average waiting time from 6.0 to 6.4. [Scheduling CSV](results/scheduling.csv)
- **Paging with three frames.** LRU had 6 faults versus FIFO’s 8 on the locality trace. FIFO had 9 faults versus LRU’s 10 on the scan trace. [Paging CSV](results/paging.csv)
- **Deadlock and blocked waiters.** In the tail workload, P1 and P2 form the cycle, P3 waits behind it, and P4 can finish. [Deadlock cases](results/deadlock_cases.txt)

See the [algorithm and workload guide](docs/simulator.md) for input formats, tie-breaking, and the simulation model. The C++ tests include a check against an independent reachability oracle for all 4,096 four-process directed graphs without self-edges.

## Repository layout

| Path | Contents |
| --- | --- |
| [`src/`](src) | C++20 engine, CLI, and experiment runner |
| [`inputs/`](inputs) | Reproducible workloads and malformed-input fixtures |
| [`results/`](results) | Reference CSVs and formatted traces |
| [`tests/`](tests) | Native algorithm and CLI checks |
| [`dashboard/`](dashboard) | Loopback HTTP service and standalone UI |
| [`webos-shell/`](webos-shell) | React desktop and window manager |

## Credits

Team 5 built the simulator and integrated it into the browser desktop for an Operating Systems course project. The desktop is adapted from [webOS by aod_jo](https://github.com/aodjo/webOS) under its [MIT license](webos-shell/LICENSE). Outfit and Parkinsans are distributed with their font licenses in [`dashboard/public/fonts/`](dashboard/public/fonts).
