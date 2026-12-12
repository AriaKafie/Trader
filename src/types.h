
#ifndef TYPES_H
#define TYPES_H

#include <cstring>
#include <cstdint>
#include <string>

/* Message Protocol (little endian):
   
        Byte   Field
   
QUOTE:  1      MessageType
        2-8    Symbol
        9-16   Timestamp
        17-20  Bid Quantity
        21-24  Bid Price
        25-28  Ask Quantity
        29-32  Ask Price

TRADE:  1      MessageType
        2-8    Symbol
        9-16   Timestamp
        17-20  Quantity
        21-24  Price

ORDER:  1-7    Symbol string
        8-15   Timestamp
        16     OrderSide
        17-20  Quantity
        21-24  Price
*/

namespace MarketPacketOffset {
    constexpr size_t MSG_TYPE_OFFS  = 0;
    constexpr size_t SYMBOL_OFFS    = 1;
    constexpr size_t TIMESTAMP_OFFS = 8;
    constexpr size_t BID_QTY_OFFS   = 16;
    constexpr size_t BID_PRC_OFFS   = 20;
    constexpr size_t ASK_QTY_OFFS   = 24;
    constexpr size_t ASK_PRC_OFFS   = 28;
    constexpr size_t QTY_OFFS       = 16;
    constexpr size_t PRC_OFFS       = 20;
}

namespace OrderPacketOffset {
    constexpr size_t SYMBOL_OFFS    = 0;
    constexpr size_t TIMESTAMP_OFFS = 7;
    constexpr size_t SIDE_OFFS      = 15;
    constexpr size_t QTY_OFFS       = 16;
    constexpr size_t PRC_OFFS       = 20;
}

constexpr size_t QUOTE_SIZE        = 32;
constexpr size_t TRADE_SIZE        = 24;
constexpr size_t ORDER_SIZE        = 24;
constexpr size_t MAX_SYMBOL_SIZE   = 6;
constexpr size_t SYMBOL_FIELD_SIZE = MAX_SYMBOL_SIZE + 1; // Symbol + null terminator
constexpr size_t MAX_MSG_SIZE      = QUOTE_SIZE;

enum OrderSide : uint8_t {
    BUY, SELL
};

enum MessageType : uint8_t {
    QUOTE, TRADE, ORDER
};

struct Quote {
    char     symbol[SYMBOL_FIELD_SIZE];
    uint64_t timestamp;
    uint32_t bid_quantity;
    uint32_t bid_price;
    uint32_t ask_quantity;
    uint32_t ask_price;
};

struct Trade {
    char     symbol[SYMBOL_FIELD_SIZE];
    uint64_t timestamp;
    uint32_t quantity;
    uint32_t price;
};

struct Order {
    char      symbol[SYMBOL_FIELD_SIZE];
    uint64_t  timestamp;
    OrderSide side;
    uint32_t  quantity;
    uint32_t  price;
};

struct MarketEvent {
    MessageType event_type;
    union {
        Quote quote;
        Trade trade;
    };
};

#endif
