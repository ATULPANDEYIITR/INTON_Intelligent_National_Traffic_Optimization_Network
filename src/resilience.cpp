#include "inton/resilience.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace inton {
namespace {

double percentageIncrease(double baseline, double alternative) {
    if (baseline <= 0.0) {
        return 0.0;
    }
    const long double percentage =
        (static_cast<long double>(alternative) - static_cast<long double>(baseline)) *
        100.0L / static_cast<long double>(baseline);
    if (percentage <= 0.0L) {
        return 0.0;
    }
    return static_cast<double>(std::min(
        percentage,
        static_cast<long double>(std::numeric_limits<double>::max())));
}

void orderImpacts(std::vector<RoadFailureImpact>& impacts) {
    std::sort(impacts.begin(), impacts.end(), [](const auto& left, const auto& right) {
        if (left.route_available != right.route_available) {
            return !left.route_available;
        }
        if (left.delay_minutes != right.delay_minutes) {
            return left.delay_minutes > right.delay_minutes;
        }
        return left.failed_road_id < right.failed_road_id;
    });
}

}  // namespace

NetworkResilienceReport analyzeSingleRoadFailures(
    const Network& network,
    const std::string& origin,
    const std::string& destination) {
    NetworkResilienceReport report;
    report.baseline_route = network.shortestRoute(origin, destination);
    report.evaluated_road_failures = network.roads().size();
    report.failures.reserve(report.evaluated_road_failures);

    for (const Road& failed_road : network.roads()) {
        RoadFailureImpact impact;
        impact.failed_road_id = failed_road.id;
        impact.baseline_travel_time_minutes = report.baseline_route.travel_time_minutes;

        if (origin == destination) {
            impact.route_available = true;
            impact.alternative_route = report.baseline_route;
            impact.alternative_travel_time_minutes = report.baseline_route.travel_time_minutes;
            report.failures.push_back(std::move(impact));
            continue;
        }

        Network remaining_network;
        for (const Road& road : network.roads()) {
            if (road.id != failed_road.id) {
                remaining_network.addRoad(road);
            }
        }

        try {
            impact.alternative_route = remaining_network.shortestRoute(origin, destination);
            impact.route_available = true;
            impact.alternative_travel_time_minutes =
                impact.alternative_route.travel_time_minutes;
            impact.delay_minutes = std::max(
                0.0,
                impact.alternative_travel_time_minutes -
                    impact.baseline_travel_time_minutes);
            impact.delay_percent = percentageIncrease(
                impact.baseline_travel_time_minutes,
                impact.alternative_travel_time_minutes);
        } catch (const std::exception&) {
            // Removing a road can also remove an otherwise isolated endpoint.
            // Both cases mean that this outage leaves no usable route.
            impact.route_available = false;
            ++report.disconnected_failures;
        }

        report.failures.push_back(std::move(impact));
    }

    orderImpacts(report.failures);
    return report;
}

}  // namespace inton
