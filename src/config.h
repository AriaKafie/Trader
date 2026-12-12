
#ifndef CONFIG_H
#define CONFIG_H

#include <string>

#include "types.h"

struct Config {

    bool parse(int argc, char *argv[]);
    
    bool bench() const { return mode == "bench"; }
    bool debug() const { return mode == "debug"; }
    
    std::string symbol;
    OrderSide   side;
    uint32_t    max_order;
    uint64_t    window_ns;
    std::string market_ip;
    int         market_port;
    std::string order_ip;
    int         order_port;
    std::string mode;
};

#endif
