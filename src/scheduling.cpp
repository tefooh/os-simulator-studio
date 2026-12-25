#include "simulator.hpp"

#include <algorithm>
#include <deque>
#include <limits>
#include <set>
#include <stdexcept>
#include <tuple>

namespace os {
namespace {

void validate(const SchedulingInput& input) {
    if (input.processes.empty()) {
        throw std::invalid_argument("process list is empty");
    }
    if (input.rrQuantum <= 0 ||
        std::any_of(input.mlfqQuanta.begin(), input.mlfqQuanta.end(),
                    [](Time quantum) { return quantum <= 0; })) {
        throw std::invalid_argument("RR and all three MLFQ quanta must be positive");
    }
    std::set<std::string> ids;
    Time burstSum = 0;
    for (const auto& process : input.processes) {
        if (process.id.empty() || !ids.insert(process.id).second) {
            throw std::invalid_argument("empty or duplicate process ID: " + process.id);
        }
        if (process.arrival < 0 || process.burst <= 0) {
            throw std::invalid_argument(process.id + ": arrival must be nonnegative and burst positive");
        }
        if (process.burst > std::numeric_limits<Time>::max() - burstSum) {
            throw std::invalid_argument("total burst time exceeds the supported time range");
        }
        burstSum += process.burst;
    }
}

struct Job {
    ProcessStats stats;
    Time remaining;
    Time budget = 0;
};

}  // namespace

const char* name(Scheduler algorithm) {
    switch (algorithm) {
        case Scheduler::RoundRobin: return "RR";
        case Scheduler::ShortestJobFirst: return "SJF";
        case Scheduler::Priority: return "Priority";
        case Scheduler::Mlfq: return "MLFQ";
    }
    throw std::invalid_argument("unknown scheduling algorithm");
}

SchedulingResult simulateScheduling(const SchedulingInput& input, Scheduler algorithm) {
    validate(input);
    const bool mlfq = algorithm == Scheduler::Mlfq;
    const bool rr = algorithm == Scheduler::RoundRobin;
    const bool sliced = mlfq || rr;
    std::vector<Job> jobs;
    for (const auto& process : input.processes) {
        jobs.push_back({{process, -1, -1}, process.burst});
    }
    std::sort(jobs.begin(), jobs.end(), [](const Job& a, const Job& b) {
        return std::tie(a.stats.process.arrival, a.stats.process.id) <
               std::tie(b.stats.process.arrival, b.stats.process.id);
    });

    std::array<std::deque<std::size_t>, 3> ready;
    std::size_t next = 0;
    std::size_t finished = 0;
    Time now = 0;
    SchedulingResult result;
    const auto admitArrivals = [&] {
        while (next < jobs.size() && jobs[next].stats.process.arrival <= now) {
            ready[0].push_back(next++);
        }
    };

    while (finished < jobs.size()) {
        admitArrivals();
        auto queue = std::find_if(ready.begin(), ready.end(),
                                  [](const auto& candidates) { return !candidates.empty(); });
        if (queue == ready.end()) {
            const Time nextArrival = jobs.at(next).stats.process.arrival;
            result.timeline.push_back({now, nextArrival, std::nullopt});
            now = nextArrival;
            continue;
        }

        const auto level = static_cast<int>(queue - ready.begin());
        auto chosen = queue->begin();
        if (!sliced) {
            const auto score = [&](std::size_t index) {
                const auto& p = jobs[index].stats.process;
                const Time key = algorithm == Scheduler::ShortestJobFirst ? p.burst : p.priority;
                return std::tuple<Time, Time, const std::string&>{key, p.arrival, p.id};
            };
            chosen = std::min_element(queue->begin(), queue->end(), [&](auto a, auto b) {
                return score(a) < score(b);
            });
        }
        const std::size_t index = *chosen;
        queue->erase(chosen);
        Job& job = jobs[index];

        Time duration = job.remaining;
        if (rr) {
            duration = std::min(duration, input.rrQuantum);
        }
        if (mlfq) {
            if (job.budget == 0) {
                job.budget = input.mlfqQuanta[level];
            }
            duration = std::min(duration, job.budget);
            if (level > 0 && next < jobs.size()) {
                duration = std::min(duration, jobs[next].stats.process.arrival - now);
            }
            job.budget -= duration;
        }
        if (duration > std::numeric_limits<Time>::max() - now) {
            throw std::invalid_argument("timeline exceeds the supported time range");
        }
        if (job.stats.firstStart < 0) {
            job.stats.firstStart = now;
        }
        result.timeline.push_back({now, now + duration, job.stats.process.id, mlfq ? level : -1});
        now += duration;
        result.busy += duration;
        job.remaining -= duration;

        admitArrivals();
        if (job.remaining == 0) {
            job.stats.completion = now;
            ++finished;
        } else if (rr) {
            ready[0].push_back(index);
        } else if (job.budget == 0) {
            ready[std::min(level + 1, 2)].push_back(index);
        } else {
            // A new Q0 arrival interrupted this slice. Preserve its position and unused budget.
            queue->push_front(index);
        }
    }

    result.elapsed = now;
    long double waiting = 0;
    long double turnaround = 0;
    long double response = 0;
    for (const auto& job : jobs) {
        result.processes.push_back(job.stats);
        waiting += job.stats.waiting();
        turnaround += job.stats.turnaround();
        response += job.stats.response();
    }
    result.averageWaiting = static_cast<double>(waiting / jobs.size());
    result.averageTurnaround = static_cast<double>(turnaround / jobs.size());
    result.averageResponse = static_cast<double>(response / jobs.size());
    result.utilization = 100.0 * result.busy / result.elapsed;
    result.throughput = static_cast<double>(jobs.size()) / result.elapsed;
    return result;
}

}  // namespace os
