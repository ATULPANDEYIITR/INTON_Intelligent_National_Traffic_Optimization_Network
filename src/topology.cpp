#include "inton/topology.hpp"

#include <algorithm>
#include <deque>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace inton {
namespace {

using Adjacency = std::map<std::string, std::vector<std::string>>;

void sortAndDeduplicate(Adjacency& adjacency) {
    for (auto& entry : adjacency) {
        auto& neighbors = entry.second;
        std::sort(neighbors.begin(), neighbors.end());
        neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
    }
}

std::vector<std::size_t> weakComponentSizes(
    const std::set<std::string>& nodes,
    const Adjacency& undirected) {
    std::set<std::string> visited;
    std::vector<std::size_t> sizes;

    for (const std::string& start : nodes) {
        if (!visited.insert(start).second) {
            continue;
        }

        std::deque<std::string> pending{start};
        std::size_t size = 0;
        while (!pending.empty()) {
            const std::string current = std::move(pending.front());
            pending.pop_front();
            ++size;

            for (const std::string& neighbor : undirected.at(current)) {
                if (visited.insert(neighbor).second) {
                    pending.push_back(neighbor);
                }
            }
        }
        sizes.push_back(size);
    }

    std::sort(sizes.begin(), sizes.end(), std::greater<std::size_t>());
    return sizes;
}

std::vector<std::size_t> strongComponentSizes(
    const std::set<std::string>& nodes,
    const Adjacency& outgoing,
    const Adjacency& incoming) {
    std::set<std::string> visited;
    std::vector<std::string> finish_order;
    finish_order.reserve(nodes.size());

    // Iterative first DFS pass avoids recursion-depth failures on large graphs.
    for (const std::string& start : nodes) {
        if (!visited.insert(start).second) {
            continue;
        }

        std::vector<std::pair<std::string, std::size_t>> stack;
        stack.emplace_back(start, 0U);
        while (!stack.empty()) {
            const std::string current = stack.back().first;
            const auto& neighbors = outgoing.at(current);
            std::size_t& next_index = stack.back().second;

            if (next_index < neighbors.size()) {
                const std::string next = neighbors[next_index++];
                if (visited.insert(next).second) {
                    stack.emplace_back(next, 0U);
                }
            } else {
                finish_order.push_back(current);
                stack.pop_back();
            }
        }
    }

    visited.clear();
    std::vector<std::size_t> sizes;
    for (auto iterator = finish_order.rbegin(); iterator != finish_order.rend(); ++iterator) {
        if (!visited.insert(*iterator).second) {
            continue;
        }

        std::vector<std::string> pending{*iterator};
        std::size_t size = 0;
        while (!pending.empty()) {
            const std::string current = std::move(pending.back());
            pending.pop_back();
            ++size;

            for (const std::string& neighbor : incoming.at(current)) {
                if (visited.insert(neighbor).second) {
                    pending.push_back(neighbor);
                }
            }
        }
        sizes.push_back(size);
    }

    std::sort(sizes.begin(), sizes.end(), std::greater<std::size_t>());
    return sizes;
}

}  // namespace

NetworkTopologyReport analyzeTopology(const Network& network) {
    NetworkTopologyReport report;
    report.road_segments = network.roads().size();

    std::set<std::string> nodes;
    Adjacency outgoing;
    Adjacency incoming;
    Adjacency undirected;
    std::map<std::string, std::size_t> in_degree;
    std::map<std::string, std::size_t> out_degree;

    for (const Road& road : network.roads()) {
        nodes.insert(road.from);
        nodes.insert(road.to);
        outgoing[road.from].push_back(road.to);
        incoming[road.to].push_back(road.from);
        undirected[road.from].push_back(road.to);
        undirected[road.to].push_back(road.from);
        in_degree.try_emplace(road.from, 0U);
        in_degree.try_emplace(road.to, 0U);
        out_degree.try_emplace(road.from, 0U);
        out_degree.try_emplace(road.to, 0U);
        ++out_degree[road.from];
        ++in_degree[road.to];
    }

    for (const std::string& node : nodes) {
        outgoing.try_emplace(node);
        incoming.try_emplace(node);
        undirected.try_emplace(node);
    }

    sortAndDeduplicate(outgoing);
    sortAndDeduplicate(incoming);
    sortAndDeduplicate(undirected);

    report.intersections = nodes.size();
    for (const std::string& node : nodes) {
        const bool has_incoming = in_degree[node] > 0U;
        const bool has_outgoing = out_degree[node] > 0U;
        if (!has_incoming) {
            ++report.source_intersections;
        }
        if (!has_outgoing) {
            ++report.sink_intersections;
        }
        if (!has_incoming && !has_outgoing) {
            ++report.isolated_intersections;
        }
    }

    report.weak_component_sizes = weakComponentSizes(nodes, undirected);
    report.strong_component_sizes = strongComponentSizes(nodes, outgoing, incoming);
    report.weakly_connected_components = report.weak_component_sizes.size();
    report.strongly_connected_components = report.strong_component_sizes.size();
    if (!report.weak_component_sizes.empty()) {
        report.largest_weak_component_intersections = report.weak_component_sizes.front();
    }
    return report;
}

}  // namespace inton
