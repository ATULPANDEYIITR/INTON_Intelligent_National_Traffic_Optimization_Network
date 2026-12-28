#include "inton/scenario.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace inton {
namespace {

double percentageChange(double baseline, double scenario) {
    if (baseline <= 0.0) {
        return 0.0;
    }

    const long double change =
        (static_cast<long double>(scenario) - static_cast<long double>(baseline)) *
        100.0L / static_cast<long double>(baseline);
    const long double maximum =
        static_cast<long double>(std::numeric_limits<double>::max());
    if (change > maximum) {
        return std::numeric_limits<double>::max();
    }
    if (change < -maximum) {
        return -std::numeric_limits<double>::max();
    }
    return static_cast<double>(change);
}

}  // namespace

TrafficScenarioResult evaluateVolumeScenario(
    const Network& network,
    const std::string& origin,
    const std::string& destination,
    double volume_multiplier) {
    if (!std::isfinite(volume_multiplier) || volume_multiplier < 0.0) {
        throw std::invalid_argument(
            "traffic volume multiplier must be finite and non-negative");
    }

    TrafficScenarioResult result;
    result.volume_multiplier = volume_multiplier;
    result.baseline_route = network.shortestRoute(origin, destination);

    Network scenario_network;
    for (const Road& source_road : network.roads()) {
        Road scenario_road = source_road;
        const long double scaled_volume =
            static_cast<long double>(source_road.volume_vehicles_per_hour) *
            static_cast<long double>(volume_multiplier);
        if (!std::isfinite(scaled_volume) ||
            scaled_volume > static_cast<long double>(std::numeric_limits<double>::max())) {
            throw std::overflow_error(
                "scaled traffic volume exceeds the supported numeric range for road '" +
                source_road.id + "'");
        }
        scenario_road.volume_vehicles_per_hour =
            static_cast<double>(scaled_volume);
        scenario_network.addRoad(scenario_road);
    }

    result.scenario_route =
        scenario_network.shortestRoute(origin, destination);
    result.scenario_summary = scenario_network.summary();
    result.travel_time_change_minutes =
        result.scenario_route.travel_time_minutes -
        result.baseline_route.travel_time_minutes;
    result.travel_time_change_percent = percentageChange(
        result.baseline_route.travel_time_minutes,
        result.scenario_route.travel_time_minutes);
    return result;
}

}  // namespace inton
