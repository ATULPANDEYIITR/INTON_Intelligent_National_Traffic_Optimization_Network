#include "inton/analytics.hpp"
#include "inton/network.hpp"
#include "inton/scenario.hpp"

#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

void printUsage(std::ostream& output) {
    output << "INTON - Intelligent National Traffic Optimization Network\n\n"
           << "Usage:\n"
           << "  inton demo\n"
           << "  inton validate <roads.csv>\n"
           << "  inton analyze <roads.csv>\n"
           << "  inton insights <roads.csv> [top_n]\n"
           << "  inton route <roads.csv> <origin> <destination>\n"
           << "  inton compare <roads.csv> <scenario.csv> <origin> <destination>\n"
           << "  inton --help\n\n"
           << "CSV input is directed and must use the schemas documented in README.md.\n";
}

inton::Network makeDemoNetwork() {
    inton::Network network;
    network.addRoad({"R-AB", "A", "B", 4.0, 40.0, 1600.0, 1500.0, 20.0});
    network.addRoad({"R-AC", "A", "C", 3.5, 50.0, 1800.0, 600.0, 10.0});
    network.addRoad({"R-CB", "C", "B", 2.0, 30.0, 1000.0, 500.0, 15.0});
    network.addRoad({"R-BD", "B", "D", 2.0, 40.0, 1500.0, 1200.0, 20.0});
    network.addRoad({"R-CD", "C", "D", 4.0, 60.0, 2000.0, 400.0, 5.0});
    network.addRoad({"R-DE", "D", "E", 3.0, 50.0, 1800.0, 1300.0, 25.0});
    network.addRoad({"R-CE", "C", "E", 7.0, 60.0, 2200.0, 900.0, 10.0});
    network.addRoad({"R-BE", "B", "E", 6.0, 50.0, 1600.0, 700.0, 15.0});
    return network;
}

void printSummary(const inton::Network& network) {
    const inton::NetworkSummary summary = network.summary();
    std::cout << "Intersections: " << summary.intersections << '\n'
              << "Road segments: " << summary.road_segments << '\n'
              << "Road volume total (segment sum): " << std::fixed << std::setprecision(2)
              << summary.total_road_volume_vehicles_per_hour << " vehicles/hour\n"
              << "Maximum volume/capacity ratio: " << summary.maximum_volume_capacity_ratio << '\n'
              << "Segments at or above 0.85 V/C: " << summary.congested_road_segments << '\n';
}

void printRoute(const inton::RouteResult& route) {
    std::cout << "Intersections: ";
    for (std::size_t index = 0; index < route.intersections.size(); ++index) {
        if (index != 0) {
            std::cout << " -> ";
        }
        std::cout << route.intersections[index];
    }
    std::cout << "\nRoads: ";
    if (route.road_ids.empty()) {
        std::cout << "(none)";
    } else {
        for (std::size_t index = 0; index < route.road_ids.size(); ++index) {
            if (index != 0) {
                std::cout << " -> ";
            }
            std::cout << route.road_ids[index];
        }
    }
    std::cout << '\n' << std::fixed << std::setprecision(2)
              << "Distance: " << route.distance_km << " km\n"
              << "Estimated travel time: " << route.travel_time_minutes << " minutes\n";
}

void printAnalytics(const inton::NetworkAnalyticsReport& report) {
    std::cout << "INTON network performance insights\n"
              << "Road segments: " << report.road_segments << '\n'
              << std::fixed << std::setprecision(3)
              << "Average V/C ratio: " << report.average_volume_capacity_ratio << '\n'
              << "Median segment travel time: "
              << report.median_segment_travel_time_minutes << " minutes\n"
              << "P95 segment travel time: "
              << report.p95_segment_travel_time_minutes << " minutes\n"
              << "Sum of segment travel-time estimates: "
              << report.total_segment_travel_time_minutes << " minutes\n"
              << "Congestion bands: free-flow=" << report.free_flow_segments
              << ", moderate=" << report.moderate_segments
              << ", congested=" << report.congested_segments
              << ", oversaturated=" << report.oversaturated_segments << '\n'
              << "\nHighest-pressure road segments\n";
    if (report.highest_pressure_segments.empty()) {
        std::cout << "None\n";
        return;
    }
    for (const auto& road : report.highest_pressure_segments) {
        std::cout << "  " << road.road_id << "  " << road.from << " -> " << road.to
                  << "  V/C=" << road.volume_capacity_ratio
                  << "  travel_time=" << road.estimated_travel_time_minutes
                  << " min  band=" << inton::congestionBandName(road.band) << '\n';
    }
}

void printScenarioComparison(const std::string& scenario_name,
                             const inton::ScenarioComparison& comparison) {
    std::cout << "Scenario: " << scenario_name << "\n\n"
              << "Baseline route\n";
    printRoute(comparison.baseline_route);
    std::cout << "\nScenario route\n";
    if (comparison.scenario_route) {
        printRoute(*comparison.scenario_route);
        std::cout << std::fixed << std::setprecision(2)
                  << "\nTravel-time change: " << *comparison.travel_time_delta_minutes
                  << " minutes (" << *comparison.travel_time_change_percent << "%)\n"
                  << "Distance change: " << *comparison.distance_delta_km << " km\n";
    } else {
        std::cout << "NO DIRECTED ROUTE AVAILABLE AFTER SCENARIO ADJUSTMENTS\n";
    }
    std::cout << "Route changed: " << (comparison.route_changed ? "yes" : "no") << '\n';
}

int run(int argc, char** argv) {
    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        printUsage(std::cout);
        return 0;
    }
    if (argc == 1 || (argc == 2 && std::string(argv[1]) == "demo")) {
        const inton::Network network = makeDemoNetwork();
        std::cout << "INTON demonstration network\n";
        printSummary(network);
        std::cout << "\nCongestion-aware route A to E\n";
        printRoute(network.shortestRoute("A", "E"));
        return 0;
    }

    const std::string command = argv[1];
    if (command == "validate" && argc == 3) {
        const inton::Network network = inton::loadNetworkCsv(argv[2]);
        std::cout << "VALID: loaded " << network.roads().size() << " road segments from " << argv[2] << '\n';
        printSummary(network);
        return 0;
    }
    if (command == "analyze" && argc == 3) {
        const inton::Network network = inton::loadNetworkCsv(argv[2]);
        std::cout << "INTON network analysis\n";
        printSummary(network);
        const auto congested = network.congestedRoads();
        std::cout << "\nCongested road segments (V/C >= 0.85):\n";
        if (congested.empty()) {
            std::cout << "None\n";
        }
        for (const auto& entry : congested) {
            std::cout << "  " << entry.first.id << "  " << entry.first.from << " -> " << entry.first.to
                      << "  V/C=" << std::fixed << std::setprecision(2) << entry.second << '\n';
        }
        return 0;
    }
    if (command == "insights" && (argc == 3 || argc == 4)) {
        const inton::Network network = inton::loadNetworkCsv(argv[2]);
        std::size_t top_n = 5;
        if (argc == 4) {
            const std::string raw_count = argv[3];
            if (raw_count.empty() || raw_count.front() == '-') {
                throw std::invalid_argument("top_n must be a non-negative integer");
            }
            std::size_t consumed = 0;
            const unsigned long long parsed = std::stoull(raw_count, &consumed);
            if (consumed != raw_count.size() ||
                parsed > static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max())) {
                throw std::invalid_argument("top_n is outside the supported integer range");
            }
            top_n = static_cast<std::size_t>(parsed);
        }
        printAnalytics(inton::analyzeNetwork(network, top_n));
        return 0;
    }
    if (command == "route" && argc == 5) {
        const inton::Network network = inton::loadNetworkCsv(argv[2]);
        printRoute(network.shortestRoute(argv[3], argv[4]));
        return 0;
    }
    if (command == "compare" && argc == 6) {
        const inton::Network network = inton::loadNetworkCsv(argv[2]);
        const inton::TrafficScenario scenario = inton::loadScenarioCsv(argv[3]);
        const auto comparison = inton::compareScenario(network, scenario, argv[4], argv[5]);
        printScenarioComparison(scenario.name(), comparison);
        return 0;
    }

    printUsage(std::cerr);
    return 64;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 2;
    }
}
