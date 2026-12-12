
#include <cstdlib>
#include <iostream>

#include "config.h"
#include "trader.h"
#include "debug.h"
#include "bench.h"

int main(int argc, char *argv[]) {
    
    Config cfg;
    
    if (!cfg.parse(argc, argv)) {
        std::cerr << "Usage: " << argv[0] << " <symbol> <side> <max_order_size> <vwap_window_seconds> <market_ip> <market_port> <order_ip> <order_port>" << std::endl;
        return EXIT_FAILURE;
    }

    if (cfg.bench()) {
        Bench::go(cfg);
        return EXIT_SUCCESS;
    }

    if (cfg.debug()) {
        Debug::sanity(cfg);
        return EXIT_SUCCESS;
    }

    Trader trader(cfg);

    if (!trader.start()) {
        std::cout << "Trader failed to start" << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
