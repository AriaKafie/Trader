
#include "bench.h"

#include <algorithm>
#include <numeric>
#include <vector>
#include <cmath>
#include <unistd.h>
#include <iostream>
#include <cstring>

#include "order_sender.h"
#include "server.h"
#include "types.h"
#include "trader.h"
#include "market_listener.h"

// Used for measuring MarketListener's throughput
void send_packets(const std::string& ip, int port, size_t num_packets) {

    // Construct a large string of
    // dummy quotes to send all at once
    MarketEvent event;
    event.event_type = QUOTE;
    Quote& q = event.quote;
    strcpy(q.symbol, "AAPL");
    q.timestamp = 100;
    q.bid_quantity = 200;
    q.bid_price = 300;
    q.ask_quantity = 400;
    q.ask_price = 500;
    uint8_t message[QUOTE_SIZE];
    encode_market_data(message, event);
    
    size_t total_data_size = num_packets * QUOTE_SIZE;
    uint8_t *data = new uint8_t[total_data_size];
    uint8_t *ptr = data;

    for (size_t i = 0; i < num_packets; i++) {
        memcpy(ptr, message, QUOTE_SIZE);
        ptr += QUOTE_SIZE;
    }
    
    Server server(ip, port);
    server.accept_client();

    if (!server.send_all(data, total_data_size))
        std::cout << "Market server failed to send all packets." << std::endl;

    delete[] data;
}

void measure_market_listener_throughput(const Config& cfg, size_t num_packets = 10'000'000) {
    
    std::thread market_server(send_packets,
                              cfg.market_ip,
                              cfg.market_port,
                              num_packets);
    MarketListener ml;
    
    while (!ml.connect(cfg.market_ip, cfg.market_port)) {
        std::cout << "MarketListener failed to connect, retrying...\n";
        sleep(1);
    }

    MarketEvent event;

    auto start = std::chrono::steady_clock::now();
    
    uint64_t n;
    for (n = 0; ml.next_event(event); n++) {}

    auto end = std::chrono::steady_clock::now();

    double elapsed =
        std::chrono::duration<double>(end - start).count();

    uint64_t total_bytes = n * QUOTE_SIZE;
    double messages_per_sec = n / elapsed;
    double mb_per_sec = total_bytes / (elapsed * 1024.0 * 1024.0);
    double us_per_message = (elapsed * 1e6) / n;

    std::cout << "\n--- MarketListener Throughput ---\n"
              << "Messages received:       " << n << "\n"
              << "Bytes received:          " << total_bytes << "\n"
              << "Elapsed time:            " << elapsed << " seconds\n"
              << "Throughput:              " << mb_per_sec << " MB/s\n"
              << "Message throughput:      " << messages_per_sec << " messages/sec\n"
              << "Average time/message:    " << us_per_message << " us\n"
              << "---------------------------------\n";
    
    market_server.join();
}

// Used to measure OrderSender's throughput
void receive_packets(const std::string& ip, int port, size_t num_packets) {

    // Allocate some memory to read
    // a string of orders
    size_t total_data_size = num_packets * ORDER_SIZE;
    uint8_t* buffer = new uint8_t[total_data_size];
    
    Server server(ip, port);
    server.accept_client();

    if (!server.receive_all(buffer, total_data_size))
        std::cout << "Order server failed to receive all packets." << std::endl;

    delete[] buffer;
}

void measure_order_sender_throughput(const Config& cfg, size_t num_packets = 100'000) {

    std::thread order_server(receive_packets,
                             cfg.order_ip,
                             cfg.order_port,
                             num_packets);
    OrderSender os;
    
    while (!os.connect(cfg.order_ip, cfg.order_port)) {
        std::cout << "OrderSender failed to connect, retrying...\n";
        sleep(1);
    }

    Order order;
    strcpy(order.symbol, "ABCD");
    order.timestamp = 100;
    order.side = OrderSide::SELL;
    order.quantity = 200;
    order.price = 300;

    auto start = std::chrono::steady_clock::now();
    
    size_t n;
    for (n = 0; n < num_packets; n++)
        os.send_order(order);

    auto end = std::chrono::steady_clock::now();

    double elapsed =
        std::chrono::duration<double>(end - start).count();

    uint64_t total_bytes = n * ORDER_SIZE;
    double messages_per_sec = n / elapsed;
    double mb_per_sec = total_bytes / (elapsed * 1024.0 * 1024.0);
    double us_per_message = (elapsed * 1e6) / n;

    std::cout << "\n--- OrderSender Throughput ---\n"
              << "Orders sent:             " << n << "\n"
              << "Bytes sent:              " << total_bytes << "\n"
              << "Elapsed time:            " << elapsed << " seconds\n"
              << "Throughput:              " << mb_per_sec << " MB/s\n"
              << "Order throughput:        " << messages_per_sec << " orders/sec\n"
              << "Average time/order:      " << us_per_message << " us\n"
              << "---------------------------------\n";
    
    order_server.join();
}

void measure_trader_latency(const Config& cfg) {

    std::thread market_server(run_market_server,
                              cfg.market_ip,
                              cfg.market_port,
                              "../tests/latency-events.txt");

    std::thread order_server(run_order_server,
                             cfg.order_ip,
                             cfg.order_port,
                             false);
    
    std::vector<double> latencies_us;

    while (true) {
        Trader trader(cfg);

        if (trader.start(&latencies_us))
            break;

        std::cout << "Trader failed to start, trying again...\n";
        sleep(1);
    }

    market_server.join();
    order_server.join();

    if (latencies_us.empty()) {
        std::cout << "No orders were sent, returning." << std::endl;
        return;
    }

    std::sort(latencies_us.begin(), latencies_us.end());

    double total = std::accumulate(
        latencies_us.begin(),
        latencies_us.end(),
        0.0
    );

    size_t n = latencies_us.size();
    double median = n % 2 != 0
        ? latencies_us[n / 2]
        : (latencies_us[n / 2 - 1] + latencies_us[n / 2]) / 2.0;

    std::cout << "\n--- Trader Latency (generating market data from ../tests/latency-events.txt) ---\n"
              << "Orders measured: " << n << "\n"
              << "Average latency: " << total / n << " us\n"
              << "Median latency:  " << median << " us\n"
              << "Maximum latency: " << latencies_us.back() << " us\n"
              << "----------------------\n";
}

void Bench::go(const Config& cfg) {
    measure_market_listener_throughput(cfg);
    measure_order_sender_throughput(cfg);
    measure_trader_latency(cfg);
}
