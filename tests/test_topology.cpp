#include "inton/topology.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

inton::Network makeDirectedNetwork() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 1.0, 40.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-BA", "B", "A", 1.0, 40.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-BC", "B", "C", 1.0, 40.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-CD", "C", "D", 1.0, 40.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-DC", "D", "C", 1.0, 40.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-FG", "F", "G", 1.0, 40.0, 1000.0, 0.0, 0.0});
    return network;
}

void testDirectedAndWeakComponents() {
    const inton::Network network = makeDirectedNetwork();
    const auto report = inton::analyzeTopology(network);

    require(report.intersections == 7, "all road endpoints should be counted");
    require(report.road_segments == 6, "all directed roads should be counted");
    require(report.weakly_connected_components == 2,
            "the graph should contain two weak components");
    require(report.weak_component_sizes == std::vector<std::size_t>({5, 2}),
            "weak component sizes should be reported largest first");
    require(report.largest_weak_component_intersections == 5,
            "largest weak component should contain five intersections");
    require(report.strongly_connected_components == 5,
            "the directed graph should contain five strong components");
    require(report.strong_component_sizes == std::vector<std::size_t>({2, 2, 1, 1, 1}),
            "strong component sizes should be reported largest first");
    require(report.source_intersections == 1,
            "F should be the only intersection with no incoming road");
    require(report.sink_intersections == 1,
            "G should be the only intersection with no outgoing road");
    require(report.isolated_intersections == 0,
            "all represented intersections should have at least one incident road");
}

void testEmptyNetworkHasZeroCounts() {
    const inton::Network network;
    const auto report = inton::analyzeTopology(network);
    require(report.intersections == 0, "empty network should have no intersections");
    require(report.weakly_connected_components == 0,
            "empty network should have no weak components");
    require(report.strongly_connected_components == 0,
            "empty network should have no strong components");
    require(report.source_intersections == 0 && report.sink_intersections == 0,
            "empty network should have no sources or sinks");
}

}  // namespace

int main() {
    try {
        testDirectedAndWeakComponents();
        testEmptyNetworkHasZeroCounts();
        std::cout << "All INTON topology tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Topology test failure: " << error.what() << '\n';
        return 1;
    }
}
