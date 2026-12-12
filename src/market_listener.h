
#ifndef MARKET_LISTENER_H
#define MARKET_LISTENER_H

#include <atomic>
#include <condition_variable>
#include <sys/socket.h>
#include <thread>
#include <mutex>
#include <queue>

#include "tcp.h"
#include "types.h"

class MarketListener {
    
public:
    MarketListener() :
        size(0),
        read_pos(0),
        write_pos(0),
        running(false) {}

    ~MarketListener();
        
    bool connect(const std::string& ip, int port);
    bool next_event(MarketEvent& event);
    
private:
    static constexpr size_t CAPACITY = 4096;

    void enqueue_events();

    TCPConnection tcp;

    // Use a circular buffer to hold
    // market data not yet pushed to
    // the shared queue
    size_t        size;
    uint8_t       buffer[CAPACITY];
    size_t        read_pos;
    size_t        write_pos;

    std::thread             listener;
    std::queue<MarketEvent> event_q;
    std::mutex              q_mutex;
    std::condition_variable q_cv;
    std::atomic<bool>       running;
};

#endif
