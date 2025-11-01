#pragma once

#include <deque>
#include <vector>
#include "order.hpp"

namespace lob {

// FIFO queue of resting orders at a single price level
class PriceLevel {
public:
    using Iterator = std::deque<Order>::iterator;

    void add_order(const Order& ord) {
        orders_.push_back(ord);
    }

    // Remove order by iterator (for cancel)
    void remove_order(Iterator it) {
        orders_.erase(it);
    }

    bool empty() const { return orders_.empty(); }
    
    Quantity total_qty() const {
        Quantity total = 0;
        for (const auto& o : orders_) {
            total += o.qty;
        }
        return total;
    }

    const Order& front() const { return orders_.front(); }
    
    // Fill up to qty from front orders, return (total_filled, vector of (order_id, fill_qty))
    std::pair<Quantity, std::vector<std::pair<OrderId, Quantity>>> fill(Quantity qty) {
        Quantity remaining = qty;
        std::vector<std::pair<OrderId, Quantity>> fills;
        
        while (remaining > 0 && !orders_.empty()) {
            auto& front_order = orders_.front();
            Quantity fill_qty = std::min(remaining, front_order.qty);
            remaining -= fill_qty;
            front_order.qty -= fill_qty;
            
            fills.push_back({front_order.id, fill_qty});
            
            if (front_order.qty == 0) {
                orders_.pop_front();
            }
        }
        return {qty - remaining, fills};  // (actual filled, fills list)
    }

    Iterator begin() { return orders_.begin(); }
    Iterator end() { return orders_.end(); }
    
    std::deque<Order>::const_iterator begin() const { return orders_.begin(); }
    std::deque<Order>::const_iterator end() const { return orders_.end(); }

private:
    std::deque<Order> orders_;
};

}

