# Simulator model and workloads

The CLI reads whitespace-delimited records from text files. Use `#` for comments and blank lines for spacing. Invalid records are reported with the file and line number.

## CPU scheduling

```text
rr_quantum 2
mlfq_quanta 2 4 8
process P1 0 10 2
process P2 1 3 3
```

Each `process` record gives the ID, arrival, burst, and priority. Arrival times are nonnegative. Burst lengths and quanta are positive.

- **Round Robin** runs up to one quantum. Jobs arriving at the slice boundary enter ahead of the requeued job.
- **SJF and priority** run the selected job to completion. Lower priority numbers run first. Equal scores break by arrival time, then process ID.
- **MLFQ** starts jobs in the highest queue and demotes jobs that use their budget. A new arrival interrupts a lower-queue job, which keeps its remaining budget and position. Jobs round-robin in the lowest queue.

Timelines use half-open intervals and include idle time. Turnaround is completion minus arrival. Waiting is turnaround minus burst. Response is first start minus arrival. Utilization is busy time divided by elapsed time. Throughput is jobs per elapsed unit. The model uses one CPU and one burst per job, with zero context-switch cost. It omits I/O and priority aging.

Try `sched_batch.txt` for simultaneous arrivals, `sched_staggered.txt` for arrivals across the timeline, and `sched_gaps.txt` for idle gaps.

## Virtual memory

```text
address_bits 16
page_size 256
level_bits 4 4
frames 2
refs 0x100 513 257 768 512
```

Page size is a power of two. Level widths add up to the address width minus offset bits. References can be decimal or `0x` hexadecimal. Each trace entry records the page-table walk, page, offset, frame, hit or fault, and evicted page if any. Frame numbering starts at zero.

FIFO chooses by load order. LRU chooses by time of last access. Page-table paths are allocated on demand. The model counts conceptual page-table levels and keeps data access separate. It omits TLBs, dirty pages, and disk latency.

Try `paging_demo.txt` for a trace whose policies first pick different victims at reference 4. Compare `paging_locality.txt` and `paging_scan.txt` for longer sequences.

## Deadlock detection

```text
process P1
process P2
resource R1 P1
resource R2 P2
request P1 R2
request P2 R1
```

A `resource` record gives one owner. Use `-` when the resource is free. Requests for owned resources create edges from the waiter to the owner. Strongly connected components identify cycle members. A reverse traversal marks additional processes that can reach a cycle.

Try `deadlock_free.txt` for a free resource, `deadlock_pair.txt` and `deadlock_long.txt` for cycles, and `deadlock_tail.txt` for a waiter blocked behind a cycle.

## Data flow

The [C++ engine](../src) parses workloads and produces the reference text and CSV output. The [Node service](../dashboard/server.mjs) runs the CLI for bundled presets and returns the config and simulator output. The [dashboard](../dashboard/public) turns Round Robin’s output into a timeline and shows the native trace for paging and deadlock. The [desktop](../webos-shell) opens the dashboard in a managed window.

Scheduling retains every timeline slice. Paging records the frame array at each reference, so trace memory grows with the product of references and frames. The included workloads are sized for interactive teaching.
