#pragma once

#include <map>
#include <unordered_map>
#include <optional>
#include <vector>
#include <limits>
#include "order.hpp"
#include "price_level.hpp"
#include "side.hpp"

namespace lob {

struct Trade {
    OrderId buy_id;
    OrderId sell_id;
    Price price;
    Quantity qty;
    Timestamp ts;
};

// TODO: optimize cancel index memory (could use flat_map if sorted by price)
class OrderBook {
public:
    OrderBook() : next_order_id_(1), next_arrival_seq_(0) {}

    // Submit limit order, return trades and any remaining resting order ID
    std::pair<std::vector<Trade>, std::optional<OrderId>> submit_limit(Side side, Price price, Quantity qty) {
        std::vector<Trade> trades;
        Quantity remaining = qty;
        
        // Try to match against opposite side
        auto& opposite_levels = side == Side::Buy ? sell_levels_ : buy_levels_;
        
        if (!opposite_levels.empty()) {
            if (side == Side::Buy) {
                // Buy: match against lowest ask (ascending price order)
                for (auto it = opposite_levels.begin(); it != opposite_levels.end() && remaining > 0; ) {
                    if (it->first > price) break;  // can't match above limit
                    
                    Price match_price = it->first;
                    auto& level = it->second;
                    
                    // Fill from this level
                    auto [filled, fills] = level.fill(remaining);
                    
                    for (auto [fill_id, fill_qty] : fills) {
                        trades.push_back({fill_id, 0, match_price, fill_qty, 0});
                    }
                    
                    if (level.empty()) {
                        it = opposite_levels.erase(it);
                    } else {
                        ++it;
                    }
                    
                    remaining -= filled;
                }
            } else {
                // Sell: match against highest bid (descending price)
                // FIXME: proper reverse iterator erase (simplified for now)
                std::vector<Price> to_erase;
                for (auto it = opposite_levels.rbegin(); it != opposite_levels.rend() && remaining > 0; ++it) {
                    if (it->first < price) break;  // can't match below limit
                    
                    Price match_price = it->first;
                    auto& level = it->second;
                    
                    auto [filled, fills] = level.fill(remaining);
                    
                    for (auto [fill_id, fill_qty] : fills) {
                        trades.push_back({fill_id, 0, match_price, fill_qty, 0});
                    }
                    
                    if (level.empty()) {
                        to_erase.push_back(match_price);
                    }
                    
                    remaining -= filled;
                }
                
                // Erase empty levels
                for (Price p : to_erase) {
                    opposite_levels.erase(p);
                }
            }
        }
        
        std::optional<OrderId> resting_id;
        
        // Add remaining quantity to book if any
        if (remaining > 0) {
            OrderId id = next_order_id_++;
            Timestamp ts = 0;
            Order ord(id, side, price, remaining, ts, next_arrival_seq_++);
            
            auto& levels = side == Side::Buy ? buy_levels_ : sell_levels_;
            levels[price].add_order(ord);
            
            // Index for cancel - store price and side, find iterator when canceling
            OrderIndexEntry entry{side, price};
            // Find iterator for this order (search by ID since deque doesn't invalidate all iterators)
            auto& level = levels[price];
            auto it = level.end();
            --it;  // last order should be the one we just added
            entry.it = it;
            order_index_[id] = entry;
            
            resting_id = id;
            update_best(side);
        }
        
        return {trades, resting_id};
    }
    
    // Convenience: simpler API that returns just ID
    OrderId submit_limit_simple(Side side, Price price, Quantity qty) {
        auto [trades, resting_id] = submit_limit(side, price, qty);
        return resting_id.value_or(0);
    }

    std::pair<std::vector<Trade>, std::optional<OrderId>> submit_market(Side side, Quantity qty) {
        // Market order matches best available
        Price price = side == Side::Buy ? std::numeric_limits<Price>::max() 
                                         : std::numeric_limits<Price>::min();
        return submit_limit(side, price, qty);
    }

    bool cancel(OrderId id) {
        auto idx_it = order_index_.find(id);
        if (idx_it == order_index_.end()) {
            return false;
        }
        
        auto& entry = idx_it->second;
        auto& levels = entry.side == Side::Buy ? buy_levels_ : sell_levels_;
        
        // Find the order in the level by ID (iterators can be invalidated)
        auto& level = levels[entry.price];
        auto ord_it = level.begin();
        for (; ord_it != level.end(); ++ord_it) {
            if (ord_it->id == id) {
                break;
            }
        }
        if (ord_it != level.end()) {
            level.remove_order(ord_it);
        }
        
        if (level.empty()) {
            levels.erase(entry.price);
        }
        
        order_index_.erase(idx_it);
        update_best(entry.side);
        return true;
    }

    std::optional<Price> best_bid() const {
        if (buy_levels_.empty()) return std::nullopt;
        return buy_levels_.rbegin()->first;  // highest buy
    }

    std::optional<Price> best_ask() const {
        if (sell_levels_.empty()) return std::nullopt;
        return sell_levels_.begin()->first;  // lowest sell
    }

    Quantity depth_at(Side side, Price price) const {
        const auto& levels = side == Side::Buy ? buy_levels_ : sell_levels_;
        auto it = levels.find(price);
        if (it == levels.end()) return 0;
        return it->second.total_qty();
    }

    Quantity total_resting_qty(Side side) const {
        Quantity total = 0;
        const auto& levels = side == Side::Buy ? buy_levels_ : sell_levels_;
        for (const auto& [price, level] : levels) {
            total += level.total_qty();
        }
        return total;
    }

    bool empty() const {
        return buy_levels_.empty() && sell_levels_.empty();
    }

    const std::map<Price, PriceLevel>& buy_levels() const { return buy_levels_; }
    const std::map<Price, PriceLevel>& sell_levels() const { return sell_levels_; }

private:
    struct OrderIndexEntry {
        Side side;
        Price price;
        std::deque<Order>::iterator it;  // direct iterator into deque
    };

    std::map<Price, PriceLevel> buy_levels_;   // price sorted ascending
    std::map<Price, PriceLevel> sell_levels_;  // price sorted ascending
    
    std::unordered_map<OrderId, OrderIndexEntry> order_index_;
    
    OrderId next_order_id_;
    uint64_t next_arrival_seq_;

    void update_best(Side side) {
        // Best bid/ask updated lazily on access
        // Could cache here but keeping simple for now
    }
};

}

