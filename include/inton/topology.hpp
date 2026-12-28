#pragma once

#include "inton/network.hpp"

#include <cstddef>
#include <vector>

namespace inton {

struct NetworkTopologyReport {
    std::size_t intersections{};
    std::size_t road_segments{};
    std::size_t weakly_connected_components{};
    std::size_t largest_weak_component_intersections{};
    std::size_t strongly_connected_components{};
    std::size_t source_intersections{};
    std::size_t sink_intersections{};
    std::size_t isolated_intersections{};
    std::vector<std::size_t> weak_component_sizes;
    std::vector<std::size_t> strong_component_sizes;
};

// Weak connectivity treats every directed road as an undirected link.
// Strong connectivity follows the original direction of every road.
// Only intersections present as road endpoints are represented by Network.
NetworkTopologyReport analyzeTopology(const Network& network);

}  // namespace inton
