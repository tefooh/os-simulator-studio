#include "simulator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <stdexcept>
#include <string_view>

namespace {

using namespace os;

void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void near(double actual, double expected) {
    check(std::abs(actual - expected) < 1e-8, "numeric metric differs");
}

template <typename Operation>
void rejected(Operation run, std::string_view expected) {
    try {
        run();
    } catch (const std::invalid_argument& error) {
        check(std::string_view(error.what()).find(expected) != std::string_view::npos,
              "validation message differs");
        return;
    }
    throw std::runtime_error("invalid input was accepted");
}

SchedulingInput schedule(std::vector<Process> processes) {
    return {2, {2, 4, 8}, std::move(processes)};
}

std::vector<std::string> dispatches(const SchedulingResult& result) {
    std::vector<std::string> ids;
    for (const auto& segment : result.timeline) {
        ids.push_back(segment.process.value_or("Idle"));
    }
    return ids;
}

PagingInput pageInput() {
    return {16, 256, {4, 4}, 2, {256, 513, 257, 768, 512}};
}

void checkScheduleInvariants(const SchedulingInput& input, const SchedulingResult& output) {
    std::map<std::string, Time> ran;
    Time cursor = 0;
    Time total = 0;
    for (const auto& segment : output.timeline) {
        check(segment.start == cursor && segment.end > segment.start, "timeline gap or empty segment");
        cursor = segment.end;
        if (segment.process) {
            const auto job = std::find_if(input.processes.begin(), input.processes.end(),
                                          [&](const auto& p) { return p.id == *segment.process; });
            check(job != input.processes.end() && segment.start >= job->arrival,
                  "unknown process or execution before arrival");
            ran[job->id] += segment.end - segment.start;
            total += segment.end - segment.start;
        }
    }
    check(cursor == output.elapsed && total == output.busy, "elapsed or busy mismatch");
    for (const auto& job : input.processes) {
        check(ran[job.id] == job.burst, "executed time differs from burst");
    }
}

void verifyAllFourVertexGraphs() {
    constexpr int n = 4;
    for (unsigned mask = 0; mask < (1u << (n * (n - 1))); ++mask) {
        DeadlockInput input{{"P1", "P2", "P3", "P4"},
                            {{"R1", "P1"}, {"R2", "P2"}, {"R3", "P3"}, {"R4", "P4"}}, {}};
        std::array<std::array<bool, n>, n> reaches{};
        unsigned bit = 0;
        for (int from = 0; from < n; ++from) {
            for (int to = 0; to < n; ++to) {
                if (from != to && (mask & (1u << bit++)) != 0) {
                    reaches[from][to] = true;
                    input.requests.emplace_back(input.processes[from], input.resources[to].id);
                }
            }
        }
        // Independent oracle: compute paths of positive length by transitive closure.
        for (int through = 0; through < n; ++through) {
            for (int from = 0; from < n; ++from) {
                for (int to = 0; to < n; ++to) {
                    reaches[from][to] |= reaches[from][through] && reaches[through][to];
                }
            }
        }
        const auto result = detectDeadlock(input);
        std::vector<std::string> cycle, blocked, finish;
        for (int from = 0; from < n; ++from) {
            bool blockedByCycle = false;
            for (int to = 0; to < n; ++to) {
                blockedByCycle |= reaches[from][to] && reaches[to][to];
            }
            auto& expected = reaches[from][from] ? cycle : blockedByCycle ? blocked : finish;
            expected.push_back(input.processes[from]);
        }
        check(result.deadlocked == cycle && result.blocked == blocked && result.canFinish == finish,
              "cycle classification differs from transitive closure");
        for (const auto& witness : result.witnesses) {
            check(witness.size() >= 3 && witness.front() == witness.back(), "witness is not a cycle");
            for (std::size_t i = 1; i < witness.size(); ++i) {
                const Relation edge{witness[i - 1], witness[i]};
                check(std::find(result.edges.begin(), result.edges.end(), edge) != result.edges.end(),
                      "witness edge does not exist");
            }
        }
    }
}

}  // namespace

int main() {
    using std::vector;
    using std::string;
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"S1 RR single job", [] {
            const auto r = simulateScheduling(schedule({{"P1", 0, 5, 2}}), Scheduler::RoundRobin);
            check(r.timeline == vector<Segment>{{0, 2, "P1"}, {2, 4, "P1"}, {4, 5, "P1"}},
                  "wrong RR segments");
            const auto& p = r.processes.at(0);
            check(p.completion == 5 && p.turnaround() == 5 && p.waiting() == 0 && p.response() == 0,
                  "wrong RR metrics");
        }},
        {"S2 non-preemptive SJF", [] {
            const auto r = simulateScheduling(schedule({{"P1", 0, 4, 1}, {"P2", 1, 2, 1}}),
                                              Scheduler::ShortestJobFirst);
            check(dispatches(r) == vector<string>{"P1", "P2"}, "wrong SJF order");
            check(r.processes[0].completion == 4 && r.processes[1].completion == 6, "wrong CT");
            near(r.averageTurnaround, 4.5);
            near(r.averageWaiting, 1.5);
        }},
        {"S3 smaller priority goes first", [] {
            const auto r = simulateScheduling(schedule({{"P1", 0, 3, 2}, {"P2", 0, 1, 1}}),
                                              Scheduler::Priority);
            check(dispatches(r) == vector<string>{"P2", "P1"}, "wrong priority order");
            check(r.processes[0].completion == 4 && r.processes[1].completion == 1, "wrong CT");
        }},
        {"S4 empty process list", [] {
            rejected([] { simulateScheduling(schedule({}), Scheduler::RoundRobin); }, "empty");
        }},
        {"S5 RR boundary arrivals before requeue", [] {
            const auto r = simulateScheduling(schedule({{"P3", 2, 1, 0}, {"P1", 0, 4, 0},
                                                         {"P2", 2, 1, 0}}), Scheduler::RoundRobin);
            check(dispatches(r) == vector<string>{"P1", "P2", "P3", "P1"}, "boundary order");
        }},
        {"S6 equal scores use arrival then ID", [] {
            const auto input = schedule({{"P4", 2, 1, 5}, {"P3", 1, 1, 5}, {"P2", 1, 1, 5},
                                         {"P1", 0, 4, 9}});
            for (const auto algorithm : {Scheduler::ShortestJobFirst, Scheduler::Priority}) {
                check(dispatches(simulateScheduling(input, algorithm)) ==
                          vector<string>{"P1", "P2", "P3", "P4"}, "tie ordering");
            }
        }},
        {"S7 MLFQ interruption preserves unused quantum", [] {
            const auto input = schedule({{"A", 0, 9, 0}, {"B", 3, 1, 0}});
            const auto r = simulateScheduling(input, Scheduler::Mlfq);
            check(r.timeline == vector<Segment>{{0, 2, "A", 0}, {2, 3, "A", 1}, {3, 4, "B", 0},
                                                {4, 7, "A", 1}, {7, 10, "A", 2}},
                  "wrong MLFQ queue transitions");
        }},
        {"S8 MLFQ cycles at the lowest queue", [] {
            const auto r = simulateScheduling(schedule({{"A", 0, 17, 0}}), Scheduler::Mlfq);
            check(r.timeline == vector<Segment>{{0, 2, "A", 0}, {2, 6, "A", 1}, {6, 14, "A", 2},
                                                {14, 17, "A", 2}}, "wrong lowest queue behavior");
        }},
        {"S9 idle gaps and denominator", [] {
            const auto input = schedule({{"A", 2, 2, 0}, {"B", 6, 1, 0}});
            for (const auto algorithm : schedulers) {
                const auto r = simulateScheduling(input, algorithm);
                check(dispatches(r) == vector<string>{"Idle", "A", "Idle", "B"}, "missing idle");
                near(r.utilization, 300.0 / 7);
                near(r.throughput, 2.0 / 7);
                checkScheduleInvariants(input, r);
            }
        }},
        {"S10 invalid job fields", [] {
            const auto run = [](std::vector<Process> processes) {
                return simulateScheduling(schedule(std::move(processes)), Scheduler::RoundRobin);
            };
            rejected([&] { run({{"A", 0, 1, 0}, {"A", 2, 1, 0}}); }, "duplicate");
            rejected([&] { run({{"A", -1, 1, 0}}); }, "arrival");
            rejected([&] { run({{"A", 0, 0, 0}}); }, "burst");
        }},
        {"S11 invalid queue quanta", [] {
            auto input = schedule({{"A", 0, 1, 0}});
            input.rrQuantum = 0;
            rejected([&] { simulateScheduling(input, Scheduler::RoundRobin); }, "quanta");
            input.rrQuantum = 2;
            input.mlfqQuanta[1] = -1;
            rejected([&] { simulateScheduling(input, Scheduler::Mlfq); }, "quanta");
        }},
        {"S12 time overflow rejected", [] {
            const auto input = schedule({{"A", std::numeric_limits<Time>::max(), 1, 0}});
            rejected([&] { simulateScheduling(input, Scheduler::ShortestJobFirst); }, "timeline");
        }},
        {"S13 workload invariants across algorithms", [] {
            for (const std::string name : {"batch", "staggered", "gaps"}) {
                const auto input = readScheduling("inputs/sched_" + name + ".txt");
                for (const auto algorithm : schedulers) {
                    checkScheduleInvariants(input, simulateScheduling(input, algorithm));
                }
            }
        }},
        {"S14 MLFQ arrival on Q1 expiry", [] {
            const auto input = schedule({{"A", 0, 9, 0}, {"B", 6, 1, 0}});
            const auto r = simulateScheduling(input, Scheduler::Mlfq);
            check(r.timeline == vector<Segment>{{0, 2, "A", 0}, {2, 6, "A", 1},
                                                {6, 7, "B", 0}, {7, 10, "A", 2}},
                  "wrong simultaneous expiry and arrival order");
        }},
        {"V1 FIFO three faults (brief lists four)", [] {
            const auto r = simulatePaging(pageInput(), Policy::Fifo);
            check(r.faults() == 3 && r.hits == 2, "wrong FIFO faults");
            check(r.trace[3].victim == 1 && r.trace[4].hit && !r.trace[4].victim, "wrong FIFO victims");
            check(r.trace[4].frames == Frames{3, 2}, "wrong FIFO frames");
        }},
        {"V2 LRU four faults with different victims", [] {
            const auto r = simulatePaging(pageInput(), Policy::Lru);
            check(r.faults() == 4 && r.hits == 1, "wrong LRU faults");
            check(r.trace[3].victim == 2 && r.trace[4].victim == 1, "wrong LRU victims");
            check(r.trace[4].frames == Frames{2, 3}, "wrong LRU frames");
        }},
        {"V3 address 513 is page 2 offset 1", [] {
            const auto r = simulatePaging(pageInput(), Policy::Lru);
            check(r.trace[1].page == 2 && r.trace[1].offset == 1, "wrong decomposition");
        }},
        {"V4 valid two-level indexing and sparse walks", [] {
            auto input = pageInput();
            input.references = {0xAB34, 0xABFF, 0xAC00, 0xBC00, 0xAB34};
            const auto r = simulatePaging(input, Policy::Fifo);
            check(r.offsetBits == 8 && r.pageBits == 8, "address width split");
            check(r.trace[0].indices == vector<Address>{10, 11}, "wrong levels");
            check(r.trace[0].missingLevel == 1 && !r.trace[1].missingLevel
                      && r.trace[2].missingLevel == 2 && r.trace[3].missingLevel == 1,
                  "wrong missing level");
            check(!r.trace[4].hit && !r.trace[4].missingLevel, "evicted leaf should remain mapped");
        }},
        {"V5 wrong sum of index bits", [] {
            auto input = pageInput();
            input.levelBits = {3, 4};
            rejected([&] { simulatePaging(input, Policy::Fifo); }, "total 7, expected 8");
        }},
        {"V6 lowest free frame and partially full memory", [] {
            auto input = pageInput();
            input.frameCount = 4;
            input.references = {0, 1, 256};
            const auto r = simulatePaging(input, Policy::Fifo);
            check(r.trace[0].frame == 0 && r.trace[2].frame == 1 && !r.trace[2].victim,
                  "free-frame assignment");
            check(r.occupied == 2 && r.empty() == 2, "frame count metrics");
            near(r.utilization(), 50);
            near(r.faultRate(), 200.0 / 3);
        }},
        {"V7 boundaries of a 16-bit address space", [] {
            auto input = pageInput();
            input.references = {65535};
            const auto r = simulatePaging(input, Policy::Fifo);
            check(r.trace[0].page == 255 && r.trace[0].offset == 255, "last address decoded incorrectly");
            input.references = {65536};
            rejected([&] { simulatePaging(input, Policy::Fifo); }, "outside");
        }},
        {"V8 invalid paging values", [] {
            auto input = pageInput();
            input.pageSize = 250;
            rejected([&] { simulatePaging(input, Policy::Fifo); }, "power of two");
            input = pageInput();
            input.frameCount = 0;
            rejected([&] { simulatePaging(input, Policy::Lru); }, "positive");
            input = pageInput();
            input.references.clear();
            rejected([&] { simulatePaging(input, Policy::Lru); }, "positive");
        }},
        {"V9 single-page and full 64-bit configurations", [] {
            auto r = simulatePaging({8, 256, {0}, 1, {0, 255}}, Policy::Lru);
            check(r.pageBits == 0 && r.hits == 1 && r.trace[1].offset == 255, "single-page mapping");
            const auto largest = std::numeric_limits<Address>::max();
            r = simulatePaging({64, 1, {64}, 1, {largest}}, Policy::Fifo);
            check(r.trace[0].indices == vector<Address>{largest}, "64-bit index mask");
        }},
        {"V10 FIFO capacity anomaly and LRU comparison", [] {
            auto input = readPaging("inputs/paging_scan.txt");
            check(simulatePaging(input, Policy::Fifo).faults() == 9, "FIFO 3-frame count");
            check(simulatePaging(input, Policy::Lru).faults() == 10, "LRU 3-frame count");
            input.frameCount = 4;
            check(simulatePaging(input, Policy::Fifo).faults() == 10, "FIFO 4-frame count");
            check(simulatePaging(input, Policy::Lru).faults() == 8, "LRU 4-frame count");
        }},
        {"D1 two-process cycle", [] {
            const auto r = detectDeadlock(readDeadlock("inputs/deadlock_pair.txt"));
            check(r.edges == vector<Relation>{{"P1", "P2"}, {"P2", "P1"}}, "wrong edges");
            check(r.deadlocked == vector<string>{"P1", "P2"}
                      && r.witnesses == vector<vector<string>>{{"P1", "P2", "P1"}}, "wrong cycle");
        }},
        {"D2 free-resource request creates no edge", [] {
            const auto r = detectDeadlock(readDeadlock("inputs/deadlock_free.txt"));
            check(r.edges.empty() && r.deadlocked.empty() && r.canFinish == vector<string>{"P1"},
                  "free resource must not cause deadlock");
        }},
        {"D3 three-process cycle", [] {
            const auto r = detectDeadlock(readDeadlock("inputs/deadlock_long.txt"));
            check(r.deadlocked == vector<string>{"P1", "P2", "P3"} &&
                      r.witnesses == vector<vector<string>>{{"P1", "P2", "P3", "P1"}}, "wrong cycle");
        }},
        {"D4 cycle, downstream waiter and unrelated process", [] {
            const auto r = detectDeadlock(readDeadlock("inputs/deadlock_tail.txt"));
            check(r.deadlocked == vector<string>{"P1", "P2"} && r.blocked == vector<string>{"P3"}
                      && r.canFinish == vector<string>{"P4"}, "wrong process classification");
        }},
        {"D5 acyclic wait chain", [] {
            const DeadlockInput input{{"A", "B", "C"}, {{"R1", "B"}, {"R2", "C"}},
                                      {{"A", "R1"}, {"B", "R2"}}};
            const auto r = detectDeadlock(input);
            check(r.edges.size() == 2 && r.canFinish == vector<string>{"A", "B", "C"},
                  "an acyclic wait chain should finish");
        }},
        {"D6 inconsistent allocations or requests", [] {
            rejected([] { detectDeadlock(readDeadlock("inputs/invalid/deadlock_double_owner.txt")); },
                     "duplicate resource allocation");
            rejected([] { detectDeadlock({{"A"}, {{"R", "X"}}, {}}); }, "unknown owner");
            rejected([] { detectDeadlock({{"A"}, {}, {{"A", "R"}}}); }, "unknown process or resource");
            rejected([] { detectDeadlock({{"A"}, {{"R", "A"}}, {{"A", "R"}}}); }, "own resource");
            rejected([] { detectDeadlock({{"A", "A"}, {}, {}}); }, "duplicate process");
            rejected([] { detectDeadlock({{"A"}, {{"R", std::nullopt}}, {{"A", "R"}, {"A", "R"}}}); },
                     "duplicate request");
        }},
        {"D7 two disjoint cycles and transitive waiter", [] {
            const DeadlockInput input{{"A", "B", "C", "D", "E", "F"},
                                      {{"RA", "A"}, {"RB", "B"}, {"RC", "C"}, {"RD", "D"}, {"RE", "E"}},
                                      {{"A", "RB"}, {"B", "RA"}, {"C", "RD"}, {"D", "RC"},
                                       {"E", "RC"}, {"F", "RE"}}};
            const auto r = detectDeadlock(input);
            check(r.deadlocked == vector<string>{"A", "B", "C", "D"}
                      && r.blocked == vector<string>{"E", "F"} && r.witnesses.size() == 2,
                  "wrong disjoint cycle or transitive waiter classification");
        }},
        {"D8 all 4096 four-vertex directed graphs", verifyAllFourVertexGraphs}
    };

    std::size_t fails = 0;
    for (const auto& [label, run] : tests) {
        try {
            run();
            std::cout << "PASS " << label << '\n';
        } catch (const std::exception& error) {
            ++fails;
            std::cout << "FAIL " << label << " (" << error.what() << ")\n";
        }
    }
    std::cout << tests.size() - fails << '/' << tests.size() << " algorithm checks passed.\n";
    return fails == 0 ? 0 : 1;
}
