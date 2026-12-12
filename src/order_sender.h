
#ifndef ORDER_SENDER_H
#define ORDER_SENDER_H

#include <string>

#include "tcp.h"
#include "types.h"

class OrderSender {

public:
    OrderSender() = default;
    bool connect(const std::string& ip, int port);
    bool send_order(const Order& order);
    
private:
    TCPConnection tcp;
};

#endif
