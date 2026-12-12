
#include "order_sender.h"

#include <cstdint>
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>

#include "endian.h"
#include "tcp.h"
#include "types.h"

// Encode an Order's data into a packed message
// format, specified by the protocol (see types.h)
void encode_order(uint8_t* data, const Order& order) {

    using namespace OrderPacketOffset;

    static const bool is_big_endian = big_endian();
    
    memcpy(data + SYMBOL_OFFS, order.symbol, sizeof(order.symbol));

    uint64_t timestamp = order.timestamp;
    uint32_t quantity  = order.quantity;
    uint32_t price     = order.price;

    // Swap endianness if we're on a big endian machine
    // (the message protocol is little endian)
    if (is_big_endian) {
        swap_endian_u64(timestamp);
        swap_endian_u32(quantity);
        swap_endian_u32(price);
    }
    
    memcpy(data + TIMESTAMP_OFFS, &timestamp,  sizeof(timestamp));
    memcpy(data + SIDE_OFFS,      &order.side, sizeof(order.side));
    memcpy(data + QTY_OFFS,       &quantity,   sizeof(quantity));
    memcpy(data + PRC_OFFS,       &price,      sizeof(price));
}

bool OrderSender::connect(const std::string& ip, int port) {
    return tcp.connect(ip, port);
}

bool OrderSender::send_order(const Order& order) {

    uint8_t encoded[ORDER_SIZE];
    encode_order(encoded, order);

    // In case of partial writes, keep trying write()
    // until the whole order has been sent
    size_t total_sent = 0;

    while (total_sent < ORDER_SIZE) {
        
        ssize_t bytes_sent = write(tcp.sock(),
                                   encoded + total_sent,
                                   ORDER_SIZE - total_sent);
        if (bytes_sent <= 0)
            return false;

        total_sent += bytes_sent;
    }

    return true;
}
