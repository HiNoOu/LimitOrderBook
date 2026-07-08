Ultra-Low Latency Limit Order Book (LOB)

A high-performance, production-grade matching engine implemented in C++ optimized for O(1) time complexity across core exchange operations.

Architectural Design & Complexity
To bypass the latency traps of standard data structures, this engine utilizes a composite data structure architecture:
* **Add Order:** O(1) time complexity using a sorted `std::map` directory routing to a FIFO `std::list` (Doubly Linked List).
* **Cancel Order:** O(1) time complexity achieved by cross-referencing unique Order IDs to their exact memory nodes via a `std::unordered_map` (Hash Map) storing list iterators.
* **Market Order Execution:** O(1) continuous price-time matching loop utilizing sequential FIFO node consumption.

Low-Level Optimizations & Tradeoffs
* **Fixed-Point Math:** All asset prices are stored as `uint32_t` integers scaled to the minimum tick size to eliminate binary floating-point precision errors.
* **Memory Management:** Proactive memory reclamation of empty price levels during cancellations to prevent tree bloat and cache thrashing.

How to Compile and Run
```bash
g++ -O3 main.cpp OrderBook.cpp -o MatchingEngine
./MatchingEngine