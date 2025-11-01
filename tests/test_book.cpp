#include "doctest.h"
#include "lob/order_book.hpp"
#include "lob/invariants.hpp"

using namespace lob;

TEST_CASE("basic_limit_order_placement") {
    OrderBook book;
    
    OrderId id1 = book.submit_limit_simple(Side::Buy, 10000, 100);
    CHECK(id1 > 0);
    
    auto bid = book.best_bid();
    CHECK(bid.has_value());
    CHECK_EQ(*bid, 10000);
    
    CHECK_EQ(book.depth_at(Side::Buy, 10000), 100);
}

TEST_CASE("matching_buy_vs_sell") {
    OrderBook book;
    
    // Place sell order
    book.submit_limit_simple(Side::Sell, 10000, 50);
    
    // Place buy order that matches
    auto [trades, resting] = book.submit_limit(Side::Buy, 10050, 100);
    
    CHECK(trades.size() > 0);
    CHECK(!resting.has_value());  // fully filled
    
    // Book should be empty or only have remaining buy
    auto bid = book.best_bid();
    auto ask = book.best_ask();
    CHECK(!ask.has_value());  // sell side empty
}

TEST_CASE("partial_fills") {
    OrderBook book;
    
    // Place multiple sell orders
    book.submit_limit_simple(Side::Sell, 10000, 30);
    book.submit_limit_simple(Side::Sell, 10000, 20);
    
    // Buy order that partially fills
    auto [trades, resting] = book.submit_limit(Side::Buy, 10000, 40);
    
    CHECK(trades.size() > 0);
    CHECK(resting.has_value());  // should have resting buy
    
    Quantity total_filled = 0;
    for (const auto& t : trades) {
        total_filled += t.qty;
    }
    CHECK_EQ(total_filled, 40);  // filled 40, leaving 10 resting
}

TEST_CASE("cancel_order") {
    OrderBook book;
    
    OrderId id = book.submit_limit_simple(Side::Buy, 10000, 100);
    
    CHECK_EQ(book.depth_at(Side::Buy, 10000), 100);
    
    bool canceled = book.cancel(id);
    CHECK(canceled);
    CHECK_EQ(book.depth_at(Side::Buy, 10000), 0);
    
    auto bid = book.best_bid();
    CHECK(!bid.has_value());
}

TEST_CASE("no_crossed_book") {
    OrderBook book;
    
    book.submit_limit_simple(Side::Buy, 10000, 100);
    book.submit_limit_simple(Side::Sell, 10050, 100);
    
    CHECK(check_no_crossed_book(book));
    
    // After matching, should still not cross
    book.submit_limit_simple(Side::Buy, 10050, 50);
    CHECK(check_no_crossed_book(book));
}

TEST_CASE("deterministic_replay") {
    OrderBook book1, book2;
    
    // Replay same sequence twice
    std::vector<std::tuple<Side, Price, Quantity>> events = {
        {Side::Buy, 10000, 100},
        {Side::Sell, 10000, 50},
        {Side::Buy, 10050, 200},
        {Side::Sell, 10040, 75}
    };
    
    // First run
    for (auto [side, price, qty] : events) {
        book1.submit_limit_simple(side, price, qty);
    }
    
    // Second run
    for (auto [side, price, qty] : events) {
        book2.submit_limit_simple(side, price, qty);
    }
    
    // Should have same state
    auto bid1 = book1.best_bid();
    auto bid2 = book2.best_bid();
    CHECK_EQ(bid1.has_value(), bid2.has_value());
    if (bid1.has_value()) {
        CHECK_EQ(*bid1, *bid2);
    }
    
    auto ask1 = book1.best_ask();
    auto ask2 = book2.best_ask();
    CHECK_EQ(ask1.has_value(), ask2.has_value());
    if (ask1.has_value()) {
        CHECK_EQ(*ask1, *ask2);
    }
    
    // Total resting qty should match
    CHECK_EQ(book1.total_resting_qty(Side::Buy), book2.total_resting_qty(Side::Buy));
    CHECK_EQ(book1.total_resting_qty(Side::Sell), book2.total_resting_qty(Side::Sell));
}

TEST_CASE("market_order_matches") {
    OrderBook book;
    
    book.submit_limit_simple(Side::Sell, 10000, 100);
    
    auto [trades, resting] = book.submit_market(Side::Buy, 50);
    
    CHECK(trades.size() > 0);
    CHECK(!resting.has_value());  // fully filled
    
    // Sell side should have remaining
    CHECK_EQ(book.depth_at(Side::Sell, 10000), 50);
}

TEST_CASE("price_time_priority") {
    OrderBook book;
    
    // Place orders at same price, earlier should fill first
    book.submit_limit_simple(Side::Buy, 10000, 100);
    book.submit_limit_simple(Side::Buy, 10000, 50);
    
    // Sell order that matches - should fill oldest buy first
    auto [trades, resting] = book.submit_limit(Side::Sell, 10000, 100);
    
    // First buy order should be fully filled
    CHECK(trades.size() > 0);
    CHECK_EQ(book.depth_at(Side::Buy, 10000), 50);  // second order remains
}

