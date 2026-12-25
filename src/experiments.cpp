#include "simulator.hpp"

#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {

using std::filesystem::path;

std::ofstream create(const path& file) {
    std::ofstream output(file);
    if (!output) {
        throw std::runtime_error("cannot write " + file.string());
    }
    output.exceptions(std::ios::failbit | std::ios::badbit);
    return output;
}

void cpuExperiments(const path& inputs, const path& results) {
    auto csv = create(results / "scheduling.csv");
    csv << "workload,algorithm,rr_quantum,avg_wt,avg_tat,avg_rt,busy,elapsed,cpu_pct,throughput\n"
        << std::fixed << std::setprecision(4);
    for (const std::string workload : {"batch", "staggered", "gaps"}) {
        const std::string stem = "sched_" + workload;
        auto input = os::readScheduling(inputs / (stem + ".txt"));
        auto trace = create(results / (stem + "_trace.txt"));
        std::vector<std::pair<os::Scheduler, os::SchedulingResult>> runs;
        const auto run = [&](os::Scheduler scheduler) {
            auto result = os::simulateScheduling(input, scheduler);
            csv << workload << ',' << os::name(scheduler) << ',';
            if (scheduler == os::Scheduler::RoundRobin) {
                csv << input.rrQuantum;
            }
            csv << ',' << result.averageWaiting << ',' << result.averageTurnaround
                << ',' << result.averageResponse << ',' << result.busy << ',' << result.elapsed
                << ',' << result.utilization << ',' << result.throughput << '\n';
            os::printScheduling(trace, input, scheduler, result);
            return result;
        };
        for (const auto scheduler : os::schedulers) {
            runs.emplace_back(scheduler, run(scheduler));
        }
        os::printComparison(trace, runs);
        if (workload == "staggered") {
            for (const os::Time quantum : {1, 4}) {
                input.rrQuantum = quantum;
                auto result = run(os::Scheduler::RoundRobin);
                os::printComparison(trace, {{os::Scheduler::RoundRobin, std::move(result)}});
            }
        }
        trace.close();
    }
    csv.close();
}

void pagingExperiments(const path& inputs, const path& results) {
    auto csv = create(results / "paging.csv");
    csv << "sequence,frames,levels,policy,refs,hits,faults,fault_pct,occupied,empty,frame_use_pct\n"
        << std::fixed << std::setprecision(4);
    const auto run = [&](const os::PagingInput& input, const std::string& sequence, const path& file) {
        auto trace = create(file);
        std::vector<std::pair<os::Policy, os::PagingResult>> runs;
        for (const auto policy : os::policies) {
            auto result = os::simulatePaging(input, policy);
            csv << sequence << ',' << input.frameCount << ',' << input.levelBits.size() << ','
                << os::name(policy) << ',' << result.trace.size() << ',' << result.hits << ','
                << result.faults() << ',' << result.faultRate() << ',' << result.occupied << ','
                << result.empty() << ',' << result.utilization() << '\n';
            os::printPaging(trace, policy, result);
            runs.emplace_back(policy, std::move(result));
        }
        os::printComparison(trace, runs);
        trace.close();
    };
    for (const std::string sequence : {"locality", "scan"}) {
        const std::string stem = "paging_" + sequence;
        auto input = os::readPaging(inputs / (stem + ".txt"));
        for (const std::size_t frames : {3, 4}) {
            input.frameCount = frames;
            run(input, sequence, results / (stem + "_" + std::to_string(frames) + "f_trace.txt"));
        }
        if (sequence == "locality") {
            input.frameCount = 3;
            input.levelBits = {8};
            run(input, sequence, results / (stem + "_3f_1level_trace.txt"));
        }
    }
    csv.close();
}

void deadlockExperiments(const path& inputs, const path& results) {
    auto output = create(results / "deadlock_cases.txt");
    for (const std::string scenario : {"free", "pair", "long", "tail"}) {
        const auto input = os::readDeadlock(inputs / ("deadlock_" + scenario + ".txt"));
        output << "=== " << scenario << " ===\n";
        os::printDeadlock(output, input, os::detectDeadlock(input));
        output << '\n';
    }
    output.close();
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: os_experiments <input-directory> <output-directory>\n";
        return 2;
    }
    try {
        std::filesystem::create_directories(argv[2]);
        cpuExperiments(argv[1], argv[2]);
        pagingExperiments(argv[1], argv[2]);
        deadlockExperiments(argv[1], argv[2]);
        std::cout << "Wrote experiment tables and traces to " << argv[2] << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Experiment error: " << error.what() << '\n';
        return 1;
    }
}
