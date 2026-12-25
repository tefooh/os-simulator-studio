#include "simulator.hpp"

#include <algorithm>
#include <map>
#include <queue>
#include <set>
#include <stdexcept>

namespace os {
namespace {

using Graph = std::vector<std::vector<std::size_t>>;

std::vector<std::size_t> finishOrder(const Graph& graph) {
    std::vector<bool> visited(graph.size());
    std::vector<std::size_t> order;
    for (std::size_t start = 0; start < graph.size(); ++start) {
        if (visited[start]) {
            continue;
        }
        visited[start] = true;
        // Each stack entry stores a vertex and the next outgoing edge to explore.
        std::vector<std::pair<std::size_t, std::size_t>> stack{{start, 0}};
        while (!stack.empty()) {
            auto& [node, nextEdge] = stack.back();
            if (nextEdge == graph[node].size()) {
                order.push_back(node);
                stack.pop_back();
            } else {
                const auto next = graph[node][nextEdge++];
                if (!visited[next]) {
                    visited[next] = true;
                    stack.emplace_back(next, 0);
                }
            }
        }
    }
    return order;
}

std::vector<std::string> findWitness(const Graph& graph, const std::vector<std::string>& ids,
                                     const std::vector<std::size_t>& component,
                                     std::size_t start, std::vector<std::size_t>& parent) {
    std::queue<std::size_t> pending;
    pending.push(start);
    parent[start] = start;
    while (!pending.empty()) {
        const auto node = pending.front();
        pending.pop();
        for (const auto next : graph[node]) {
            if (component[next] != component[start]) {
                continue;
            }
            if (next == start) {
                std::vector<std::string> path;
                for (auto cursor = node; cursor != start; cursor = parent[cursor]) {
                    path.push_back(ids[cursor]);
                }
                path.push_back(ids[start]);
                std::reverse(path.begin(), path.end());
                path.push_back(ids[start]);
                return path;
            }
            if (parent[next] == graph.size()) {
                parent[next] = node;
                pending.push(next);
            }
        }
    }
    throw std::logic_error("cyclic component is missing a witness");
}

}  // namespace

DeadlockResult detectDeadlock(const DeadlockInput& input) {
    if (input.processes.empty()) {
        throw std::invalid_argument("process list is empty");
    }
    auto ids = input.processes;
    std::sort(ids.begin(), ids.end());
    std::map<std::string, std::size_t> index;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (ids[i].empty() || !index.emplace(ids[i], i).second) {
            throw std::invalid_argument("empty or duplicate process ID: " + ids[i]);
        }
    }
    std::map<std::string, std::optional<std::string>> owners;
    for (const auto& resource : input.resources) {
        if (resource.id.empty() || !owners.emplace(resource.id, resource.owner).second) {
            throw std::invalid_argument("empty or duplicate resource allocation: " + resource.id);
        }
        if (resource.owner && index.count(*resource.owner) == 0) {
            throw std::invalid_argument(resource.id + ": unknown owner " + *resource.owner);
        }
    }

    std::set<Relation> requests;
    std::set<Relation> edges;
    for (const auto& [process, resource] : input.requests) {
        if (index.count(process) == 0 || owners.count(resource) == 0) {
            throw std::invalid_argument("request " + process + " -> " + resource +
                                        " uses an unknown process or resource");
        }
        if (!requests.emplace(process, resource).second) {
            throw std::invalid_argument("duplicate request: " + process + " -> " + resource);
        }
        const auto& owner = owners.at(resource);
        if (!owner) {
            continue;
        }
        if (*owner == process) {
            throw std::invalid_argument(process + " requests its own resource " + resource);
        }
        edges.emplace(process, *owner);
    }

    const auto size = ids.size();
    Graph forward(size);
    Graph reverse(size);
    DeadlockResult result;
    for (const auto& [from, to] : edges) {
        forward[index.at(from)].push_back(index.at(to));
        reverse[index.at(to)].push_back(index.at(from));
        result.edges.emplace_back(from, to);
    }

    const auto order = finishOrder(forward);
    std::vector<std::size_t> component(size, size);
    std::vector<bool> inCycle(size);
    for (auto start = order.rbegin(); start != order.rend(); ++start) {
        if (component[*start] != size) {
            continue;
        }
        std::vector<std::size_t> members{*start};
        component[*start] = *start;
        for (std::size_t i = 0; i < members.size(); ++i) {
            for (const auto next : reverse[members[i]]) {
                if (component[next] == size) {
                    component[next] = *start;
                    members.push_back(next);
                }
            }
        }
        if (members.size() > 1) {
            for (const auto member : members) {
                inCycle[member] = true;
            }
        }
    }

    std::vector<std::size_t> dependent;
    std::vector<bool> reachesCycle = inCycle;
    std::vector<bool> witnessShown(size);
    std::vector<std::size_t> parent(size, size);
    for (std::size_t i = 0; i < size; ++i) {
        if (inCycle[i]) {
            result.deadlocked.push_back(ids[i]);
            dependent.push_back(i);
            if (!witnessShown[component[i]]) {
                result.witnesses.push_back(findWitness(forward, ids, component, i, parent));
                witnessShown[component[i]] = true;
            }
        }
    }
    for (std::size_t i = 0; i < dependent.size(); ++i) {
        for (const auto waiter : reverse[dependent[i]]) {
            if (!reachesCycle[waiter]) {
                reachesCycle[waiter] = true;
                dependent.push_back(waiter);
            }
        }
    }
    for (std::size_t i = 0; i < size; ++i) {
        if (!inCycle[i]) {
            auto& category = reachesCycle[i] ? result.blocked : result.canFinish;
            category.push_back(ids[i]);
        }
    }
    return result;
}

}  // namespace os
