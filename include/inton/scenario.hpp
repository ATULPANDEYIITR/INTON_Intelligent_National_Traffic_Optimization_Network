#pragma once

#include "inton/network.hpp"

namespace inton {

struct TrafficScenarioResult {
    double volume_multiplier{};
    RouteResult baseline_route;
    RouteResult scenario_route;
    NetworkSummary scenario_summary;
    double travel_time_change_minutes{};
    double travel_time_change_percent{};
};

// Applies one non-negative, finite multiplier to every road's supplied volume.
// This is a static sensitivity scenario; it does not model new trip demand,
// queue spillback, or signal timing changes.
TrafficScenarioResult evaluateVolumeScenario(
    const Network& network,
    const std::string& origin,
    const std::string& destination,
    double volume_multiplier);

}  // namespace inton
