#include "lob/order_book.hpp"
#include "lob/side.hpp"
#include "lob/spsc_ring.hpp"
#include "lob/clock.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <thread>
#include <chrono>

#ifdef LOB_PROFILE
#include <chrono>
#include <vector>
#endif

enum class EventType {
    Limit,
    Market,
    Cancel
};

struct Event {
    uint64_t ts;
    EventType type;
    std::string symbol;  // ignored
    lob::Side side;
    lob::Price price;
    lob::Quantity qty;
    lob::OrderId client_oid;
};

// Parse CSV line: ts,event_type,symbol,side,price,qty,client_oid
Event parse_event(const std::string& line) {
    Event evt;
    std::stringstream ss(line);
    std::string token;
    
    std::getline(ss, token, ',');
    evt.ts = std::stoull(token);
    
    std::getline(ss, token, ',');
    if (token == "limit" || token == "Limit") {
        evt.type = EventType::Limit;
    } else if (token == "market" || token == "Market") {
        evt.type = EventType::Market;
    } else {
        evt.type = EventType::Cancel;
    }
    
    std::getline(ss, evt.symbol, ',');
    
    std::getline(ss, token, ',');
    evt.side = (token == "buy" || token == "Buy") ? lob::Side::Buy : lob::Side::Sell;
    
    std::getline(ss, token, ',');
    evt.price = std::stoll(token);
    
    std::getline(ss, token, ',');
    evt.qty = std::stoll(token);
    
    std::getline(ss, token, ',');
    evt.client_oid = std::stoull(token);
    
    return evt;
}

using namespace lob;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <events.csv>\n";
        return 1;
    }
    
    std::ifstream file(argv[1]);
    if (!file) {
        std::cerr << "Failed to open " << argv[1] << "\n";
        return 1;
    }
    
    // Load events
    std::vector<Event> events;
    std::string line;
    std::getline(file, line);  // skip header if present
    
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        events.push_back(parse_event(line));
    }
    
    std::cout << "Loaded " << events.size() << " events\n";
    
    // Order book
    lob::OrderBook book;
    std::unordered_map<lob::OrderId, lob::OrderId> client_to_internal;
    
    // Process events directly (SPSC queue skipped - Event contains std::string)
    lob::LatencyTimer total_timer;
    
#ifdef LOB_PROFILE
    std::vector<uint64_t> latencies;
    latencies.reserve(events.size());
#endif
    
    uint64_t processed = 0;
    uint64_t trades = 0;
    
    for (const auto& evt : events) {
#ifdef LOB_PROFILE
        lob::LatencyTimer event_timer;
#endif
        processed++;
        
        switch (evt.type) {
                case EventType::Limit: {
                    auto [fills, resting_id] = book.submit_limit(evt.side, evt.price, evt.qty);
                    trades += fills.size();
                    if (resting_id) {
                        client_to_internal[evt.client_oid] = *resting_id;
                    }
                    break;
                }
                case EventType::Market: {
                    auto [fills, resting_id] = book.submit_market(evt.side, evt.qty);
                    trades += fills.size();
                    if (resting_id) {
                        client_to_internal[evt.client_oid] = *resting_id;
                    }
                    break;
                }
                case EventType::Cancel: {
                    auto it = client_to_internal.find(evt.client_oid);
                    if (it != client_to_internal.end()) {
                        book.cancel(it->second);
                        client_to_internal.erase(it);
                    }
                    break;
                }
        }
        
#ifdef LOB_PROFILE
        latencies.push_back(event_timer.elapsed_us());
#endif
    }
    
    uint64_t elapsed_us = total_timer.elapsed_us();
    double elapsed_sec = elapsed_us / 1e6;
    double orders_per_sec = processed / elapsed_sec;
    
    std::cout << "Processed: " << processed << " events\n";
    std::cout << "Trades: " << trades << "\n";
    std::cout << "Elapsed: " << elapsed_sec << " seconds\n";
    std::cout << "Throughput: " << orders_per_sec / 1e6 << "M orders/sec\n";
    
#ifdef LOB_PROFILE
    if (!latencies.empty()) {
        std::sort(latencies.begin(), latencies.end());
        uint64_t p50 = latencies[latencies.size() / 2];
        uint64_t p95 = latencies[latencies.size() * 95 / 100];
        uint64_t p99 = latencies[latencies.size() * 99 / 100];
        uint64_t mean = 0;
        for (auto l : latencies) mean += l;
        mean /= latencies.size();
        
        std::cout << "Latency (us): mean=" << mean << " p50=" << p50 
                  << " p95=" << p95 << " p99=" << p99 << "\n";
    }
#endif
    
    return 0;
}

