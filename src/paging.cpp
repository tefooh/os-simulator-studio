#include "simulator.hpp"

#include <bit>
#include <map>
#include <memory>
#include <stdexcept>

namespace os {
namespace {

struct PageNode {
    std::map<Address, std::unique_ptr<PageNode>> entries;
    std::optional<std::size_t> frame;
};

struct Walk {
    PageNode* leaf;
    std::optional<std::size_t> missingLevel;
};

Walk walk(PageNode& root, const std::vector<Address>& indices) {
    PageNode* node = &root;
    std::optional<std::size_t> missing;
    for (std::size_t level = 0; level < indices.size(); ++level) {
        auto [entry, inserted] = node->entries.try_emplace(indices[level]);
        if (inserted) {
            if (!missing) {
                missing = level + 1;
            }
            entry->second = std::make_unique<PageNode>();
        }
        node = entry->second.get();
    }
    return {node, missing};
}

int validate(const PagingInput& input) {
    if (input.addressBits < 1 || input.addressBits > 64) {
        throw std::invalid_argument("address width must be between 1 and 64 bits");
    }
    if (!std::has_single_bit(input.pageSize)) {
        throw std::invalid_argument("page size must be a positive power of two");
    }
    const int offsetBits = std::countr_zero(input.pageSize);
    const int pageBits = input.addressBits - offsetBits;
    if (pageBits < 0) {
        throw std::invalid_argument("page size exceeds the logical address space");
    }
    if (input.levelBits.empty() || input.levelBits.size() > 64) {
        throw std::invalid_argument("configure between 1 and 64 page-table levels");
    }
    int total = 0;
    for (const int bits : input.levelBits) {
        const bool singleEntry = pageBits == 0 && input.levelBits.size() == 1 && bits == 0;
        if (!singleEntry && (bits < 1 || bits > 64)) {
            throw std::invalid_argument("level widths must be positive (use a single 0-bit level for one page)");
        }
        total += bits;
    }
    if (total != pageBits) {
        throw std::invalid_argument("index bits total " + std::to_string(total) +
                                    ", expected " + std::to_string(pageBits));
    }
    if (input.frameCount == 0 || input.references.empty()) {
        throw std::invalid_argument("frame count and reference count must be positive");
    }
    for (const Address address : input.references) {
        if (input.addressBits < 64 && address >= (Address{1} << input.addressBits)) {
            throw std::invalid_argument("address " + std::to_string(address) +
                                        " is outside the configured logical address space");
        }
    }
    return offsetBits;
}

std::vector<Address> levelIndices(Address page, int pageBits, const std::vector<int>& widths) {
    std::vector<Address> indices;
    for (const int bits : widths) {
        pageBits -= bits;
        const Address mask = bits == 64 ? ~Address{0} : (Address{1} << bits) - 1;
        indices.push_back((page >> pageBits) & mask);
    }
    return indices;
}

}  // namespace

const char* name(Policy policy) {
    switch (policy) {
        case Policy::Fifo: return "FIFO";
        case Policy::Lru: return "LRU";
    }
    throw std::invalid_argument("unknown paging policy");
}

PagingResult simulatePaging(const PagingInput& input, Policy policy) {
    PagingResult result;
    result.offsetBits = validate(input);
    result.pageBits = input.addressBits - result.offsetBits;
    result.frameCount = input.frameCount;
    PageNode root;
    Frames frames(input.frameCount);
    std::vector<PageNode*> resident(input.frameCount, nullptr);
    // For FIFO the timestamp is the load step. For LRU it is the last access step.
    std::vector<std::size_t> age(input.frameCount);
    for (const Address address : input.references) {
        const auto page = address / input.pageSize;
        const auto step = result.trace.size();
        auto indices = levelIndices(page, result.pageBits, input.levelBits);
        const auto [leaf, missing] = walk(root, indices);
        std::optional<Address> victim;
        std::size_t frame;
        const bool hit = leaf->frame.has_value();
        if (hit) {
            frame = *leaf->frame;
            ++result.hits;
            if (policy == Policy::Lru) {
                age[frame] = step;
            }
        } else {
            if (result.occupied < input.frameCount) {
                frame = result.occupied++;
            } else {
                frame = 0;
                for (std::size_t candidate = 1; candidate < age.size(); ++candidate) {
                    if (age[candidate] < age[frame]) {
                        frame = candidate;
                    }
                }
                victim = frames[frame];
                resident[frame]->frame.reset();
            }
            leaf->frame = frame;
            resident[frame] = leaf;
            frames[frame] = page;
            age[frame] = step;
        }
        result.trace.push_back({address, page, address % input.pageSize, std::move(indices),
                                missing, frame, hit, victim, frames});
    }
    return result;
}

}  // namespace os
