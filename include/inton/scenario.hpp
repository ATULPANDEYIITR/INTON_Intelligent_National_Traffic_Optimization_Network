#pragma once

#include "inton/network.hpp"

#include <map>
#include <optional>
#include <string>

namespace inton {

struct RoadAdjustment {
    bool closed{false};
    double volume_multiplier{1.0};
    double speed_multiplier{1.0};
    double additional_delay_seconds{0.0};
};

class TrafficScenario {
public:
    explicit TrafficScenario(std::string name);

    const std::string& name() const noexcept;
    const std::map<std::string, RoadAdjustment>& adjustments() const noexcept;
    void setRoadAdjustment(const std::string& road_id, const RoadAdjustment& adjustment);

private:
    std::string name_;
    std::map<std::string, RoadAdjustment> adjustments_;
};

struct ScenarioComparison {
    RouteResult baseline_route;
    std::optional<RouteResult> scenario_route;
    std::optional<double> travel_time_delta_minutes;
    std::optional<double> travel_time_change_percent;
    std::optional<double> distance_delta_km;
    bool route_changed{false};
};

TrafficScenario loadScenarioCsv(const std::string& path);
ScenarioComparison compareScenario(
    const Network& network,
    const TrafficScenario& scenario,
    const std::string& origin,
    const std::string& destination
);

}  // namespace inton
