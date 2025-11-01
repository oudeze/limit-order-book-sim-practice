#pragma once

#include <cstdint>
#include "side.hpp"

namespace lob {

using OrderId = uint64_t;
using Price = int64_t;  // ticks or fixed-point
using Quantity = int64_t;
using Timestamp = uint64_t;  // microseconds

struct Order {
    OrderId id;
    Side side;
    Price price;
    Quantity qty;
    Timestamp ts;
    uint64_t arrival_seq;  // for time priority

    Order() = default;
    Order(OrderId id, Side s, Price p, Quantity q, Timestamp t, uint64_t seq)
        : id(id), side(s), price(p), qty(q), ts(t), arrival_seq(seq) {}
};

}

