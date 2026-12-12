
#include "vwap.h"

#include <cmath>

#include "types.h"

bool VWAPCalculator::has_value() const {
    return has_value_flag;
}

bool VWAPCalculator::late(uint64_t timestamp) const {
    return timestamp < window_begin;
}

bool VWAPCalculator::beats_vwap(uint32_t price, OrderSide side) const {

    double price_f64 = static_cast<double>(price);

    return side == OrderSide::BUY ? price_f64 < value
                                  : price_f64 > value;
}

void VWAPCalculator::advance_window(uint64_t time) {

    // Only update vwap if we encountered
    // any trades during this last window
    if (q > 0) {
        value = pq / q;
        has_value_flag = true;
    }
    
    pq = 0;
    q = 0;

    // Advance the window by multiple lengths if necessary
    const uint64_t elapsed = (time - window_begin) / window_size;
    window_begin += elapsed * window_size;
}

void VWAPCalculator::add_trade(const Trade& trade) {

    const uint64_t time     = trade.timestamp;
    const uint64_t quantity = static_cast<uint64_t>(trade.quantity);
    const uint64_t price    = static_cast<uint64_t>(trade.price);

    // The first trade marks the beginning of a window
    if (window_begin == NO_TIME_STAMP)
        window_begin = time;

    // Ignore late market events
    else if (late(time))
        return;

    else if (time >= window_begin + window_size)
        advance_window(time);

    pq += price * quantity;
    q += quantity;
}

// Use quotes to possibly update our current window
// and/or vwap price if the timestamp requires it
void VWAPCalculator::add_quote(const Quote& quote) {

    const uint64_t time = quote.timestamp;

    if (window_begin == NO_TIME_STAMP || late(time))
        return;

    else if (time >= window_begin + window_size)
        advance_window(time);
}
