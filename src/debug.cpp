
#include "debug.h"

#include <thread>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unistd.h>

#include "types.h"
#include "server.h"
#include "config.h"
#include "trader.h"

// Get an Order's string representation
std::string otos(const Order& order) {
    
    std::ostringstream os;

    const char* side_str;
    switch (order.side) {
    case OrderSide::BUY:
        side_str = "BUY";
        break;
    case OrderSide::SELL:
        side_str = "SELL";
        break;
    default:
        side_str = "UNKNOWN";
        break;
    }

    os << "Order\n"
       << "Symbol: " << order.symbol << "\n"
       << "Time: "   << order.timestamp << "\n"
       << "Side: "   << side_str << "\n"
       << "Qty: "    << order.quantity << "\n"
       << "Prc: "    << order.price << "\n";

    return os.str();
}

// Get a MarketEvent's string representation
std::string etos(const MarketEvent& event) {
    std::ostringstream os;
    MessageType mt = event.event_type;
    if (mt == QUOTE) {
        os << "Quote\n"
           << "Symbol: "  << event.quote.symbol << "\n"
           << "Time: "    << event.quote.timestamp << "\n"
           << "Bid qty: " << event.quote.bid_quantity << "\n"
           << "Bid prc: " << event.quote.bid_price << "\n"
           << "Ask qty: " << event.quote.ask_quantity << "\n"
           << "Ask prc: " << event.quote.ask_price << "\n";
    } else {
        os << "Trade\n"
           << "Symbol: " << event.trade.symbol << "\n"
           << "Time: "   << event.trade.timestamp << "\n"
           << "Qty: "    << event.trade.quantity << "\n"
           << "Prc: "    << event.trade.price << "\n";
    }

    return os.str();
}

// Used to verify overall system correctness of
// market data processing and order execution.
void Debug::sanity(const Config& cfg) {
    
    std::thread market_server(run_market_server,
                              cfg.market_ip,
                              cfg.market_port,
                              "../tests/events.txt");
    
    std::thread order_server(run_order_server,
                             cfg.order_ip,
                             cfg.order_port,
                             true);
    while (true) {
        Trader trader(cfg);

        if (trader.start())
            break;

        std::cout << "Trader failed to start, trying again...\n";
        sleep(1);
    }

    market_server.join();
    order_server.join();
}
