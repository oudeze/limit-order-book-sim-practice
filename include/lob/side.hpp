#pragma once

namespace lob {

enum class Side {
    Buy,
    Sell
};

inline Side opposite(Side s) {
    return s == Side::Buy ? Side::Sell : Side::Buy;
}

inline const char* to_string(Side s) {
    return s == Side::Buy ? "Buy" : "Sell";
}

}

