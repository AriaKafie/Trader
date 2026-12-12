
#include "market_listener.h"

#include <sys/socket.h>
#include <thread>
#include <algorithm>
#include <cstring>
#include <string>
#include <unistd.h>

#include "endian.h"
#include "types.h"

// Decode a market data packet (quote or trade)
// into a MarketEvent object
void decode_market_data(const uint8_t* data, MarketEvent& event) {

    using namespace MarketPacketOffset;

    static const bool is_big_endian = big_endian();
    
    Quote& quote = event.quote;
    Trade& trade = event.trade;

    MessageType mt = static_cast<MessageType>(data[MSG_TYPE_OFFS]);
    event.event_type = mt;

    if (mt == QUOTE) {
        memcpy(quote.symbol,        data + SYMBOL_OFFS,    sizeof(quote.symbol));
        memcpy(&quote.timestamp,    data + TIMESTAMP_OFFS, sizeof(quote.timestamp));
        memcpy(&quote.bid_quantity, data + BID_QTY_OFFS,   sizeof(quote.bid_quantity));
        memcpy(&quote.bid_price,    data + BID_PRC_OFFS,   sizeof(quote.bid_price));
        memcpy(&quote.ask_quantity, data + ASK_QTY_OFFS,   sizeof(quote.ask_quantity));
        memcpy(&quote.ask_price,    data + ASK_PRC_OFFS,   sizeof(quote.ask_price));
        // Swap endianness if we're on a big endian machine
        // (the message protocol is little endian)
        if (is_big_endian) {
            swap_endian_u64(quote.timestamp);
            swap_endian_u32(quote.bid_quantity);
            swap_endian_u32(quote.bid_price);
            swap_endian_u32(quote.ask_quantity);
            swap_endian_u32(quote.ask_price);
        }
    } else if (mt == TRADE) {
        memcpy(trade.symbol,     data + SYMBOL_OFFS,    sizeof(trade.symbol));
        memcpy(&trade.timestamp, data + TIMESTAMP_OFFS, sizeof(trade.timestamp));
        memcpy(&trade.quantity,  data + QTY_OFFS,       sizeof(trade.quantity));
        memcpy(&trade.price,     data + PRC_OFFS,       sizeof(trade.price));
        // Swap endianness if we're on a big endian machine
        // (the message protocol is little endian)
        if (is_big_endian) {
            swap_endian_u64(trade.timestamp);
            swap_endian_u32(trade.quantity);
            swap_endian_u32(trade.price);
        }
    }
}

bool MarketListener::connect(const std::string& ip, int port) {
    
    bool success = tcp.connect(ip, port);
    
    if (success) {
        running = true;
        listener = std::thread(&MarketListener::enqueue_events, this);
    }
    
    return success;
}

// Producer thread that continuously reads market data from the TCP socket,
// decodes incoming messages, and enqueues market events for consumption.
void MarketListener::enqueue_events() {

    while (running) {
        
        // While we're out of cached messages, start reading
        // from the socket to accumulate at least one more
        while (size == 0
               || (buffer[read_pos] == QUOTE && size < QUOTE_SIZE)
               || (buffer[read_pos] == TRADE && size < TRADE_SIZE)) {
        
            // Read until we're out of space, or hit the physical end
            // of our buffer and need to wrap, whichever comes first
            size_t cap = std::min(CAPACITY - size, CAPACITY - write_pos);
            ssize_t bytes_read = read(tcp.sock(), buffer + write_pos, cap);

            if (bytes_read <= 0) {
                { // Even though 'running' is atomic, acquire
                  // the lock to ensure its value can't change
                  // between the producer's condition check
                  // and condition wait
                    std::lock_guard<std::mutex> lock(q_mutex);
                    running = false;
                }
                // Notify a sleeping consumer that
                // no more events will be added
                q_cv.notify_all();
                return;
            }

            write_pos = (write_pos + bytes_read) % CAPACITY;
            size += bytes_read;
        }

        // Now we've guaranteed at least one whole message lives
        // in buffer (size >= msg_size), starting at read_pos.
        // Dequeue & decode each whole messages into a vector, then
        // push them all to the shared queue.

        uint8_t     message[MAX_MSG_SIZE];
        MessageType mt       = static_cast<MessageType>(buffer[read_pos]);
        size_t      msg_size = mt == QUOTE ? QUOTE_SIZE : TRADE_SIZE;
        MarketEvent event;
    
        std::vector<MarketEvent> events;

        do
        {
            if (read_pos + msg_size <= CAPACITY) {
                memcpy(message, buffer + read_pos, msg_size);
            } else {
                // Handle the case where this message wraps
                // back to the beginning of the buffer
                size_t first = CAPACITY - read_pos;
                size_t second = msg_size - first;
                memcpy(message, buffer + read_pos, first);
                memcpy(message + first, buffer, second);
            }

            read_pos = (read_pos + msg_size) % CAPACITY;
            size -= msg_size;

            decode_market_data(message, event);
            events.push_back(event);

            mt       = static_cast<MessageType>(buffer[read_pos]);
            msg_size = mt == QUOTE ? QUOTE_SIZE : TRADE_SIZE;
        // Check if size > 0 to avoid acting on junk data
        } while(size > 0 && size >= msg_size);

        { // Acquire the lock before modifying shared state
            std::lock_guard<std::mutex> lock(q_mutex);
            for (const auto& e : events)
                event_q.push(e);
        }
        // Notify a sleeping consumer that
        // the queue is no longer empty
        q_cv.notify_all();
    }
}

// Dequeue the next event from the shared event queue
bool MarketListener::next_event(MarketEvent& event) {
    
    std::unique_lock<std::mutex> lock(q_mutex);

    while (event_q.empty() && running)
        q_cv.wait(lock);

    // Only stop extracting events
    // once the shared queue is empty
    if (event_q.empty())
        return false;
    
    event = event_q.front();
    event_q.pop();

    return true;
}

MarketListener::~MarketListener() {

    running = false;

    // Unblock the listener thread if
    // it's currently blocked by read()
    if (tcp.sock() >= 0)
        shutdown(tcp.sock(), SHUT_RDWR);
        
    if (listener.joinable())
        listener.join();
}
