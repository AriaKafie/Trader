
#include "config.h"

#include <cmath>
#include <string>
#include <sstream>

#include "types.h"

bool Config::parse(int argc, char *argv[]) {

    std::stringstream ss;

    for (int i = 1; i < argc; i++)
        ss << argv[i] << ' ';
    
    std::string side_arg;
    double window_seconds;
    int max_order_i64;
    
    // Extract mandatory arguments
    if (!(ss >> symbol
             >> side_arg
             >> max_order_i64
             >> window_seconds
             >> market_ip
             >> market_port
             >> order_ip
             >> order_port)) {

        return false;
    }

    // Extract an optional final argument
    // into mode (e.g. "bench", "debug")
    ss >> mode;

    // Reject args if:
    // Symbol is too long
    // Side is invalid
    // Window is too small
    // Max order is negative
    bool invalid = (symbol.size() > MAX_SYMBOL_SIZE)
                || (side_arg != "B" && side_arg != "S")
                || (window_seconds < 1e-9)
                || (max_order_i64 < 0);

    if (invalid)
        return false;
    
    // Convert window from seconds to nanoseconds,
    // allowing fractional-second window durations
    window_ns = static_cast<uint64_t>(std::round(window_seconds * 1e9));

    max_order = static_cast<uint32_t>(max_order_i64);

    side = side_arg == "B" ? OrderSide::BUY : OrderSide::SELL;

    return true;
}

