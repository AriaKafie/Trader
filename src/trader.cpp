
#include "trader.h"

#include <algorithm>
#include <cstring>
#include <chrono>
#include <iostream>
#include <string>
#include <vector>

#include "types.h"

bool Trader::start(std::vector<double>* latencies_us) {

    if (!market_listener.connect(config.market_ip, config.market_port)
        || !order_sender.connect(config.order_ip, config.order_port)) {
        
        return false;
    }

    MarketEvent event;
    Order order;

    strcpy(order.symbol, config.symbol.c_str());
    order.side = config.side;

    while (market_listener.next_event(event)) {

        std::chrono::steady_clock::time_point received_at;

        if (latencies_us)
            received_at = std::chrono::steady_clock::now();
        
        const MessageType et = event.event_type;

        const char* event_symbol = et == QUOTE ? event.quote.symbol
                                               : event.trade.symbol;
        // Skip events with unrelated symbols
        if (strcmp(config.symbol.c_str(), event_symbol))
            continue;
        
        if (et == TRADE) {
            vwap.add_trade(event.trade);
        } else if (et == QUOTE) {

            const Quote& quote = event.quote;
            
            vwap.add_quote(quote);

            if (!vwap.late(quote.timestamp) && vwap.has_value()) {

                const OrderSide side     = config.side;
                const uint32_t  quantity = side == BUY ? quote.ask_quantity
                                                       : quote.bid_quantity;
                const uint32_t  price    = side == BUY ? quote.ask_price
                                                       : quote.bid_price;
                if (vwap.beats_vwap(price, side)) {
                    
                    order.timestamp = quote.timestamp;
                    order.quantity = std::min(config.max_order, quantity);
                    order.price = price;

                    if (order.quantity == 0)
                        continue;
                    
                    if (!order_sender.send_order(order))
                        return false;

                    if (latencies_us) {
                        const auto sent_at = std::chrono::steady_clock::now();

                        const double latency =
                            std::chrono::duration<double, std::micro>(
                                sent_at - received_at
                            ).count();

                        latencies_us->push_back(latency);
                    }
                }
            }
        }
    }

    return true;
}
