# C++20 Limit Order Book Simulator

High-performance limit order book matching engine with price–time priority. Supports limit orders, market orders, and cancels with partial fill handling. Includes lock-free SPSC event queue, microsecond latency instrumentation, deterministic tests, and Python bindings for strategy/backtesting.

## Build

```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j
```

## Run

Tests:
```bash
./tests/test_book
```

Benchmark:
```bash
./bench/replay_benchmark ../data/sample_events.csv
```

Python binding (if pybind11 found):
```bash
python -c "import lob_core; print('ok')"
```
