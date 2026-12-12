
#ifndef TRADER_H
#define TRADER_H

#include <vector>

#include "config.h"
#include "types.h"
#include "market_listener.h"
#include "order_sender.h"
#include "vwap.h"

class Trader {
    
public:
    Trader() = delete;
    
    Trader(const Config& cfg) :
        config(cfg),
        vwap(cfg.window_ns) {}
    
    bool start(std::vector<double>* latencies_us = nullptr);
    
private:
    Config         config;
    MarketListener market_listener;
    OrderSender    order_sender;
    VWAPCalculator vwap;
};

#endif
