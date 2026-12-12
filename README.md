# TCP VWAP Trader

A C++14 command-line trading application. The program receives binary trade and quote messages over TCP, calculates a time-windowed volume-weighted average price (VWAP), and sends a binary order for each eligible quote that offers a price better than the most recently calculated VWAP price.

The implementation uses the C++ standard library and Linux/POSIX socket APIs. No third-party libraries are required.

## Building

Requirements: Linux, `g++` with C++14 support, and `make`.

From the project root:

```sh
cd src
make              # builds ./trader (-std=c++14 -O3 -Wall)
make debug        # builds ./debug.out with debug symbols and -O0
make clean        # removes generated binaries and object/dependency files
```

## Running

```text
./trader <symbol> <side> <max_order_size> <vwap_window_seconds> <market_ip> <market_port> <order_ip> <order_port> [debug|bench]
```

Example with external servers already listening:

```sh
./trader IBM B 100 30 127.0.0.1 14000 127.0.0.1 15000
```

In normal mode, the trader connects to both endpoints, reads market data until the feed closes, while simultaneously writing qualifying orders to the order connection.

### Local sanity check (`debug` mode)

Run **from `src/`**, because the simulator uses a relative test-file path:

```sh
./trader NVDA B 5 1000e-9 127.0.0.1 8080 127.0.0.1 14000 debug
```

Starts built-in market-data and order servers at the specified endpoints to perform a local end-to-end sanity check. The market server reads `../tests/events.txt`, sends its events as binary TCP messages, and closes the feed when the file is exhausted. The order server decodes and prints received orders.

The event file accepts one whitespace-separated event per line:

```text
t NVDA 1000 10 100
q NVDA 2000 8 90 5 95
```

- `t <symbol> <timestamp_ns> <quantity> <price_pennies>` represents a trade.
- `q <symbol> <timestamp_ns> <bid_quantity> <bid_price_pennies> <ask_quantity> <ask_price_pennies>` represents a quote.

`tests/test-cases.txt` documents some test commands, input events, and expected order output. To run a particular case, replace the contents of `tests/events.txt` with that case's event lines, then run its listed `debug` command. Use ports that are not already occupied.

### Benchmarks (`bench` mode)

```sh
./trader NVDA B 5 1000e-9 127.0.0.1 8080 127.0.0.1 14000 bench
```

Starts built-in market-data and order servers at the specified endpoints to measure local throughput and order-submission latency. Outputs three measurements:

1. Market-listener throughput using 10 million generated quote messages (approximately 320 MB of payload).
2. Order-sender throughput using 100,000 generated orders.
3. Trader processing latency using `../tests/latency-events.txt`.

The reported trader latency starts **after an event has been internally dequeued** and ends after its order is sent, rather than measuring a full wire-to-wire market-data-to-order latency. Reported latencies should therefore be considered a rough estimate.

## Message Protocol

All multibyte integers are little-endian. Timestamps are unsigned 64-bit nanoseconds since epoch. Prices and quantities are unsigned 32-bit integers. Symbols occupy seven bytes (up to six characters plus a null terminator).

The message protocal layout is defined in `src/types.h` and encoded/decoded by `server.cpp`, `market_listener.cpp`, and `order_sender.cpp`.

| Packet | Size | Fields in wire order |
| --- | ---: | --- |
| Quote | 32 bytes | `type: u8`, `symbol: char[7]`, `timestamp: u64`, `bid_qty: u32`, `bid_price: u32`, `ask_qty: u32`, `ask_price: u32` |
| Trade | 24 bytes | `type: u8`, `symbol: char[7]`, `timestamp: u64`, `quantity: u32`, `price: u32` |
| Order | 24 bytes | `symbol: char[7]`, `timestamp: u64`, `side: u8`, `quantity: u32`, `price: u32` |

Market-data type codes: 0 = quote, 1 = trade. Order side codes: 0 = buy, 1 = sell. Orders do not have a message-type byte.

## Design overview

| File / component | Responsibility |
| --- | --- |
| `main.cpp`, `config.*` | CLI parsing and selection of normal, debug, or benchmark mode. |
| `tcp.*` | IPv4 TCP connection management. |
| `market_listener.*` | Background socket reader, circular byte buffer, binary decoding, and synchronized event queue. |
| `vwap.*` | VWAP window boundaries, accumulation, latest calculated VWAP, and price comparisons. |
| `trader.*` | Event filtering, trading decisions, order sizing, and order execution. |
| `order_sender.*` | Binary order encoding and complete-message socket writes. |
| `types.h`, `endian.*` | Message structures, wire offsets, sizes, and byte-order conversion. |
| `server.*`, `debug.*` | Local simulated feed/order servers and human-readable diagnostic output. |
| `bench.*` | Throughput and latency measurements. |
| `tests/` | Text market-data inputs and documented expected results. |

## Assumptions

- Individual prices and quantities fit in `uint32_t`.
- Incoming market data conforms to the specified quote/trade message protocol.
- `UINT64_MAX` is reserved as an invalid timestamp.
- Market events belonging to earlier VWAP windows may be ignored.
- Order timestamps equal the timestamps of their triggering quotes.

## Known issues and limitations

1. **VWAP precision:** Floating-point division can change strict price comparisons at extreme values, producing or suppressing an order even when a quote price equals or narrowly differs from the exact VWAP.
2. **Malformed market data:** MarketListener assumes all messages received from the market data server are in a valid `quote` or `trade` binary format, specified by the protocol. Packets that don't conform to the market data protocol may corrupt parser state.
3. **Symbol padding:** Outgoing order objects are not entirely zero-initialized, so unused bytes after the symbol terminator may contain unspecified data.
4. **Testing:** The supplied test-case files contain manually executable cases and expected outputs. There is no automated regression-test runner.

