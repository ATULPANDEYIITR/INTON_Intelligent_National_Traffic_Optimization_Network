#include "inton/resilience.hpp"

#include <algorithm>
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

inton::Network makeDetourNetwork() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 1.0, 60.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-AC", "A", "C", 1.0, 30.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-CB", "C", "B", 1.0, 30.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-X-Y", "X", "Y", 1.0, 30.0, 1000.0, 0.0, 0.0});
    return network;
}

void testFailureReroutesAndRanksCriticalRoadFirst() {
    const inton::Network network = makeDetourNetwork();
    const auto report = inton::analyzeSingleRoadFailures(network, "A", "B");

    require(report.evaluated_road_failures == 4, "every road should be evaluated");
    require(report.disconnected_failures == 0, "the A-to-B route should survive every single-road outage in this scenario");
    require(report.failures.front().failed_road_id == "R-AB",
            "the direct route road should rank first because its outage creates the largest delay");
    const auto direct_failure = std::find_if(
        report.failures.begin(), report.failures.end(),
        [](const auto& impact) { return impact.failed_road_id == "R-AB"; });
    require(direct_failure != report.failures.end(), "direct road failure should be reported");
    require(direct_failure->route_available, "a valid detour should remain available");
    require(direct_failure->alternative_route.road_ids.size() == 2,
            "the direct-road outage should use the two-edge detour");
    require(std::abs(direct_failure->delay_minutes - 3.0) < 1e-9,
            "the detour should add three minutes");
    require(direct_failure->delay_percent > 0.0,
            "a slower detour should report a positive delay percentage");
}

void testSingleRoadNetworkReportsDisconnection() {
    inton::Network network;
    network.addRoad({"R-ONLY", "A", "B", 1.0, 60.0, 1000.0, 0.0, 0.0});

    const auto report = inton::analyzeSingleRoadFailures(network, "A", "B");
    require(report.evaluated_road_failures == 1, "one road outage should be evaluated");
    require(report.disconnected_failures == 1, "removing the only road should disconnect the route");
    require(!report.failures.front().route_available,
            "the report should identify an unavailable route");
}

void testSameIntersectionRouteRemainsAvailable() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 1.0, 60.0, 1000.0, 0.0, 0.0});

    const auto report = inton::analyzeSingleRoadFailures(network, "A", "A");
    require(report.failures.size() == 1, "the road outage should still be recorded");
    require(report.disconnected_failures == 0,
            "a zero-length route should not be disconnected by a road outage");
    require(report.failures.front().route_available,
            "the origin-to-itself route should remain available");
    require(report.failures.front().delay_minutes == 0.0,
            "a zero-length route should have no delay");
}

void testUnknownEndpointsAreRejected() {
    const inton::Network network = makeDetourNetwork();
    requireThrows(
        [&network]() { (void)inton::analyzeSingleRoadFailures(network, "UNKNOWN", "B"); },
        "an unknown origin should be rejected before failure analysis");
}

}  // namespace

int main() {
    try {
        testFailureReroutesAndRanksCriticalRoadFirst();
        testSingleRoadNetworkReportsDisconnection();
        testSameIntersectionRouteRemainsAvailable();
        testUnknownEndpointsAreRejected();
        std::cout << "All INTON resilience tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Resilience test failure: " << error.what() << '\n';
        return 1;
    }
}
