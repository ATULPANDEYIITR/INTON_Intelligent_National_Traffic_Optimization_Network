#include "inton/analytics.hpp"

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

void testCongestionBandsAndStatistics() {
    inton::Network network;
    network.addRoad({"R-FREE", "A", "B", 1.0, 60.0, 100.0, 40.0, 0.0});
    network.addRoad({"R-MOD", "B", "C", 1.0, 60.0, 100.0, 70.0, 0.0});
    network.addRoad({"R-CONG", "C", "D", 1.0, 60.0, 100.0, 90.0, 0.0});
    network.addRoad({"R-OVER", "D", "E", 1.0, 60.0, 100.0, 120.0, 0.0});

    const auto report = inton::analyzeNetwork(network, 2);
    require(report.road_segments == 4, "analytics should count every road segment");
    require(report.free_flow_segments == 1, "free-flow band count should be one");
    require(report.moderate_segments == 1, "moderate band count should be one");
    require(report.congested_segments == 1, "congested band count should be one");
    require(report.oversaturated_segments == 1, "oversaturated band count should be one");
    require(std::abs(report.average_volume_capacity_ratio - 0.8) < 1e-9,
            "average V/C ratio should be 0.8");
    require(std::abs(report.median_segment_travel_time_minutes - 1.067215) < 1e-5,
            "median segment travel time should use the middle pair");
    require(report.p95_segment_travel_time_minutes > report.median_segment_travel_time_minutes,
            "p95 travel time should be at least the median");
    require(report.highest_pressure_segments.size() == 2,
            "top-N bottleneck selection should respect the requested size");
    require(report.highest_pressure_segments.front().road_id == "R-OVER",
            "bottlenecks should be ranked by descending V/C ratio");
    require(report.highest_pressure_segments.back().road_id == "R-CONG",
            "second bottleneck should have the next-highest V/C ratio");
}

void testEmptyNetworkAndZeroTopN() {
    inton::Network empty;
    const auto empty_report = inton::analyzeNetwork(empty);
    require(empty_report.road_segments == 0, "empty network should report zero roads");
    require(empty_report.p95_segment_travel_time_minutes == 0.0,
            "empty network percentiles should be zero");

    inton::Network network;
    network.addRoad({"R-1", "A", "B", 1.0, 60.0, 100.0, 90.0, 0.0});
    const auto report = inton::analyzeNetwork(network, 0);
    require(report.highest_pressure_segments.empty(),
            "top-N zero should return no bottleneck entries");
    require(report.road_segments == 1,
            "top-N filtering must not change aggregate statistics");
}

}  // namespace

int main() {
    try {
        testCongestionBandsAndStatistics();
        testEmptyNetworkAndZeroTopN();
        std::cout << "All INTON analytics tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }
}
