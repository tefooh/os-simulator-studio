#include "simulator.hpp"

#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: os_sim <schedule|paging|deadlock> <input-file>\n";
        return 2;
    }

    const std::string_view module = argv[1];
    try {
        if (module == "schedule") {
            const auto input = os::readScheduling(argv[2]);
            std::vector<std::pair<os::Scheduler, os::SchedulingResult>> runs;
            for (const auto algorithm : os::schedulers) {
                auto result = os::simulateScheduling(input, algorithm);
                os::printScheduling(std::cout, input, algorithm, result);
                runs.emplace_back(algorithm, std::move(result));
            }
            os::printComparison(std::cout, runs);
        } else if (module == "paging") {
            const auto input = os::readPaging(argv[2]);
            std::vector<std::pair<os::Policy, os::PagingResult>> runs;
            for (const auto policy : os::policies) {
                auto result = os::simulatePaging(input, policy);
                os::printPaging(std::cout, policy, result);
                runs.emplace_back(policy, std::move(result));
            }
            os::printComparison(std::cout, runs);
        } else if (module == "deadlock") {
            const auto input = os::readDeadlock(argv[2]);
            os::printDeadlock(std::cout, input, os::detectDeadlock(input));
        } else {
            std::cerr << "Error: unknown module '" << module << "'\n";
            return 2;
        }
    } catch (const std::exception& error) {
        std::cerr << "Error (" << argv[2] << "): " << error.what() << '\n';
        return 1;
    }
}
