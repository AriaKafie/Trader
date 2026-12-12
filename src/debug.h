
#ifndef DEBUG_H
#define DEBUG_H

#include <string>

#include "types.h"
#include "config.h"

// Perform a simple check to
// assess basic functionality
namespace Debug {
    void sanity(const Config& cfg);
}

// Helpers for converting packets
// to a visual format
std::string otos(const Order& order);
std::string etos(const MarketEvent& event);

#endif
