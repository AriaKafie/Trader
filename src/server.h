
#ifndef SERVER_H
#define SERVER_H

#include <string>

#include "types.h"

void run_market_server(const std::string& ip,
                       int                port,
                       const std::string& events_path = "../tests/events.txt");
void run_order_server(const std::string& ip, int port, bool verbose = true);
void encode_market_data(uint8_t* data, const MarketEvent& event);
void decode_order(const uint8_t* data, Order& order);

// A server class for simulating market/order servers.
// Used for benchmarking and sanity checks.
class Server {
    
public:
    Server() = delete;
    Server(const std::string& ip, int PORT);
    ~Server();

    bool accept_client();
    bool send_all(const uint8_t* data, size_t size);
    bool receive_all(uint8_t* buffer, size_t size);

    void close();
    
private:
    int server_fd;
    int client_fd;
};

#endif
