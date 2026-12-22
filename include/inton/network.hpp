#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace inton {

struct Road {
    std::string id;
    std::string from;
    std::string to;
    double distance_km{};
    double speed_kmh{};
    double capacity_vehicles_per_hour{};
    double volume_vehicles_per_hour{};
    double signal_delay_seconds{};
};

struct RouteResult {
    std::vector<std::string> intersections;
    std::vector<std::string> road_ids;
    double distance_km{};
    double travel_time_minutes{};
};

struct NetworkSummary {
    std::size_t intersections{};
    std::size_t road_segments{};
    std::size_t congested_road_segments{};
    double total_road_volume_vehicles_per_hour{};
    double maximum_volume_capacity_ratio{};
};

class Network {
public:
    void addRoad(const Road& road);
    bool hasIntersection(const std::string& id) const;
    const std::vector<Road>& roads() const noexcept;
    NetworkSummary summary(double congestion_threshold = 0.85) const;
    std::vector<std::pair<Road, double>> congestedRoads(double threshold = 0.85) const;
    RouteResult shortestRoute(const std::string& origin, const std::string& destination) const;

private:
    std::vector<Road> roads_;
    std::map<std::string, std::vector<std::size_t>> outgoing_;
    std::unordered_set<std::string> road_ids_;
};

Network loadNetworkCsv(const std::string& path);
double volumeCapacityRatio(const Road& road);
double travelTimeMinutes(const Road& road);

}  // namespace inton
