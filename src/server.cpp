
#include "server.h"

#include <fstream>
#include <thread>
#include <arpa/inet.h>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>
#include <sstream>

#include "debug.h"
#include "endian.h"
#include "types.h"

void decode_order(const uint8_t* data, Order& order) {

    using namespace OrderPacketOffset;
    
    static const bool is_big_endian = big_endian();
    
    memcpy(order.symbol, &data[SYMBOL_OFFS], SYMBOL_FIELD_SIZE);
    memcpy(&order.timestamp, &data[TIMESTAMP_OFFS], sizeof(order.timestamp));
    order.side = static_cast<OrderSide>(data[SIDE_OFFS]);
    memcpy(&order.quantity,  &data[QTY_OFFS], sizeof(order.quantity));
    memcpy(&order.price,     &data[PRC_OFFS], sizeof(order.price));

    // The message protocol is little endian, so
    // swap the byte order of affected fields if
    // we're on a big endian machine
    if (is_big_endian) {
        swap_endian_u64(order.timestamp);
        swap_endian_u32(order.quantity);
        swap_endian_u32(order.price);
    }
}

void encode_market_data(uint8_t* data, const MarketEvent& event) {

    using namespace MarketPacketOffset;

    static const bool is_big_endian = big_endian();
    
    const Quote& quote = event.quote;
    const Trade& trade = event.trade;
    
    MessageType mt = event.event_type;
    data[MSG_TYPE_OFFS] = mt;

    if (mt == QUOTE) {
        memcpy(data + SYMBOL_OFFS, quote.symbol, sizeof(quote.symbol));

        uint64_t timestamp = quote.timestamp;
        uint32_t bid_qty   = quote.bid_quantity;
        uint32_t bid_prc   = quote.bid_price;
        uint32_t ask_qty   = quote.ask_quantity;
        uint32_t ask_prc   = quote.ask_price;
        
        // Swap endianness if we're on a big endian machine
        // (the message protocol is little endian)
        if (is_big_endian) {
            swap_endian_u64(timestamp);
            swap_endian_u32(bid_qty);
            swap_endian_u32(bid_prc);
            swap_endian_u32(ask_qty);
            swap_endian_u32(ask_prc);
        }
        
        memcpy(data + TIMESTAMP_OFFS, &timestamp, sizeof(timestamp));
        memcpy(data + BID_QTY_OFFS,   &bid_qty,   sizeof(bid_qty));
        memcpy(data + BID_PRC_OFFS,   &bid_prc,   sizeof(bid_prc));
        memcpy(data + ASK_QTY_OFFS,   &ask_qty,   sizeof(ask_qty));
        memcpy(data + ASK_PRC_OFFS,   &ask_prc,   sizeof(ask_prc));
    } else if (mt == TRADE) {
        memcpy(&data[SYMBOL_OFFS],  trade.symbol,     sizeof(trade.symbol));

        uint64_t timestamp = trade.timestamp;
        uint32_t quantity  = trade.quantity;
        uint32_t price     = trade.price;
        
        // Swap endianness if we're on a big endian machine
        // (the message protocol is little endian)
        if (is_big_endian) {
            swap_endian_u64(timestamp);
            swap_endian_u32(quantity);
            swap_endian_u32(price);
        }
        
        memcpy(data + TIMESTAMP_OFFS, &timestamp, sizeof(timestamp));
        memcpy(data + QTY_OFFS,       &quantity,  sizeof(quantity));
        memcpy(data + PRC_OFFS,       &price,     sizeof(price));
    }
}

// Runs a test market-data server that reads market events from
// events_path (../tests/events.txt by default). Each line represents
// one event ('q' for quote,'t' for trade), followed by its
// corresponding fields. Events are parsed, encoded into the binary
// market-data protocol, and sent to the connected client in file order.
// Used for deterministic correctness testing and debugging.
void run_market_server(const std::string& ip,
                       int                port,
                       const std::string& events_path) {
    
    Server server(ip, port);
    server.accept_client();

    std::ifstream ifs(events_path);
    std::string line;
    
    while (std::getline(ifs, line)) {

        MarketEvent event;
        Quote& quote = event.quote;
        Trade& trade = event.trade;

        std::istringstream is(line);
        char message_type;
        is >> message_type;

        if (message_type == 'q') {
            event.event_type = QUOTE;
            is >> quote.symbol
               >> quote.timestamp
               >> quote.bid_quantity >> quote.bid_price
               >> quote.ask_quantity >> quote.ask_price;
        } else if (message_type == 't') {
            event.event_type = TRADE;
            is >> trade.symbol
               >> trade.timestamp
               >> trade.quantity
               >> trade.price;
        }

        uint8_t packet[MAX_MSG_SIZE];
        encode_market_data(packet, event);
        server.send_all(packet, message_type == 'q' ? QUOTE_SIZE : TRADE_SIZE);
    }
}

// Runs a test order server that accepts a client connection and
// continuously receives fixed-size order packets. Each packet is
// decoded into an Order and printed to the console.
// Used for deterministic correctness testing and debugging
void run_order_server(const std::string& ip, int port, bool verbose) {
    
    Server server(ip, port);
    server.accept_client();

    while (true) {
        uint8_t data[ORDER_SIZE];

        if (!server.receive_all(data, ORDER_SIZE)) {
            std::cout << "Order client disconnected.\n";
            break;
        }

        Order order;
        decode_order(data, order);

        if (verbose)
            std::cout << otos(order) << std::endl;
    }
}

Server::Server(const std::string& ip, int PORT) : client_fd(-1) {

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        std::cout << "Server::Server(): Call to socket() failed" << std::endl;
        return;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &server_addr.sin_addr);

    if (bind(server_fd,
             reinterpret_cast<sockaddr*>(&server_addr),
             sizeof(server_addr)) < 0) {
        std::cout << "Server::Server(): bind() failed" << std::endl;
        ::close(server_fd);
        server_fd = -1;
        return;
    }

    if (listen(server_fd, 1) < 0) {
        std::cout << "Server::Server(): listen() failed" << std::endl;
        ::close(server_fd);
        server_fd = -1;
        return;
    }

    std::cout << "Server listening on "
              << ip << ":" << PORT << "..." << std::endl;
}

bool Server::accept_client()  {
    
    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);
    
    client_fd = accept(server_fd, reinterpret_cast<sockaddr*>(&client_addr), &client_len);

    if (client_fd < 0) {
        std::cout << "Server::accept_client: accpet() failed" << std::endl;
        ::close(server_fd);
        server_fd = -1;
        return false;
    }

    std::cout << "Client connected" << std::endl;;

    return true;
}

bool Server::send_all(const uint8_t* buffer, size_t size) {
    
    size_t total_sent = 0;

    while (total_sent < size) {
        ssize_t bytes_sent = write(
            client_fd,
            buffer + total_sent,
            size - total_sent
        );

        if (bytes_sent <= 0)
            return false;

        total_sent += bytes_sent;
    }

    return true;
}

bool Server::receive_all(uint8_t* buffer, size_t size) {
    
    size_t total_received = 0;

    while (total_received < size) {
        ssize_t bytes_received = read(
            client_fd,
            buffer + total_received,
            size - total_received
        );

        if (bytes_received <= 0)
            return false;
        
        total_received += bytes_received;
    }

    return true;
}

Server::~Server() {
    close();
}

void Server::close() {
    
    if (client_fd >= 0) {
        ::close(client_fd);
        client_fd = -1;
    }

    if (server_fd >= 0) {
        ::close(server_fd);
        server_fd = -1;
    }
}
