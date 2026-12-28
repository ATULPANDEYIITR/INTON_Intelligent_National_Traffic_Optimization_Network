#pragma once

#include "inton/network.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace inton {

enum class CongestionBand {
    FreeFlow,
    Moderate,
    Congested,
    Oversaturated
};

struct RoadInsight {
    std::string road_id;
    std::string from;
    std::string to;
    double volume_capacity_ratio{};
    double estimated_travel_time_minutes{};
    CongestionBand band{CongestionBand::FreeFlow};
};

struct NetworkAnalyticsReport {
    std::size_t road_segments{};
    double average_volume_capacity_ratio{};
    double median_segment_travel_time_minutes{};
    double p95_segment_travel_time_minutes{};
    double total_segment_travel_time_minutes{};
    std::size_t free_flow_segments{};
    std::size_t moderate_segments{};
    std::size_t congested_segments{};
    std::size_t oversaturated_segments{};
    std::vector<RoadInsight> highest_pressure_segments;
};

NetworkAnalyticsReport analyzeNetwork(const Network& network, std::size_t top_n = 5);
const char* congestionBandName(CongestionBand band) noexcept;

}  // namespace inton
