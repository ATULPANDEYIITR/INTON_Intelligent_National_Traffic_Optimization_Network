#include "inton/scenario.hpp"

#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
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

inton::Network makeScenarioNetwork() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 1.0, 60.0, 1000.0, 1000.0, 0.0});
    network.addRoad({"R-AC", "A", "C", 1.0, 60.0, 1000.0, 0.0, 0.0});
    network.addRoad({"R-CB", "C", "B", 1.0, 60.0, 1000.0, 0.0, 0.0});
    return network;
}

void testHigherVolumeCanChangeTheFastestRoute() {
    const inton::Network network = makeScenarioNetwork();
    const auto result =
        inton::evaluateVolumeScenario(network, "A", "B", 10.0);

    require(result.baseline_route.road_ids.front() == "R-AB",
            "baseline should use the direct road");
    require(result.scenario_route.road_ids.size() == 2,
            "high-volume scenario should select the two-road detour");
    require(result.scenario_route.road_ids.front() == "R-AC",
            "scenario should start on the detour");
    require(result.scenario_summary.maximum_volume_capacity_ratio == 10.0,
            "scenario summary should use scaled road volumes");
    require(result.travel_time_change_minutes > 0.0,
            "increased congestion should increase travel time in this scenario");
    require(result.travel_time_change_percent > 0.0,
            "increased congestion should report a positive percentage change");
}

void testZeroMultiplierRemovesSuppliedVolume() {
    const inton::Network network = makeScenarioNetwork();
    const auto result =
        inton::evaluateVolumeScenario(network, "A", "B", 0.0);

    require(result.scenario_summary.maximum_volume_capacity_ratio == 0.0,
            "zero multiplier should set every scenario V/C ratio to zero");
    require(result.scenario_route.road_ids.front() == "R-AB",
            "the free-flow direct road should remain fastest");
}

void testInvalidMultipliersAreRejected() {
    const inton::Network network = makeScenarioNetwork();
    requireThrows(
        [&network]() {
            (void)inton::evaluateVolumeScenario(network, "A", "B", -1.0);
        },
        "negative multiplier must be rejected");
    requireThrows(
        [&network]() {
            (void)inton::evaluateVolumeScenario(
                network, "A", "B", std::numeric_limits<double>::infinity());
        },
        "infinite multiplier must be rejected");
    requireThrows(
        [&network]() {
            (void)inton::evaluateVolumeScenario(
                network, "A", "B", std::numeric_limits<double>::quiet_NaN());
        },
        "NaN multiplier must be rejected");
}

void testScaledVolumeOverflowIsRejected() {
    inton::Network network;
    network.addRoad({
        "R-LARGE", "A", "B", 1.0, 60.0, 1.0,
        std::numeric_limits<double>::max() / 2.0, 0.0});
    requireThrows(
        [&network]() {
            (void)inton::evaluateVolumeScenario(network, "A", "B", 4.0);
        },
        "scaled traffic volume overflow must be rejected");
}

void testZeroLengthRouteHasNoPercentageChange() {
    const inton::Network network = makeScenarioNetwork();
    const auto result =
        inton::evaluateVolumeScenario(network, "A", "A", 3.0);
    require(result.travel_time_change_minutes == 0.0,
            "same-origin route should have zero time change");
    require(result.travel_time_change_percent == 0.0,
            "same-origin route should avoid division by zero");
}

}  // namespace

int main() {
    try {
        testHigherVolumeCanChangeTheFastestRoute();
        testZeroMultiplierRemovesSuppliedVolume();
        testInvalidMultipliersAreRejected();
        testScaledVolumeOverflowIsRejected();
        testZeroLengthRouteHasNoPercentageChange();
        std::cout << "All INTON scenario tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Scenario test failure: " << error.what() << '\n';
        return 1;
    }
}
