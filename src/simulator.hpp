#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace os {

using Time = std::int64_t;
using Address = std::uint64_t;

struct Process {
    std::string id;
    Time arrival;
    Time burst;
    std::int64_t priority;
};

struct SchedulingInput {
    Time rrQuantum = 0;
    std::array<Time, 3> mlfqQuanta{};
    std::vector<Process> processes;
};

enum class Scheduler { RoundRobin, ShortestJobFirst, Priority, Mlfq };
inline constexpr std::array schedulers{Scheduler::RoundRobin, Scheduler::ShortestJobFirst,
                                      Scheduler::Priority, Scheduler::Mlfq};

struct Segment {
    Time start;
    Time end;
    std::optional<std::string> process;
    int queue = -1;

    bool operator==(const Segment&) const = default;
};

struct ProcessStats {
    Process process;
    Time firstStart;
    Time completion;

    Time turnaround() const { return completion - process.arrival; }
    Time waiting() const { return turnaround() - process.burst; }
    Time response() const { return firstStart - process.arrival; }
};

struct SchedulingResult {
    std::vector<Segment> timeline;
    std::vector<ProcessStats> processes;
    Time elapsed = 0;
    Time busy = 0;
    double averageWaiting = 0;
    double averageTurnaround = 0;
    double averageResponse = 0;
    double utilization = 0;
    double throughput = 0;
};

struct PagingInput {
    int addressBits = 0;
    Address pageSize = 0;
    std::vector<int> levelBits;
    std::size_t frameCount = 0;
    std::vector<Address> references;
};

enum class Policy { Fifo, Lru };
inline constexpr std::array policies{Policy::Fifo, Policy::Lru};

using Frames = std::vector<std::optional<Address>>;

struct PageReference {
    Address address;
    Address page;
    Address offset;
    std::vector<Address> indices;
    std::optional<std::size_t> missingLevel;
    std::size_t frame;
    bool hit;
    std::optional<Address> victim;
    Frames frames;
};

struct PagingResult {
    int offsetBits = 0;
    int pageBits = 0;
    std::vector<PageReference> trace;
    std::size_t hits = 0;
    std::size_t occupied = 0;
    std::size_t frameCount = 0;

    std::size_t faults() const { return trace.size() - hits; }
    std::size_t empty() const { return frameCount - occupied; }
    double faultRate() const { return 100.0 * faults() / trace.size(); }
    double utilization() const { return 100.0 * occupied / frameCount; }
};

struct Resource {
    std::string id;
    std::optional<std::string> owner;
};

using Relation = std::pair<std::string, std::string>;

struct DeadlockInput {
    std::vector<std::string> processes;
    std::vector<Resource> resources;
    std::vector<Relation> requests;
};

struct DeadlockResult {
    std::vector<Relation> edges;
    std::vector<std::string> deadlocked;
    std::vector<std::string> blocked;
    std::vector<std::string> canFinish;
    std::vector<std::vector<std::string>> witnesses;
};

const char* name(Scheduler algorithm);
const char* name(Policy policy);

SchedulingInput readScheduling(const std::filesystem::path& file);
PagingInput readPaging(const std::filesystem::path& file);
DeadlockInput readDeadlock(const std::filesystem::path& file);

SchedulingResult simulateScheduling(const SchedulingInput& input, Scheduler algorithm);
PagingResult simulatePaging(const PagingInput& input, Policy policy);
DeadlockResult detectDeadlock(const DeadlockInput& input);

void printScheduling(std::ostream& out, const SchedulingInput& input, Scheduler algorithm,
                     const SchedulingResult& result);
void printComparison(std::ostream& out,
                     const std::vector<std::pair<Scheduler, SchedulingResult>>& runs);
void printPaging(std::ostream& out, Policy policy, const PagingResult& result);
void printComparison(std::ostream& out, const std::vector<std::pair<Policy, PagingResult>>& runs);
void printDeadlock(std::ostream& out, const DeadlockInput& input, const DeadlockResult& result);

}  // namespace os
