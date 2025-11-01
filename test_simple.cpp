#include "include/lob/order_book.hpp"
#include <iostream>
using namespace lob;

int main() {
    OrderBook book;
    book.submit_limit_simple(Side::Buy, 10000, 100);
    std::cout << "OK\n";
    return 0;
}
