#include "inton/network.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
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
            throw std::runtime_error("line " + std::to_string(line_number) + ": unexpected character after closing quote");
        } else if (ch == '"') {
            throw std::runtime_error("line " + std::to_string(line_number) + ": quote must begin a CSV field");
        } else {
            field.push_back(ch);
        }
    }

    if (quoted) {
        throw std::runtime_error("line " + std::to_string(line_number) + ": unterminated quoted field");
    }
    fields.push_back(trim(field));
    return fields;
}

double parseNumber(const std::string& value, const std::string& column, std::size_t line_number) {
    try {
        std::size_t consumed = 0;
        const double parsed = std::stod(value, &consumed);
        if (consumed != value.size() || !std::isfinite(parsed)) {
            throw std::invalid_argument("invalid numeric value");
        }
        return parsed;
    } catch (const std::exception&) {
        throw std::runtime_error("line " + std::to_string(line_number) + ": column '" + column + "' must contain a finite number");
    }
}

const std::vector<std::string>& expectedHeaders() {
    static const std::vector<std::string> headers = {
        "id", "from", "to", "distance_km", "speed_kmh",
        "capacity_vehicles_per_hour", "volume_vehicles_per_hour", "signal_delay_seconds"
    };
    return headers;
}

}  // namespace

double volumeCapacityRatio(const Road& road) {
    if (!std::isfinite(road.capacity_vehicles_per_hour) || road.capacity_vehicles_per_hour <= 0.0 ||
        !std::isfinite(road.volume_vehicles_per_hour) || road.volume_vehicles_per_hour < 0.0) {
        throw std::invalid_argument("volume and capacity must be finite, with positive capacity and non-negative volume");
    }
    const long double ratio = static_cast<long double>(road.volume_vehicles_per_hour) /
                              static_cast<long double>(road.capacity_vehicles_per_hour);
    if (ratio > static_cast<long double>(std::numeric_limits<double>::max())) {
        return std::numeric_limits<double>::max();
    }
    return static_cast<double>(ratio);
}

double travelTimeMinutes(const Road& road) {
    if (!std::isfinite(road.distance_km) || road.distance_km <= 0.0 ||
        !std::isfinite(road.speed_kmh) || road.speed_kmh <= 0.0 ||
        !std::isfinite(road.signal_delay_seconds) || road.signal_delay_seconds < 0.0) {
        throw std::invalid_argument("distance and speed must be finite and positive; signal delay must be finite and non-negative");
    }
    // The cap keeps the BPR calculation finite for malformed or extreme traffic counts.
    const double ratio = std::min(volumeCapacityRatio(road), 1.0e6);
    const double free_flow_minutes = (road.distance_km / road.speed_kmh) * 60.0;
    const double congestion_factor = 1.0 + 0.15 * std::pow(ratio, 4.0);
    return free_flow_minutes * congestion_factor + (road.signal_delay_seconds / 60.0);
}

void Network::addRoad(const Road& road) {
    if (road.id.empty() || road.from.empty() || road.to.empty()) {
        throw std::invalid_argument("road id and endpoint identifiers must not be empty");
    }
    if (road.from == road.to) {
        throw std::invalid_argument("road '" + road.id + "' cannot connect an intersection to itself");
    }
    if (!std::isfinite(road.distance_km) || road.distance_km <= 0.0 ||
        !std::isfinite(road.speed_kmh) || road.speed_kmh <= 0.0 ||
        !std::isfinite(road.capacity_vehicles_per_hour) || road.capacity_vehicles_per_hour <= 0.0 ||
        !std::isfinite(road.volume_vehicles_per_hour) || road.volume_vehicles_per_hour < 0.0 ||
        !std::isfinite(road.signal_delay_seconds) || road.signal_delay_seconds < 0.0) {
        throw std::invalid_argument("road '" + road.id + "' has invalid numeric attributes");
    }
    if (road_ids_.count(road.id) != 0U) {
        throw std::invalid_argument("duplicate road id: " + road.id);
    }
    if (!std::isfinite(travelTimeMinutes(road))) {
        throw std::invalid_argument("road '" + road.id + "' produces a non-finite travel time");
    }

    const std::size_t index = roads_.size();
    roads_.push_back(road);
    road_ids_.insert(road.id);
    outgoing_[road.from].push_back(index);
    outgoing_.try_emplace(road.to);
}

bool Network::hasIntersection(const std::string& id) const {
    return outgoing_.find(id) != outgoing_.end();
}

const std::vector<Road>& Network::roads() const noexcept {
    return roads_;
}

NetworkSummary Network::summary(double congestion_threshold) const {
    if (!std::isfinite(congestion_threshold) || congestion_threshold < 0.0) {
        throw std::invalid_argument("congestion threshold must be a finite non-negative number");
    }

    NetworkSummary result;
    long double total_volume = 0.0L;
    result.intersections = outgoing_.size();
    result.road_segments = roads_.size();
    for (const Road& road : roads_) {
        const double ratio = volumeCapacityRatio(road);
        total_volume += static_cast<long double>(road.volume_vehicles_per_hour);
        result.maximum_volume_capacity_ratio = std::max(result.maximum_volume_capacity_ratio, ratio);
        if (ratio >= congestion_threshold) {
            ++result.congested_road_segments;
        }
    }
    result.total_road_volume_vehicles_per_hour = static_cast<double>(std::min(
        total_volume, static_cast<long double>(std::numeric_limits<double>::max())));
    return result;
}

std::vector<std::pair<Road, double>> Network::congestedRoads(double threshold) const {
    if (!std::isfinite(threshold) || threshold < 0.0) {
        throw std::invalid_argument("congestion threshold must be a finite non-negative number");
    }

    std::vector<std::pair<Road, double>> result;
    for (const Road& road : roads_) {
        const double ratio = volumeCapacityRatio(road);
        if (ratio >= threshold) {
            result.emplace_back(road, ratio);
        }
    }
    std::sort(result.begin(), result.end(), [](const auto& left, const auto& right) {
        if (left.second != right.second) {
            return left.second > right.second;
        }
        return left.first.id < right.first.id;
    });
    return result;
}

RouteResult Network::shortestRoute(const std::string& origin, const std::string& destination) const {
    if (!hasIntersection(origin)) {
        throw std::invalid_argument("unknown origin intersection: " + origin);
    }
    if (!hasIntersection(destination)) {
        throw std::invalid_argument("unknown destination intersection: " + destination);
    }
    if (origin == destination) {
        return {{origin}, {}, 0.0, 0.0};
    }

    using QueueEntry = std::pair<double, std::string>;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> pending;
    std::map<std::string, double> distance;
    std::map<std::string, std::size_t> previous_road;
    for (const auto& entry : outgoing_) {
        distance.emplace(entry.first, std::numeric_limits<double>::infinity());
    }
    distance[origin] = 0.0;
    pending.emplace(0.0, origin);

    while (!pending.empty()) {
        const auto [current_cost, current] = pending.top();
        pending.pop();
        if (current_cost > distance.at(current)) {
            continue;
        }
        if (current == destination) {
            break;
        }

        const auto adjacency = outgoing_.find(current);
        if (adjacency == outgoing_.end()) {
            continue;
        }
        for (const std::size_t road_index : adjacency->second) {
            const Road& road = roads_[road_index];
            const double candidate = current_cost + travelTimeMinutes(road);
            if (candidate < distance.at(road.to)) {
                distance[road.to] = candidate;
                previous_road[road.to] = road_index;
                pending.emplace(candidate, road.to);
            }
        }
    }

    if (!std::isfinite(distance.at(destination))) {
        throw std::runtime_error("no directed route exists from '" + origin + "' to '" + destination + "'");
    }

    RouteResult result;
    result.travel_time_minutes = distance.at(destination);
    std::string cursor = destination;
    result.intersections.push_back(cursor);
    while (cursor != origin) {
        const auto previous = previous_road.find(cursor);
        if (previous == previous_road.end()) {
            throw std::runtime_error("route reconstruction failed");
        }
        const Road& road = roads_[previous->second];
        result.road_ids.push_back(road.id);
        result.distance_km += road.distance_km;
        cursor = road.from;
        result.intersections.push_back(cursor);
    }
    std::reverse(result.intersections.begin(), result.intersections.end());
    std::reverse(result.road_ids.begin(), result.road_ids.end());
    return result;
}

Network loadNetworkCsv(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("cannot open roads CSV file: " + path);
    }

    std::string line;
    std::size_t line_number = 0;
    bool header_read = false;
    Network network;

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
            if (fields != expectedHeaders()) {
                throw std::runtime_error("line " + std::to_string(line_number) + ": CSV headers do not match the required schema");
            }
            header_read = true;
            continue;
        }
        if (fields.size() != expectedHeaders().size()) {
            throw std::runtime_error("line " + std::to_string(line_number) + ": expected 8 columns, found " + std::to_string(fields.size()));
        }

        Road road;
        road.id = fields[0];
        road.from = fields[1];
        road.to = fields[2];
        road.distance_km = parseNumber(fields[3], "distance_km", line_number);
        road.speed_kmh = parseNumber(fields[4], "speed_kmh", line_number);
        road.capacity_vehicles_per_hour = parseNumber(fields[5], "capacity_vehicles_per_hour", line_number);
        road.volume_vehicles_per_hour = parseNumber(fields[6], "volume_vehicles_per_hour", line_number);
        road.signal_delay_seconds = parseNumber(fields[7], "signal_delay_seconds", line_number);
        try {
            network.addRoad(road);
        } catch (const std::exception& error) {
            throw std::runtime_error("line " + std::to_string(line_number) + ": " + error.what());
        }
    }

    if (!header_read) {
        throw std::runtime_error("roads CSV file is empty or has no header: " + path);
    }
    if (network.roads().empty()) {
        throw std::runtime_error("roads CSV file contains no road records: " + path);
    }
    return network;
}

}  // namespace inton
