#pragma once

#include "inton/network.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace inton {

struct RoadFailureImpact {
    std::string failed_road_id;
    bool route_available{};
    double baseline_travel_time_minutes{};
    double alternative_travel_time_minutes{};
    double delay_minutes{};
    double delay_percent{};
    RouteResult alternative_route;
};

struct NetworkResilienceReport {
    RouteResult baseline_route;
    std::size_t evaluated_road_failures{};
    std::size_t disconnected_failures{};
    std::vector<RoadFailureImpact> failures;
};

// Evaluates each road as an independent, complete outage and reroutes the
// selected origin/destination pair. Traffic volumes on surviving roads remain
// unchanged; this is a static link-failure analysis, not a queue simulation.
NetworkResilienceReport analyzeSingleRoadFailures(
    const Network& network,
    const std::string& origin,
    const std::string& destination);

}  // namespace inton
