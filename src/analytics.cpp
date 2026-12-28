#include "inton/analytics.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace inton {
namespace {

CongestionBand classify(double ratio) noexcept {
    if (ratio < 0.60) {
        return CongestionBand::FreeFlow;
    }
    if (ratio < 0.85) {
        return CongestionBand::Moderate;
    }
    if (ratio < 1.0) {
        return CongestionBand::Congested;
    }
    return CongestionBand::Oversaturated;
}

double medianOfSorted(const std::vector<double>& sorted) {
    if (sorted.empty()) {
        return 0.0;
    }
    const std::size_t middle = sorted.size() / 2;
    if (sorted.size() % 2U != 0U) {
        return sorted[middle];
    }
    const double lower = sorted[middle - 1];
    const double upper = sorted[middle];
    return lower + (upper - lower) / 2.0;
}

}  // namespace

const char* congestionBandName(CongestionBand band) noexcept {
    switch (band) {
        case CongestionBand::FreeFlow:
            return "free-flow";
        case CongestionBand::Moderate:
            return "moderate";
        case CongestionBand::Congested:
            return "congested";
        case CongestionBand::Oversaturated:
            return "oversaturated";
    }
    return "unknown";
}

NetworkAnalyticsReport analyzeNetwork(const Network& network, std::size_t top_n) {
    NetworkAnalyticsReport report;
    report.road_segments = network.roads().size();
    if (report.road_segments == 0U) {
        return report;
    }

    std::vector<double> travel_times;
    travel_times.reserve(report.road_segments);
    report.highest_pressure_segments.reserve(report.road_segments);

    long double total_segment_time = 0.0L;
    double running_average_ratio = 0.0;

    for (std::size_t index = 0; index < network.roads().size(); ++index) {
        const Road& road = network.roads()[index];
        const double ratio = volumeCapacityRatio(road);
        const double travel_time = travelTimeMinutes(road);
        const CongestionBand band = classify(ratio);

        running_average_ratio +=
            (ratio - running_average_ratio) / static_cast<double>(index + 1U);
        travel_times.push_back(travel_time);
        total_segment_time += static_cast<long double>(travel_time);
        report.highest_pressure_segments.push_back(
            {road.id, road.from, road.to, ratio, travel_time, band});

        switch (band) {
            case CongestionBand::FreeFlow:
                ++report.free_flow_segments;
                break;
            case CongestionBand::Moderate:
                ++report.moderate_segments;
                break;
            case CongestionBand::Congested:
                ++report.congested_segments;
                break;
            case CongestionBand::Oversaturated:
                ++report.oversaturated_segments;
                break;
        }
    }

    report.average_volume_capacity_ratio = running_average_ratio;
    std::sort(travel_times.begin(), travel_times.end());
    report.median_segment_travel_time_minutes = medianOfSorted(travel_times);
    const std::size_t p95_index = static_cast<std::size_t>(
        std::ceil(0.95 * static_cast<double>(travel_times.size()))) - 1U;
    report.p95_segment_travel_time_minutes = travel_times[p95_index];

    const long double maximum =
        static_cast<long double>(std::numeric_limits<double>::max());
    report.total_segment_travel_time_minutes =
        static_cast<double>(std::min(total_segment_time, maximum));

    std::sort(report.highest_pressure_segments.begin(),
              report.highest_pressure_segments.end(),
              [](const RoadInsight& left, const RoadInsight& right) {
                  if (left.volume_capacity_ratio != right.volume_capacity_ratio) {
                      return left.volume_capacity_ratio > right.volume_capacity_ratio;
                  }
                  if (left.estimated_travel_time_minutes !=
                      right.estimated_travel_time_minutes) {
                      return left.estimated_travel_time_minutes >
                             right.estimated_travel_time_minutes;
                  }
                  return left.road_id < right.road_id;
              });
    if (report.highest_pressure_segments.size() > top_n) {
        report.highest_pressure_segments.resize(top_n);
    }
    return report;
}

}  // namespace inton
