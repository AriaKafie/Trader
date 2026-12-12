
#ifndef VWAP_H
#define VWAP_H

#include <cstdint>

#include "types.h"

class VWAPCalculator {
    
public:
    VWAPCalculator() = delete;
    
    VWAPCalculator(uint64_t win_size) :
        window_size(win_size),
        window_begin(NO_TIME_STAMP),
        pq(0),
        q(0),
        value(0),
        has_value_flag(false) {}
        
    void add_trade(const Trade& trade);
    void add_quote(const Quote& quote);
    bool late(uint64_t timestamp) const;
    bool beats_vwap(uint32_t price, OrderSide side) const;
    bool has_value() const;
    
private:
    static constexpr uint64_t NO_TIME_STAMP = UINT64_MAX;
    
    void advance_window(uint64_t time);
    
    uint64_t window_size;
    uint64_t window_begin;
    double   pq; // Use double to avoid overflow
    uint64_t q;
    double   value;
    bool     has_value_flag;
};

#endif
