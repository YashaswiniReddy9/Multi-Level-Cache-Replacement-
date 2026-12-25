#include "Simulator.h"
#include "TraceGenerator.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <chrono>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

using StringMap = std::vector<std::pair<std::string, std::string>>;

std::string trim(std::string value) {
    const char* whitespace = " \t\r\n";
    value.erase(0, value.find_first_not_of(whitespace));
    if (value == std::string(value.size(), '\0')) return {};
    value.erase(value.find_last_not_of(whitespace) + 1);
    return value;
}

std::string json_escape(const std::string& value) {
    std::ostringstream out;
    for (unsigned char c : value) {
        switch (c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (c < 32) out << "\\u" << std::hex << std::setw(4)
                            << std::setfill('0') << static_cast<int>(c)
                            << std::dec << std::setfill(' ');
            else out << static_cast<char>(c);
        }
    }
    return out.str();
}

std::string json_string(const std::string& value) {
    return "\"" + json_escape(value) + "\"";
}

std::string extract_string(const std::string& json, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    std::size_t pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos = json.find(':', pos);
    if (pos == std::string::npos) return {};
    pos++;
    while (pos < json.size() && std::isspace(static_cast<unsigned char>(json[pos]))) pos++;
    if (pos >= json.size()) return {};
    if (json[pos] == '"') {
        pos++;
        std::string result;
        while (pos < json.size()) {
            if (json[pos] == '\\' && pos + 1 < json.size()) {
                pos++;
                char escaped = json[pos];
                if (escaped == 'n') result += '\n';
                else if (escaped == 'r') result += '\r';
                else if (escaped == 't') result += '\t';
                else result += escaped;
            } else if (json[pos] == '"') {
                break;
            } else {
                result += json[pos];
            }
            pos++;
        }
        return result;
    }
    std::size_t end = pos;
    while (end < json.size() && !std::isspace(static_cast<unsigned char>(json[end])) &&
           json[end] != ',' && json[end] != '}') end++;
    return json.substr(pos, end - pos);
}

std::string extract_string(const std::string& json, const std::string& key,
                           const std::string& fallback) {
    const std::string value = extract_string(json, key);
    return value.empty() ? fallback : value;
}

std::size_t extract_size(const std::string& json, const std::string& key,
                         std::size_t fallback = 0) {
    const std::string value = extract_string(json, key);
    if (value.empty()) return fallback;
    try { return std::stoull(value); } catch (...) { return fallback; }
}

double extract_double(const std::string& json, const std::string& key,
                      double fallback = 0.0) {
    const std::string value = extract_string(json, key);
    if (value.empty()) return fallback;
    try { return std::stod(value); } catch (...) { return fallback; }
}

std::uint64_t extract_uint(const std::string& json, const std::string& key,
                           std::uint64_t fallback = 0) {
    const std::string value = extract_string(json, key);
    if (value.empty()) return fallback;
    try { return std::stoull(value); } catch (...) { return fallback; }
}

bool extract_bool(const std::string& json, const std::string& key,
                  bool fallback = false) {
    const std::string value = extract_string(json, key);
    if (value.empty()) return fallback;
    return value == "true" || value == "1";
}

std::string mode_name(CacheMode mode) {
    return mode == CacheMode::Inclusive ? "inclusive" : "exclusive";
}

std::string metrics_json(const Metrics& metrics) {
    double hit_ratio = metrics.total_requests
        ? static_cast<double>(metrics.l1.hits + metrics.l2.hits) / metrics.total_requests
        : 0.0;
    double average = metrics.total_requests
        ? static_cast<double>(metrics.simulated_cost) / metrics.total_requests
        : 0.0;
    std::ostringstream json;
    json << std::setprecision(12)
         << "{\"totalRequests\":" << metrics.total_requests
         << ",\"readOperations\":" << metrics.read_operations
         << ",\"writeOperations\":" << metrics.write_operations
         << ",\"l1Hits\":" << metrics.l1.hits
         << ",\"l1Misses\":" << metrics.l1.misses
         << ",\"l2Hits\":" << metrics.l2.hits
         << ",\"l2Misses\":" << metrics.l2.misses
         << ",\"mainMemoryAccesses\":" << metrics.main_memory_accesses
         << ",\"overallHits\":" << metrics.l1.hits + metrics.l2.hits
         << ",\"overallMisses\":" << metrics.main_memory_accesses
         << ",\"hitRatio\":" << hit_ratio
         << ",\"missRatio\":" << (1.0 - hit_ratio)
         << ",\"l1Evictions\":" << metrics.l1_evictions
         << ",\"l2Evictions\":" << metrics.l2_evictions
         << ",\"invalidations\":" << metrics.invalidations
         << ",\"promotions\":" << metrics.promotions
         << ",\"simulatedCost\":" << metrics.simulated_cost
         << ",\"averageAccessCost\":" << average << '}';
    return json.str();
}

std::string cache_json(const std::vector<CacheEntry>& entries) {
    std::ostringstream json;
    json << '[';
    bool first = true;
    for (const CacheEntry& entry : entries) {
        if (!first) json << ',';
        first = false;
        json << "{\"blockId\":" << entry.block_id
             << ",\"priority\":" << entry.priority
             << ",\"frequency\":" << entry.frequency
             << ",\"lastUsed\":" << entry.last_used
             << ",\"dirty\":" << (entry.dirty ? "true" : "false") << '}';
    }
    json << ']';
    return json.str();
}

std::string step_json(const StepResult& result) {
    std::ostringstream json;
    json << "{\"request\":{\"blockId\":" << result.request.block_id
         << ",\"operation\":\"" << result.request.operation << "\""
         << ",\"priority\":" << result.request.priority
         << ",\"timestamp\":" << result.request.timestamp << '}'
         << ",\"status\":" << json_string(result.status)
         << ",\"level\":" << json_string(result.level)
         << ",\"evictedIds\":[";
    for (std::size_t i = 0; i < result.evicted_ids.size(); ++i) {
        if (i) json << ',';
        json << result.evicted_ids[i];
    }
    json << "],\"l1\":" << cache_json(result.l1_snapshot)
         << ",\"l2\":" << cache_json(result.l2_snapshot) << '}';
    return json.str();
}

std::string response_json(const std::string& status, int code,
                          const std::string& body) {
    std::ostringstream response;
    response << "HTTP/1.1 " << code << ' ' << status << "\r\n"
             << "Content-Type: application/json\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Access-Control-Allow-Headers: Content-Type\r\n"
             << "Access-Control-Allow-Methods: GET,POST,OPTIONS\r\n"
             << "Connection: close\r\n"
             << "Content-Length: " << body.size() << "\r\n\r\n" << body;
    return response.str();
}

std::string response_file(const std::string& path,
                          const std::string& content_type) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return response_json("Not Found", 404,
                                    "{\"error\":\"File not found\"}");
    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string body = buffer.str();
    std::ostringstream response;
    response << "HTTP/1.1 200 OK\r\n"
             << "Content-Type: " << content_type << "\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Connection: close\r\n"
             << "Content-Length: " << body.size() << "\r\n\r\n" << body;
    return response.str();
}

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
};

HttpRequest parse_http(const std::string& message) {
    HttpRequest request;
    std::istringstream input(message);
    std::string line;
    std::getline(input, line);
    std::istringstream head(line);
    head >> request.method;
    std::string target;
    head >> target;
    request.path = target.substr(0, target.find('?'));
    const std::string marker = "\r\n\r\n";
    std::size_t position = message.find(marker);
    if (position != std::string::npos) {
        request.body = message.substr(position + marker.size());
    }
    return request;
}

std::string csv_error(const std::string& message) {
    return response_json("Bad Request", 400,
                         "{\"error\":" + json_string(message) + "}");
}

SimulationConfig parse_config(const std::string& json,
                              const SimulationConfig& fallback) {
    SimulationConfig config = fallback;
    config.l1_capacity = extract_size(json, "l1Capacity", config.l1_capacity);
    config.l2_capacity = extract_size(json, "l2Capacity", config.l2_capacity);
    config.l1_policy = policy_from_string(extract_string(json, "l1Policy",
                                                        policy_name(config.l1_policy)));
    config.l2_policy = policy_from_string(extract_string(json, "l2Policy",
                                                        policy_name(config.l2_policy)));
    const std::string mode = extract_string(json, "mode",
                                            mode_name(config.mode));
    config.mode = (mode == "exclusive") ? CacheMode::Exclusive : CacheMode::Inclusive;
    config.l1_cost = extract_uint(json, "l1Cost", config.l1_cost);
    config.l2_cost = extract_uint(json, "l2Cost", config.l2_cost);
    config.memory_cost = extract_uint(json, "memoryCost", config.memory_cost);
    config.write_cost = extract_uint(json, "writeCost", config.write_cost);
    return config;
}

void send_all(SOCKET socket, const std::string& response) {
    std::size_t sent = 0;
    while (sent < response.size()) {
        int count = ::send(socket, response.data() + sent,
                           static_cast<int>(response.size() - sent), 0);
        if (count <= 0) break;
        sent += count;
    }
}

} // namespace

int main(int argc, char** argv) {
    std::string host = "127.0.0.1";
    int port = 8080;
    if (argc >= 2) port = std::stoi(argv[1]);

#ifdef _WIN32
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 1;
#endif

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == static_cast<SOCKET>(-1)) {
        std::cerr << "Could not create server socket\n";
        return 1;
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr(host.c_str());
    address.sin_port = htons(static_cast<unsigned short>(port));
    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 ||
        listen(server, 16) != 0) {
        std::cerr << "Could not listen on " << host << ':' << port << '\n';
        return 1;
    }

    Simulator simulator;
    simulator.configure(SimulationConfig{});
    std::vector<TraceRequest> current_trace =
        TraceGenerator::generate(TraceKind::Locality, 100, 128, 0.1, 10, 2026);
    simulator.load_trace(current_trace);
    std::vector<TraceRequest> imported_trace;

    std::cout << "Multi-Level Cache Simulator listening on http://"
              << host << ':' << port << '\n';

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == static_cast<SOCKET>(-1)) continue;
        char buffer[65536];
        std::string request_text;
        int received = recv(client, buffer, sizeof(buffer) - 1, 0);
        if (received > 0) {
            buffer[received] = '\0';
            request_text = buffer;
            HttpRequest http = parse_http(request_text);
            std::string response;
            try {
                if (http.method == "OPTIONS") {
                    response = response_json("OK", 200, "{}");
                } else if (http.method == "GET" &&
                           (http.path == "/" || http.path == "/index.html")) {
                    response = response_file("frontend/index.html", "text/html");
                } else if (http.method == "GET" && http.path.rfind("/frontend/", 0) == 0) {
                    std::string relative = http.path.substr(1);
                    std::string type = "text/plain";
                    if (relative.size() >= 5 &&
                        relative.compare(relative.size() - 5, 5, ".html") == 0)
                        type = "text/html";
                    else if (relative.size() >= 4 &&
                             relative.compare(relative.size() - 4, 4, ".css") == 0)
                        type = "text/css";
                    else if (relative.size() >= 3 &&
                             relative.compare(relative.size() - 3, 3, ".js") == 0)
                        type = "application/javascript";
                    response = response_file(relative, type);
                } else if (http.method == "GET" && http.path.rfind("/pages/", 0) == 0) {
                    response = response_file("frontend" + http.path, "text/html");
                } else if (http.method == "GET" && http.path == "/api/simulation/status") {
                    std::string json = "{\"running\":" +
                        std::string(simulator.running() ? "true" : "false") +
                        ",\"paused\":" + (simulator.paused() ? "true" : "false") +
                        ",\"complete\":" + (simulator.complete() ? "true" : "false") +
                        ",\"position\":" + std::to_string(simulator.position()) +
                        ",\"traceLength\":" + std::to_string(current_trace.size()) + '}';
                    response = response_json("OK", 200, json);
                } else if (http.method == "GET" && http.path == "/api/simulation/metrics") {
                    response = response_json("OK", 200, metrics_json(simulator.metrics()));
                } else if (http.method == "GET" && http.path == "/api/cache/l1") {
                    response = response_json("OK", 200,
                                             cache_json(simulator.l1_snapshot()));
                } else if (http.method == "GET" && http.path == "/api/cache/l2") {
                    response = response_json("OK", 200,
                                             cache_json(simulator.l2_snapshot()));
                } else if (http.method == "POST" && http.path == "/api/simulation/config") {
                    SimulationConfig config = parse_config(http.body, simulator.config());
                    simulator.configure(config);
                    if (!current_trace.empty()) simulator.load_trace(current_trace);
                    response = response_json("OK", 200,
                        "{\"configured\":true,\"mode\":" +
                        json_string(mode_name(config.mode)) + "}");
                } else if (http.method == "POST" && http.path == "/api/simulation/start") {
                    if (extract_bool(http.body, "defaultTrace", false) ||
                        current_trace.empty()) {
                        current_trace = TraceGenerator::generate(
                            TraceKind::Locality, 100, 128, 0.1, 10, 2026);
                    }
                    simulator.load_trace(current_trace);
                    simulator.start();
                    response = response_json("OK", 200,
                                             "{\"started\":true}");
                } else if (http.method == "POST" && http.path == "/api/simulation/step") {
                    bool stepped = simulator.step();
                    if (!stepped) {
                        response = response_json("Conflict", 409,
                            "{\"error\":\"Simulation is paused, stopped, or complete\"}");
                    } else {
                        response = response_json("OK", 200, step_json(simulator.last_result()));
                    }
                } else if (http.method == "POST" && http.path == "/api/simulation/pause") {
                    simulator.pause();
                    response = response_json("OK", 200, "{\"paused\":true}");
                } else if (http.method == "POST" && http.path == "/api/simulation/resume") {
                    simulator.resume();
                    response = response_json("OK", 200, "{\"resumed\":true}");
                } else if (http.method == "POST" && http.path == "/api/simulation/reset") {
                    simulator.reset();
                    response = response_json("OK", 200, "{\"reset\":true}");
                } else if (http.method == "POST" &&
                           http.path == "/api/simulation/invalidate") {
                    std::string block_text;
                    std::size_t block_key = http.body.find("\"blockId\"");
                    if (block_key != std::string::npos) {
                        std::size_t colon = http.body.find(':', block_key);
                        if (colon != std::string::npos) {
                            std::size_t pos = colon + 1;
                            while (pos < http.body.size() &&
                                   std::isspace(static_cast<unsigned char>(http.body[pos]))) pos++;
                            while (pos < http.body.size() &&
                                   std::isdigit(static_cast<unsigned char>(http.body[pos]))) {
                                block_text += http.body[pos++];
                            }
                        }
                    }
                    if (block_text.empty()) {
                        for (char ch : http.body) {
                            if (std::isdigit(static_cast<unsigned char>(ch))) {
                                block_text += ch;
                            } else if (!block_text.empty()) {
                                break;
                            }
                        }
                    }
                    if (block_text.empty()) {
                        throw std::invalid_argument("blockId must be a non-negative integer");
                    }
                    int block_id = 0;
                    try {
                        std::size_t used = 0;
                        long long parsed = std::stoll(block_text, &used);
                        if (used != block_text.size() || parsed < 0 ||
                            parsed > std::numeric_limits<int>::max()) {
                            throw std::out_of_range("blockId");
                        }
                        block_id = static_cast<int>(parsed);
                    } catch (const std::exception&) {
                        throw std::invalid_argument("blockId must be a non-negative integer");
                    }
                    bool removed = simulator.invalidate(block_id);
                    response = response_json("OK", 200,
                        "{\"invalidated\":" +
                        std::string(removed ? "true" : "false") + '}');
                } else if (http.method == "POST" && http.path == "/api/trace/generate") {
                    TraceKind kind = TraceKind::Locality;
                    std::string kind_text = extract_string(http.body, "kind", "locality");
                    kind = TraceGenerator::kind_from_string(kind_text);
                    std::size_t count = extract_size(http.body, "count", 100);
                    int range = static_cast<int>(extract_size(http.body, "addressRange", 128));
                    double write_ratio = extract_double(http.body, "writeRatio", 0.1);
                    int priority_max = static_cast<int>(extract_size(http.body,
                                                                      "priorityMax", 10));
                    std::uint32_t seed = static_cast<std::uint32_t>(
                        extract_size(http.body, "seed", 2026));
                    current_trace = TraceGenerator::generate(
                        kind, count, range, write_ratio, priority_max, seed);
                    imported_trace = current_trace;
                    simulator.load_trace(current_trace);
                    response = response_json("OK", 200,
                        "{\"generated\":true,\"count\":" +
                        std::to_string(current_trace.size()) + "}");
                } else if (http.method == "POST" && http.path == "/api/trace/import") {
                    std::string csv = extract_string(http.body, "csv");
                    if (csv.empty()) {
                        std::size_t csv_key = http.body.find("\"csv\"");
                        if (csv_key != std::string::npos) {
                            std::size_t colon = http.body.find(':', csv_key);
                            if (colon != std::string::npos) {
                                std::size_t pos = colon + 1;
                                while (pos < http.body.size() &&
                                       std::isspace(static_cast<unsigned char>(http.body[pos]))) pos++;
                                if (pos < http.body.size() && http.body[pos] == '"') {
                                    pos++;
                                    while (pos < http.body.size()) {
                                        if (http.body[pos] == '\\' && pos + 1 < http.body.size()) {
                                            char escaped = http.body[pos + 1];
                                            if (escaped == 'n') csv += '\n';
                                            else if (escaped == 'r') csv += '\r';
                                            else if (escaped == 't') csv += '\t';
                                            else csv += escaped;
                                            pos += 2;
                                        } else if (http.body[pos] == '"') {
                                            break;
                                        } else {
                                            csv += http.body[pos++];
                                        }
                                    }
                                }
                            }
                        } else if (http.body.find_first_of('{') != 0) {
                            csv = http.body;
                        }
                    }
                    auto imported = TraceGenerator::import_csv(csv);
                    if (imported.empty()) throw std::invalid_argument("CSV contains no requests");
                    current_trace = imported;
                    imported_trace = imported;
                    simulator.load_trace(current_trace);
                    response = response_json("OK", 200,
                        "{\"imported\":true,\"count\":" +
                        std::to_string(imported.size()) + "}");
                } else if (http.method == "GET" &&
                           http.path == "/api/trace/export") {
                    std::string csv = TraceGenerator::export_csv(current_trace);
                    std::ostringstream out;
                    out << "HTTP/1.1 200 OK\r\n"
                        << "Content-Type: text/csv\r\n"
                        << "Content-Disposition: attachment; filename=trace.csv\r\n"
                        << "Access-Control-Allow-Origin: *\r\n"
                        << "Connection: close\r\n"
                        << "Content-Length: " << csv.size() << "\r\n\r\n" << csv;
                    response = out.str();
                } else if (http.method == "GET" &&
                           http.path == "/api/algorithms/compare") {
                    std::ostringstream json;
                    json << '[';
                    ReplacementPolicy policies[] = {
                        ReplacementPolicy::LRU,
                        ReplacementPolicy::LFU,
                        ReplacementPolicy::Priority
                    };
                    bool first = true;
                    for (ReplacementPolicy policy : policies) {
                        for (CacheMode mode : {CacheMode::Inclusive, CacheMode::Exclusive}) {
                            SimulationConfig config = simulator.config();
                            config.l1_policy = policy;
                            config.l2_policy = policy;
                            config.mode = mode;
                            Simulator comparison;
                            try {
                                comparison.configure(config);
                                comparison.load_trace(current_trace);
                                comparison.start();
                                auto started = std::chrono::steady_clock::now();
                                while (comparison.step()) {}
                                auto elapsed = std::chrono::duration<double, std::milli>(
                                    std::chrono::steady_clock::now() - started).count();
                                const Metrics& metrics = comparison.metrics();
                                if (!first) json << ',';
                                first = false;
                                double hit = metrics.total_requests
                                    ? static_cast<double>(metrics.l1.hits + metrics.l2.hits)
                                      / metrics.total_requests : 0.0;
                                double average = metrics.total_requests
                                    ? static_cast<double>(metrics.simulated_cost) /
                                      metrics.total_requests : 0.0;
                                json << "{\"policy\":" << json_string(policy_name(policy))
                                     << ",\"mode\":" << json_string(mode_name(mode))
                                     << ",\"hitRatio\":" << hit
                                     << ",\"missRatio\":" << (1.0 - hit)
                                     << ",\"evictions\":" <<
                                        (metrics.l1_evictions + metrics.l2_evictions)
                                     << ",\"averageAccessCost\":" << average
                                     << ",\"executionTimeMs\":" << elapsed << '}';
                            } catch (const std::exception& error) {
                                throw std::invalid_argument(error.what());
                            }
                        }
                    }
                    json << ']';
                    response = response_json("OK", 200, json.str());
                } else if (http.method == "GET" &&
                           http.path.rfind("/api/report/export", 0) == 0) {
                    if (http.path == "/api/report/export/csv") {
                        const Metrics& metrics = simulator.metrics();
                        std::ostringstream csv;
                        csv << "metric,value\n"
                            << "totalRequests," << metrics.total_requests << '\n'
                            << "l1Hits," << metrics.l1.hits << '\n'
                            << "l1Misses," << metrics.l1.misses << '\n'
                            << "l2Hits," << metrics.l2.hits << '\n'
                            << "l2Misses," << metrics.l2.misses << '\n'
                            << "mainMemoryAccesses," << metrics.main_memory_accesses << '\n'
                            << "l1Evictions," << metrics.l1_evictions << '\n'
                            << "l2Evictions," << metrics.l2_evictions << '\n'
                            << "invalidations," << metrics.invalidations << '\n'
                            << "simulatedCost," << metrics.simulated_cost << '\n';
                        std::string body = csv.str();
                        std::ostringstream out;
                        out << "HTTP/1.1 200 OK\r\n"
                            << "Content-Type: text/csv\r\n"
                            << "Content-Disposition: attachment; filename=simulation_report.csv\r\n"
                            << "Access-Control-Allow-Origin: *\r\n"
                            << "Connection: close\r\n"
                            << "Content-Length: " << body.size() << "\r\n\r\n" << body;
                        response = out.str();
                    } else {
                    std::string report =
                        "{\"configuration\":" +
                        std::string("{\"l1Capacity\":") +
                        std::to_string(simulator.config().l1_capacity) +
                        ",\"l2Capacity\":" +
                        std::to_string(simulator.config().l2_capacity) +
                        ",\"l1Policy\":" + json_string(policy_name(simulator.config().l1_policy)) +
                        ",\"l2Policy\":" + json_string(policy_name(simulator.config().l2_policy)) +
                        ",\"mode\":" + json_string(mode_name(simulator.config().mode)) +
                        "},\"metrics\":" + metrics_json(simulator.metrics()) + '}';
                    response = response_json("OK", 200, report);
                    }
                } else {
                    response = response_json("Not Found", 404,
                                             "{\"error\":\"Endpoint not found\"}");
                }
            } catch (const std::exception& error) {
                response = csv_error(error.what());
            }
            send_all(client, response);
        }
#ifdef _WIN32
        closesocket(client);
#else
        close(client);
#endif
    }

#ifdef _WIN32
    closesocket(server);
    WSACleanup();
#else
    close(server);
#endif
    return 0;
}
