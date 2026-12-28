#include "inton/scenario.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <queue>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace inton {
namespace {

std::string trim(const std::string& value) {
    const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
    if (first == value.end()) {
        return {};
    }
    const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    }).base();
    return std::string(first, last);
}

std::vector<std::string> parseCsvRow(const std::string& line, std::size_t line_number) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;
    bool quote_closed = false;

    for (std::size_t index = 0; index < line.size(); ++index) {
        const char ch = line[index];
        if (quoted) {
            if (ch == '"') {
                if (index + 1 < line.size() && line[index + 1] == '"') {
                    field.push_back('"');
                    ++index;
                } else {
                    quoted = false;
                    quote_closed = true;
                }
            } else {
                field.push_back(ch);
            }
        } else if (ch == ',') {
            fields.push_back(trim(field));
            field.clear();
            quote_closed = false;
        } else if (ch == '"' && field.empty() && !quote_closed) {
            quoted = true;
        } else if (quote_closed && std::isspace(static_cast<unsigned char>(ch)) == 0) {
            throw std::runtime_error("line " + std::to_string(line_number) +
                                     ": unexpected character after closing quote");
        } else if (ch == '"') {
            throw std::runtime_error("line " + std::to_string(line_number) +
                                     ": quote must begin a CSV field");
        } else {
            field.push_back(ch);
        }
    }

    if (quoted) {
        throw std::runtime_error("line " + std::to_string(line_number) +
                                 ": unterminated quoted field");
    }
    fields.push_back(trim(field));
    return fields;
}

double parseFiniteNumber(const std::string& value, const std::string& column,
                         std::size_t line_number) {
    try {
        std::size_t consumed = 0;
        const double parsed = std::stod(value, &consumed);
        if (consumed != value.size() || !std::isfinite(parsed)) {
            throw std::invalid_argument("invalid number");
        }
        return parsed;
    } catch (const std::exception&) {
        throw std::runtime_error("line " + std::to_string(line_number) + ": column '" +
                                 column + "' must contain a finite number");
    }
}

bool parseBoolean(const std::string& value, std::size_t line_number) {
    std::string normalized = value;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    if (normalized == "true" || normalized == "1") {
        return true;
    }
    if (normalized == "false" || normalized == "0") {
        return false;
    }
    throw std::runtime_error("line " + std::to_string(line_number) +
                             ": 'closed' must be true, false, 1, or 0");
}

std::string scenarioNameFromPath(const std::string& path) {
    const std::size_t separator = path.find_last_of("/\\");
    const std::size_t start = separator == std::string::npos ? 0 : separator + 1;
    const std::size_t extension = path.find_last_of('.');
    const std::size_t end = extension == std::string::npos || extension < start
                                ? path.size()
                                : extension;
    const std::string name = path.substr(start, end - start);
    return name.empty() ? path : name;
}

bool isReachable(const Network& network, const std::string& origin,
                 const std::string& destination) {
    if (origin == destination) {
        return true;
    }

    std::unordered_map<std::string, std::vector<std::string>> outgoing;
    for (const Road& road : network.roads()) {
        outgoing[road.from].push_back(road.to);
    }

    std::queue<std::string> pending;
    std::unordered_set<std::string> visited;
    pending.push(origin);
    visited.insert(origin);

    while (!pending.empty()) {
        const std::string current = pending.front();
        pending.pop();
        const auto adjacent = outgoing.find(current);
        if (adjacent == outgoing.end()) {
            continue;
        }
        for (const std::string& next : adjacent->second) {
            if (next == destination) {
                return true;
            }
            if (visited.insert(next).second) {
                pending.push(next);
            }
        }
    }
    return false;
}

}  // namespace

TrafficScenario::TrafficScenario(std::string name) : name_(trim(name)) {
    if (name_.empty()) {
        throw std::invalid_argument("scenario name must not be empty");
    }
}

const std::string& TrafficScenario::name() const noexcept {
    return name_;
}

const std::map<std::string, RoadAdjustment>& TrafficScenario::adjustments() const noexcept {
    return adjustments_;
}

void TrafficScenario::setRoadAdjustment(const std::string& road_id,
                                        const RoadAdjustment& adjustment) {
    const std::string normalized_id = trim(road_id);
    if (normalized_id.empty()) {
        throw std::invalid_argument("scenario road id must not be empty");
    }
    if (!std::isfinite(adjustment.volume_multiplier) || adjustment.volume_multiplier < 0.0) {
        throw std::invalid_argument("volume multiplier must be finite and non-negative");
    }
    if (!std::isfinite(adjustment.speed_multiplier) || adjustment.speed_multiplier <= 0.0) {
        throw std::invalid_argument("speed multiplier must be finite and greater than zero");
    }
    if (!std::isfinite(adjustment.additional_delay_seconds) ||
        adjustment.additional_delay_seconds < 0.0) {
        throw std::invalid_argument("additional delay must be finite and non-negative");
    }
    if (!adjustments_.emplace(normalized_id, adjustment).second) {
        throw std::invalid_argument("duplicate scenario road id: " + normalized_id);
    }
}

TrafficScenario loadScenarioCsv(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("cannot open scenario CSV file: " + path);
    }

    const std::vector<std::string> expected_headers = {
        "road_id", "closed", "volume_multiplier", "speed_multiplier",
        "additional_delay_seconds"
    };
    TrafficScenario scenario(scenarioNameFromPath(path));
    std::string line;
    std::size_t line_number = 0;
    bool header_read = false;
    std::size_t record_count = 0;

    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }
        if (!header_read && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }

        const std::vector<std::string> fields = parseCsvRow(line, line_number);
        if (!header_read) {
            if (fields != expected_headers) {
                throw std::runtime_error("line " + std::to_string(line_number) +
                                         ": scenario CSV headers do not match the required schema");
            }
            header_read = true;
            continue;
        }
        if (fields.size() != expected_headers.size()) {
            throw std::runtime_error("line " + std::to_string(line_number) +
                                     ": expected 5 scenario columns, found " +
                                     std::to_string(fields.size()));
        }

        RoadAdjustment adjustment;
        adjustment.closed = parseBoolean(fields[1], line_number);
        adjustment.volume_multiplier =
            parseFiniteNumber(fields[2], "volume_multiplier", line_number);
        adjustment.speed_multiplier =
            parseFiniteNumber(fields[3], "speed_multiplier", line_number);
        adjustment.additional_delay_seconds =
            parseFiniteNumber(fields[4], "additional_delay_seconds", line_number);
        try {
            scenario.setRoadAdjustment(fields[0], adjustment);
        } catch (const std::exception& error) {
            throw std::runtime_error("line " + std::to_string(line_number) + ": " + error.what());
        }
        ++record_count;
    }

    if (!header_read) {
        throw std::runtime_error("scenario CSV file is empty or has no header: " + path);
    }
    if (record_count == 0) {
        throw std::runtime_error("scenario CSV file contains no road adjustments: " + path);
    }
    return scenario;
}

ScenarioComparison compareScenario(const Network& network, const TrafficScenario& scenario,
                                   const std::string& origin,
                                   const std::string& destination) {
    ScenarioComparison result;
    result.baseline_route = network.shortestRoute(origin, destination);

    std::unordered_set<std::string> known_road_ids;
    for (const Road& road : network.roads()) {
        known_road_ids.insert(road.id);
    }
    for (const auto& entry : scenario.adjustments()) {
        if (known_road_ids.count(entry.first) == 0U) {
            throw std::invalid_argument("scenario references unknown road id: " + entry.first);
        }
    }

    if (origin == destination) {
        result.scenario_route = result.baseline_route;
        result.travel_time_delta_minutes = 0.0;
        result.travel_time_change_percent = 0.0;
        result.distance_delta_km = 0.0;
        return result;
    }

    Network adjusted_network;
    for (const Road& original : network.roads()) {
        const auto adjustment_it = scenario.adjustments().find(original.id);
        if (adjustment_it == scenario.adjustments().end()) {
            adjusted_network.addRoad(original);
            continue;
        }

        const RoadAdjustment& adjustment = adjustment_it->second;
        if (adjustment.closed) {
            continue;
        }

        Road modified = original;
        modified.volume_vehicles_per_hour *= adjustment.volume_multiplier;
        modified.speed_kmh *= adjustment.speed_multiplier;
        modified.signal_delay_seconds += adjustment.additional_delay_seconds;
        adjusted_network.addRoad(modified);
    }

    if (!isReachable(adjusted_network, origin, destination)) {
        result.route_changed = true;
        return result;
    }

    result.scenario_route = adjusted_network.shortestRoute(origin, destination);
    result.travel_time_delta_minutes =
        result.scenario_route->travel_time_minutes - result.baseline_route.travel_time_minutes;
    result.travel_time_change_percent =
        result.baseline_route.travel_time_minutes == 0.0
            ? 0.0
            : (*result.travel_time_delta_minutes / result.baseline_route.travel_time_minutes) * 100.0;
    result.distance_delta_km =
        result.scenario_route->distance_km - result.baseline_route.distance_km;
    result.route_changed = result.scenario_route->road_ids != result.baseline_route.road_ids;
    return result;
}

}  // namespace inton
