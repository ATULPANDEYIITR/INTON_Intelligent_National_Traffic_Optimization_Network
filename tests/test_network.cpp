#include "inton/network.hpp"

#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Function>
void requireThrows(Function function, const std::string& message) {
    bool thrown = false;
    try {
        function();
    } catch (const std::exception&) {
        thrown = true;
    }
    require(thrown, message);
}

void testCongestionAwareRoute() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 1.0, 60.0, 100.0, 500.0, 0.0});
    network.addRoad({"R-AC", "A", "C", 2.0, 60.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-CB", "C", "B", 0.5, 60.0, 1000.0, 0.0, 0.0});

    const auto route = network.shortestRoute("A", "B");
    require(route.intersections.size() == 3, "route should avoid the congested direct road");
    require(route.intersections[1] == "C", "route should pass through C");
    require(route.road_ids.size() == 2, "route should contain two road segments");
    require(std::abs(route.distance_km - 2.5) < 1e-9, "route distance should be 2.5 km");
    require(route.travel_time_minutes < inton::travelTimeMinutes(network.roads().front()),
            "alternative route should be faster than the congested direct road");
}

void testZeroLengthRoute() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 1.0, 60.0, 100.0, 0.0, 0.0});
    const auto route = network.shortestRoute("A", "A");
    require(route.intersections.size() == 1 && route.intersections.front() == "A",
            "same-origin route should contain the origin only");
    require(route.road_ids.empty(), "same-origin route should have no roads");
    require(route.travel_time_minutes == 0.0, "same-origin route should have zero time");
}

void testInvalidRoadsAndRoutes() {
    inton::Network network;
    requireThrows([&network]() {
        network.addRoad({"bad", "A", "B", 0.0, 60.0, 100.0, 0.0, 0.0});
    }, "zero road distance must be rejected");
    network.addRoad({"R-AB", "A", "B", 1.0, 60.0, 100.0, 0.0, 0.0});
    requireThrows([&network]() {
        network.addRoad({"R-AB", "B", "C", 1.0, 60.0, 100.0, 0.0, 0.0});
    }, "duplicate road identifiers must be rejected");
    requireThrows([&network]() {
        (void)network.shortestRoute("missing", "B");
    }, "unknown intersections must be rejected");
    requireThrows([&network]() {
        (void)network.shortestRoute("B", "A");
    }, "missing directed paths must be rejected");
}

void testSummaryAndCongestionOrdering() {
    inton::Network network;
    network.addRoad({"R-LOW", "A", "B", 1.0, 60.0, 100.0, 80.0, 0.0});
    network.addRoad({"R-HIGH", "B", "C", 1.0, 60.0, 100.0, 120.0, 0.0});
    const auto summary = network.summary();
    require(summary.intersections == 3, "summary should count unique intersections");
    require(summary.road_segments == 2, "summary should count road segments");
    require(summary.congested_road_segments == 1, "summary should count congested road segments");
    const auto congested = network.congestedRoads();
    require(congested.size() == 1 && congested.front().first.id == "R-HIGH",
            "congested road listing should include the high V/C segment");
}

}  // namespace

int main() {
    try {
        testCongestionAwareRoute();
        testZeroLengthRoute();
        testInvalidRoadsAndRoutes();
        testSummaryAndCongestionOrdering();
        std::cout << "All INTON network tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }
}
