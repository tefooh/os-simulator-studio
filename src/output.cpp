#include "simulator.hpp"

#include <iomanip>
#include <ostream>

namespace os {
namespace {

template <typename T>
void printList(std::ostream& out, const std::vector<T>& values, const char* separator) {
    if (values.empty()) {
        out << "(none)";
    }
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            out << separator;
        }
        out << values[i];
    }
}

}  // namespace

void printScheduling(std::ostream& out, const SchedulingInput& input, Scheduler algorithm,
                     const SchedulingResult& result) {
    out << '\n' << name(algorithm);
    if (algorithm == Scheduler::RoundRobin) {
        out << " (quantum " << input.rrQuantum << ')';
    }
    if (algorithm == Scheduler::Mlfq) {
        out << " (Q0/Q1/Q2 quanta " << input.mlfqQuanta[0] << '/'
            << input.mlfqQuanta[1] << '/' << input.mlfqQuanta[2] << ')';
    }
    out << "\nTimeline\n";
    for (const auto& segment : result.timeline) {
        out << "  [" << segment.start << ',' << segment.end << ") "
            << segment.process.value_or("Idle");
        if (segment.process == "Idle") {
            out << " (process ID)";
        }
        if (segment.queue >= 0) {
            out << " (Q" << segment.queue << ')';
        }
        out << '\n';
    }
    out << "Process\tArrival\tBurst\tPriority\tStart\tCT\tWT\tTAT\tRT\n";
    for (const auto& row : result.processes) {
        const auto& p = row.process;
        out << p.id << '\t' << p.arrival << '\t' << p.burst << '\t' << p.priority << "\t\t"
            << row.firstStart << '\t' << row.completion << '\t' << row.waiting() << '\t'
            << row.turnaround() << '\t' << row.response() << '\n';
    }
}

void printComparison(std::ostream& out,
                     const std::vector<std::pair<Scheduler, SchedulingResult>>& runs) {
    out << "\nScheduling comparison (simulation interval [0, elapsed))\n"
           "Algorithm\tAvg WT\tAvg TAT\tAvg RT\tBusy\tElapsed\tCPU %\tThroughput (jobs/unit)\n";
    for (const auto& [algorithm, result] : runs) {
        out << name(algorithm) << "\t\t" << std::fixed << std::setprecision(2)
            << result.averageWaiting << '\t' << result.averageTurnaround << '\t'
            << result.averageResponse << '\t' << result.busy << '\t' << result.elapsed << '\t'
            << result.utilization << '\t' << std::setprecision(4) << result.throughput << '\n';
    }
}

void printPaging(std::ostream& out, Policy policy, const PagingResult& result) {
    out << '\n' << name(policy) << " | offset bits " << result.offsetBits
        << ", page number bits " << result.pageBits
        << "\nFrames are numbered from 0. A dash marks an empty frame.\n"
           "The walk counts conceptual page-table levels only. The final data read is separate.\n";
    for (std::size_t step = 0; step < result.trace.size(); ++step) {
        const auto& row = result.trace[step];
        out << "  " << step + 1 << ". address=" << row.address << " page=" << row.page
            << " offset=" << row.offset << " walk=";
        for (std::size_t level = 0; level < row.indices.size(); ++level) {
            out << (level == 0 ? "" : " -> ") << 'L' << level + 1 << '[' << row.indices[level] << ']';
        }
        out << " (" << row.indices.size() << " levels";
        if (row.missingLevel) {
            out << ", created path from L" << *row.missingLevel;
        }
        out << ") | " << (row.hit ? "HIT" : "FAULT") << " frame=" << row.frame << " victim=";
        if (row.victim) {
            out << *row.victim;
        } else {
            out << '-';
        }
        out << " frames=[";
        for (std::size_t frame = 0; frame < row.frames.size(); ++frame) {
            out << (frame == 0 ? "" : ", ");
            if (row.frames[frame]) {
                out << *row.frames[frame];
            } else {
                out << '-';
            }
        }
        out << "]\n";
    }
}

void printComparison(std::ostream& out, const std::vector<std::pair<Policy, PagingResult>>& runs) {
    out << "\nPaging comparison\n"
           "Policy\tRefs\tHits\tFaults\tFault %\tOccupied\tEmpty\tFrame use %\n";
    for (const auto& [policy, result] : runs) {
        out << name(policy) << '\t' << result.trace.size() << '\t' << result.hits << '\t'
            << result.faults() << '\t' << std::fixed << std::setprecision(2) << result.faultRate()
            << '\t' << result.occupied << "\t\t" << result.empty() << '\t'
            << result.utilization() << '\n';
    }
}

void printDeadlock(std::ostream& out, const DeadlockInput& input, const DeadlockResult& result) {
    out << "Allocations (resource / owner)\n";
    for (const auto& resource : input.resources) {
        out << "  " << resource.id << " / " << resource.owner.value_or("free") << '\n';
    }
    if (input.resources.empty()) {
        out << "  (none)\n";
    }
    out << "\nOutstanding requests (process / resource)\n";
    for (const auto& [process, resource] : input.requests) {
        out << "  " << process << " / " << resource << '\n';
    }
    if (input.requests.empty()) {
        out << "  (none)\n";
    }
    out << "\nWait-for graph (requester -> holder)\n";
    for (const auto& [from, to] : result.edges) {
        out << "  " << from << " -> " << to << '\n';
    }
    if (result.edges.empty()) {
        out << "  (none)\n";
    }
    out << '\n' << (result.deadlocked.empty() ? "No deadlock detected." : "Deadlock detected.")
        << "\nCycle members: ";
    printList(out, result.deadlocked, ", ");
    out << "\nBlocked behind a cycle: ";
    printList(out, result.blocked, ", ");
    out << "\nCan finish under this snapshot: ";
    printList(out, result.canFinish, ", ");
    out << '\n';
    for (const auto& witness : result.witnesses) {
        out << "Cycle witness: ";
        printList(out, witness, " -> ");
        out << '\n';
    }
}

}  // namespace os
