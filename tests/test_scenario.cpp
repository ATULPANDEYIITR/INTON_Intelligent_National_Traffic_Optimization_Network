#include "inton/scenario.hpp"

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

inton::Network makeNetwork() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 1.0, 60.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-AC", "A", "C", 1.5, 60.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-CB", "C", "B", 1.0, 60.0, 1000.0, 0.0, 0.0});
    return network;
}

void testSpeedAndDemandAdjustmentsChangeBestRoute() {
    const inton::Network network = makeNetwork();
    inton::TrafficScenario scenario("peak-hour");
    scenario.setRoadAdjustment("R-AB", {false, 3.0, 0.25, 20.0});

    const auto comparison = inton::compareScenario(network, scenario, "A", "B");
    require(comparison.scenario_route.has_value(), "scenario should retain a route");
    require(comparison.baseline_route.road_ids.size() == 1 &&
                comparison.baseline_route.road_ids.front() == "R-AB",
            "baseline should select the direct road");
    require(comparison.scenario_route->road_ids.size() == 2 &&
                comparison.scenario_route->road_ids.front() == "R-AC",
            "scenario should select the alternative route");
    require(comparison.route_changed, "route change should be reported");
    require(comparison.travel_time_delta_minutes.has_value() &&
                *comparison.travel_time_delta_minutes > 0.0,
            "scenario travel-time increase should be reported");
    require(comparison.travel_time_change_percent.has_value(),
            "percentage travel-time change should be reported");
}

void testClosureCanMakeDestinationUnreachable() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 1.0, 60.0, 1000.0, 0.0, 0.0});
    inton::TrafficScenario scenario("road-closure");
    scenario.setRoadAdjustment("R-AB", {true, 1.0, 1.0, 0.0});

    const auto comparison = inton::compareScenario(network, scenario, "A", "B");
    require(!comparison.scenario_route.has_value(),
            "closing the only directed road should report no route");
    require(!comparison.travel_time_delta_minutes.has_value(),
            "travel-time deltas must be absent when no route exists");
    require(comparison.route_changed, "an unavailable route is a route change");
}

void testZeroLengthComparisonWithClosedRoads() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 1.0, 60.0, 1000.0, 0.0, 0.0});
    inton::TrafficScenario scenario("closed-network");
    scenario.setRoadAdjustment("R-AB", {true, 1.0, 1.0, 0.0});

    const auto comparison = inton::compareScenario(network, scenario, "A", "A");
    require(comparison.scenario_route.has_value(),
            "origin-to-itself route should remain available when incident roads are closed");
    require(comparison.scenario_route->intersections.size() == 1 &&
                comparison.scenario_route->intersections.front() == "A",
            "zero-length scenario route should contain only the origin");
    require(comparison.travel_time_delta_minutes.has_value() &&
                *comparison.travel_time_delta_minutes == 0.0,
            "zero-length route should have zero travel-time delta");
    require(!comparison.route_changed, "zero-length route should not be marked as changed");
}

void testValidationAndUnknownRoads() {
    inton::TrafficScenario scenario("validation");
    requireThrows([&scenario]() {
        scenario.setRoadAdjustment("R-1", {false, -1.0, 1.0, 0.0});
    }, "negative volume multiplier must be rejected");
    requireThrows([&scenario]() {
        scenario.setRoadAdjustment("R-1", {false, 1.0, 0.0, 0.0});
    }, "zero speed multiplier must be rejected");
    scenario.setRoadAdjustment("R-1", {false, 1.0, 1.0, 0.0});
    requireThrows([&scenario]() {
        scenario.setRoadAdjustment("R-1", {false, 1.0, 1.0, 0.0});
    }, "duplicate scenario road IDs must be rejected");

    const inton::Network network = makeNetwork();
    inton::TrafficScenario unknown("unknown-road");
    unknown.setRoadAdjustment("R-MISSING", {true, 1.0, 1.0, 0.0});
    requireThrows([&network, &unknown]() {
        (void)inton::compareScenario(network, unknown, "A", "B");
    }, "unknown road identifiers must be rejected");
}

void testScenarioCsv(const std::string& scenario_path, const std::string& roads_path) {
    const inton::TrafficScenario scenario = inton::loadScenarioCsv(scenario_path);
    require(scenario.name() == "peak-hour", "scenario name should be derived from the file name");
    require(scenario.adjustments().size() == 2, "sample scenario should contain two adjustments");

    const inton::Network network = inton::loadNetworkCsv(roads_path);
    const auto comparison = inton::compareScenario(network, scenario, "A", "E");
    require(comparison.scenario_route.has_value(), "sample scenario should have a directed route");
}

}  // namespace

int main(int argc, char** argv) {
    try {
        testSpeedAndDemandAdjustmentsChangeBestRoute();
        testClosureCanMakeDestinationUnreachable();
        testZeroLengthComparisonWithClosedRoads();
        testValidationAndUnknownRoads();
        if (argc == 3) {
            testScenarioCsv(argv[1], argv[2]);
        } else {
            throw std::runtime_error("scenario and road fixture paths are required");
        }
        std::cout << "All INTON scenario tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }
}
