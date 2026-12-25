#include "simulator.hpp"

#include <charconv>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace os {
namespace {

struct Record {
    std::string location;
    std::vector<std::string> words;

    [[noreturn]] void fail(const std::string& message) const {
        throw std::invalid_argument(location + ": " + message);
    }

    void count(std::size_t expected) const {
        if (words.size() != expected) {
            fail(words.front() + " expects " + std::to_string(expected - 1) + " argument(s)");
        }
    }

    template <typename T>
    T number(std::size_t index, int base = 10, std::size_t skip = 0) const {
        const std::string_view token = words.at(index);
        T value{};
        const auto end = token.data() + token.size();
        const auto parsed = std::from_chars(token.data() + skip, end, value, base);
        if (parsed.ec != std::errc{} || parsed.ptr != end) {
            fail("invalid or out-of-range integer: " + std::string(token));
        }
        return value;
    }
};

template <typename Handler>
void readRecords(const std::filesystem::path& file, Handler handle) {
    std::ifstream stream(file);
    if (!stream) {
        throw std::runtime_error("cannot open " + file.string());
    }
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(stream, line)) {
        ++lineNumber;
        const auto comment = line.find('#');
        std::istringstream row(line.substr(0, comment));
        Record record{file.string() + ":" + std::to_string(lineNumber), {}};
        for (std::string token; row >> token;) {
            record.words.push_back(std::move(token));
        }
        if (!record.words.empty()) {
            handle(record);
        }
    }
    if (stream.bad()) {
        throw std::runtime_error("could not finish reading " + file.string());
    }
}

void once(const Record& row, std::set<std::string>& seen) {
    if (!seen.insert(row.words.front()).second) {
        row.fail("duplicate setting: " + row.words.front());
    }
}

void require(const std::filesystem::path& file, const std::set<std::string>& seen,
             std::initializer_list<std::string> keys) {
    for (const auto& key : keys) {
        if (seen.count(key) == 0) {
            throw std::invalid_argument(file.string() + ": missing setting: " + key);
        }
    }
}

}  // namespace

SchedulingInput readScheduling(const std::filesystem::path& file) {
    SchedulingInput input;
    std::set<std::string> seen;
    readRecords(file, [&](const Record& row) {
        const auto& key = row.words[0];
        if (key == "process") {
            row.count(5);
            if (row.words[1] == "-") {
                row.fail("'-' is reserved and cannot be a process ID");
            }
            input.processes.push_back({row.words[1], row.number<Time>(2), row.number<Time>(3),
                                       row.number<std::int64_t>(4)});
        } else if (key == "rr_quantum") {
            row.count(2);
            once(row, seen);
            input.rrQuantum = row.number<Time>(1);
        } else if (key == "mlfq_quanta") {
            row.count(4);
            once(row, seen);
            for (std::size_t i = 0; i < input.mlfqQuanta.size(); ++i) {
                input.mlfqQuanta[i] = row.number<Time>(i + 1);
            }
        } else {
            row.fail("unexpected scheduling record: " + key);
        }
    });
    require(file, seen, {"rr_quantum", "mlfq_quanta"});
    return input;
}

PagingInput readPaging(const std::filesystem::path& file) {
    PagingInput input;
    std::set<std::string> seen;
    readRecords(file, [&](const Record& row) {
        const auto& key = row.words[0];
        if (key == "refs") {
            if (row.words.size() == 1) {
                row.fail("refs requires at least one address");
            }
            for (std::size_t i = 1; i < row.words.size(); ++i) {
                const auto& token = row.words[i];
                const bool hex = token.starts_with("0x") || token.starts_with("0X");
                input.references.push_back(hex ? row.number<Address>(i, 16, 2)
                                               : row.number<Address>(i));
            }
        } else if (key == "level_bits") {
            if (row.words.size() == 1) {
                row.fail("level_bits requires at least one level");
            }
            once(row, seen);
            for (std::size_t i = 1; i < row.words.size(); ++i) {
                input.levelBits.push_back(row.number<int>(i));
            }
        } else if (key == "address_bits") {
            row.count(2);
            once(row, seen);
            input.addressBits = row.number<int>(1);
        } else if (key == "page_size") {
            row.count(2);
            once(row, seen);
            input.pageSize = row.number<Address>(1);
        } else if (key == "frames") {
            row.count(2);
            once(row, seen);
            input.frameCount = row.number<std::size_t>(1);
        } else {
            row.fail("unexpected paging record: " + key);
        }
    });
    require(file, seen, {"address_bits", "page_size", "level_bits", "frames"});
    return input;
}

DeadlockInput readDeadlock(const std::filesystem::path& file) {
    DeadlockInput input;
    readRecords(file, [&](const Record& row) {
        const auto& key = row.words[0];
        if (key == "process") {
            row.count(2);
            if (row.words[1] == "-") {
                row.fail("'-' is reserved and cannot be a process ID");
            }
            input.processes.push_back(row.words[1]);
        } else if (key == "resource") {
            row.count(3);
            if (row.words[1] == "-") {
                row.fail("'-' is reserved and cannot be a resource ID");
            }
            std::optional<std::string> owner;
            if (row.words[2] != "-") {
                owner = row.words[2];
            }
            input.resources.push_back({row.words[1], owner});
        } else if (key == "request") {
            row.count(3);
            input.requests.emplace_back(row.words[1], row.words[2]);
        } else {
            row.fail("unexpected deadlock record: " + key);
        }
    });
    return input;
}

}  // namespace os
