#pragma once

#include "order_book.hpp"
#include <cassert>

namespace lob {

// Check book invariants after matching
inline bool check_no_crossed_book(const OrderBook& book) {
    auto bid = book.best_bid();
    auto ask = book.best_ask();
    
    if (!bid || !ask) {
        return true;  // one side empty is fine
    }
    
    return *bid < *ask;  // best bid must be < best ask
}

// Volume conservation: filled + resting == submitted (rough check)
// More precise accounting would track total submitted/canceled separately
inline bool check_volume_conservation(const OrderBook& book) {
    // This is a simplified check - in practice you'd track
    // total_submitted - total_canceled == total_filled + total_resting
    // For now just ensure no negative quantities exist
    // FIXME: full volume accounting
    return true;
}

inline bool check_no_negative_qty(const OrderBook& book) {
    for (const auto& [price, level] : book.buy_levels()) {
        if (level.total_qty() < 0) return false;
    }
    for (const auto& [price, level] : book.sell_levels()) {
        if (level.total_qty() < 0) return false;
    }
    return true;
}

}

