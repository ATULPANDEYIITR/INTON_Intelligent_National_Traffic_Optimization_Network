#include "inton/network.hpp"
#include "inton/resilience.hpp"
#include "inton/scenario.hpp"
#include "inton/topology.hpp"

#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void printUsage(std::ostream& output) {
    output << "INTON - Intelligent National Traffic Optimization Network\n\n"
           << "Usage:\n"
           << "  inton demo\n"
           << "  inton validate <roads.csv>\n"
           << "  inton analyze <roads.csv>\n"
           << "  inton route <roads.csv> <origin> <destination>\n"
           << "  inton resilience <roads.csv> <origin> <destination>\n"
           << "  inton scenario <roads.csv> <origin> <destination> <volume-multiplier>\n"
           << "  inton topology <roads.csv>\n"
           << "  inton --help\n\n"
           << "CSV input is directed and must use the schema documented in README.md.\n";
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

double parseMultiplier(const std::string& raw_value) {
    std::size_t consumed = 0;
    double value = 0.0;
    try {
        value = std::stod(raw_value, &consumed);
    } catch (const std::exception&) {
        throw std::invalid_argument("volume multiplier must be a finite number");
    }
    if (consumed != raw_value.size()) {
        throw std::invalid_argument("volume multiplier must be a finite number");
    }
    return value;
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

void printComponentSizes(
    const std::string& label,
    const std::vector<std::size_t>& sizes) {
    std::cout << label << ": ";
    if (sizes.empty()) {
        std::cout << "(none)";
    } else {
        for (std::size_t index = 0; index < sizes.size(); ++index) {
            if (index != 0) {
                std::cout << ", ";
            }
            std::cout << sizes[index];
        }
    }
    std::cout << '\n';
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
    if (command == "route" && argc == 5) {
        const inton::Network network = inton::loadNetworkCsv(argv[2]);
        printRoute(network.shortestRoute(argv[3], argv[4]));
        return 0;
    }
    if (command == "resilience" && argc == 5) {
        const inton::Network network = inton::loadNetworkCsv(argv[2]);
        const inton::NetworkResilienceReport report =
            inton::analyzeSingleRoadFailures(network, argv[3], argv[4]);
        std::cout << "INTON single-road failure analysis\n"
                  << "Baseline route:\n";
        printRoute(report.baseline_route);
        std::cout << "\nEvaluated road outages: " << report.evaluated_road_failures << '\n'
                  << "Outages with no remaining route: " << report.disconnected_failures << '\n';
        for (const auto& impact : report.failures) {
            std::cout << "\nRoad outage: " << impact.failed_road_id << " | ";
            if (!impact.route_available) {
                std::cout << "DISCONNECTED\n";
                continue;
            }
            std::cout << "delay " << std::fixed << std::setprecision(2)
                      << impact.delay_minutes << " min (" << impact.delay_percent << "%)\n";
            std::cout << "  Alternative roads: ";
            if (impact.alternative_route.road_ids.empty()) {
                std::cout << "(none)";
            } else {
                for (std::size_t index = 0; index < impact.alternative_route.road_ids.size(); ++index) {
                    if (index != 0) {
                        std::cout << " -> ";
                    }
                    std::cout << impact.alternative_route.road_ids[index];
                }
            }
            std::cout << '\n';
        }
        return 0;
    }
    if (command == "scenario" && argc == 6) {
        const inton::Network network = inton::loadNetworkCsv(argv[2]);
        const double multiplier = parseMultiplier(argv[5]);
        const inton::TrafficScenarioResult result =
            inton::evaluateVolumeScenario(network, argv[3], argv[4], multiplier);
        std::cout << "INTON static traffic-volume sensitivity scenario\n"
                  << "Volume multiplier: " << std::fixed << std::setprecision(2)
                  << result.volume_multiplier << "x\n"
                  << "Baseline travel time: " << result.baseline_route.travel_time_minutes << " minutes\n"
                  << "Scenario travel time: " << result.scenario_route.travel_time_minutes << " minutes\n"
                  << "Travel-time change: " << result.travel_time_change_minutes << " minutes ("
                  << result.travel_time_change_percent << "%)\n"
                  << "Scenario maximum V/C: "
                  << result.scenario_summary.maximum_volume_capacity_ratio << '\n'
                  << "Scenario congested segments: "
                  << result.scenario_summary.congested_road_segments << '\n'
                  << "Scenario route:\n";
        printRoute(result.scenario_route);
        return 0;
    }
    if (command == "topology" && argc == 3) {
        const inton::Network network = inton::loadNetworkCsv(argv[2]);
        const inton::NetworkTopologyReport report = inton::analyzeTopology(network);
        std::cout << "INTON directed network topology\n"
                  << "Intersections: " << report.intersections << '\n'
                  << "Directed road segments: " << report.road_segments << '\n'
                  << "Weakly connected components: " << report.weakly_connected_components << '\n'
                  << "Largest weak component: " << report.largest_weak_component_intersections << " intersections\n"
                  << "Strongly connected components: " << report.strongly_connected_components << '\n'
                  << "Source intersections (in-degree 0): " << report.source_intersections << '\n'
                  << "Sink intersections (out-degree 0): " << report.sink_intersections << '\n'
                  << "Isolated intersections: " << report.isolated_intersections << '\n';
        printComponentSizes("Weak component sizes", report.weak_component_sizes);
        printComponentSizes("Strong component sizes", report.strong_component_sizes);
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
