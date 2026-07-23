# Thread-Pooled Integer Factorization Engine

A high-performance C engine that factors small RSA-style composite numbers $( n = p \cdot q )$ using parallel trial division over a thread-pooled, producer-consumer architecture.

---

## Key Features & Architecture

* **Decoupled Producer-Consumer Design:** A dedicated producer thread generates and enqueues work chunks independently into a thread-safe bounded queue. The main thread remains non-blocking during work generation.
* **Master-Worker Thread Pool:** Worker threads concurrently dequeue work chunks, performing trial division on candidate factors.
* **Encapsulated State Context (`engine_t`):** Zero global variables. All queue state, mutexes, condition variables, and metrics are encapsulated within an `engine_t` structure.
* **Early Termination:** As soon as a worker finds a factor, it sets `found = true` and broadcasts signals on condition variables to instantly wake and terminate all active workers.
* **Modular & Unit-Tested:** Provides explicit lifecycle functions (`engine_init`, `engine_start`, `engine_wait`, `engine_destroy`) making the engine easy to embed and unit test.

---

## Directory Structure

```
Thread-pooled-Integer-Factorization-Engine/
├── Makefile             # Build automation for executable and unit tests
├── compile.sh           # Alternative compile script
├── test.sh              # Benchmark execution script
├── include/
│   └── engine.h         # Public engine API and engine_t structure
├── src/
│   ├── engine.c         # Core thread pool, producer/worker routines, queue logic
│   └── main.c           # CLI argument parsing and driver binary
└── tests/
    └── test_engine.c    # Unit tests verifying engine lifecycle & edge cases
```

---

## Compilation & Usage

### 1. Build Executable
Using `make`:
```bash
make
```
Or using `compile.sh`:
```bash
./compile.sh
```

### 2. Run Unit Tests
```bash
make test
```

### 3. Run Factorization Engine
```bash
./rsa_factor -n 591026828771 -w 16 -q 1024 -c 5000 > log.txt
```

**Command-Line Arguments:**
* `-n` : Target composite number to factor
* `-w` : Number of worker threads
* `-q` : Bounded queue capacity
* `-c` : Work chunk size (number of candidates per chunk)

Alternatively, run the benchmark script:
```bash
./test.sh
```
Results are appended to `output.txt` and execution logs written to `log.txt`.

---

## Implementation Details

### Queue & Synchronization
* **Bounded Buffer:** Enqueue and dequeue operations are thread-safe, synchronized using a mutex (`qlock`) and condition variables (`qnot_full`, `qnot_empty`).
* **Producer Thread:** Enqueues candidate range chunks (`chunk_t`). If the queue reaches capacity (`qcap`), only the producer thread blocks on `qnot_full`.
* **Worker Threads:** Dequeue range chunks and test numbers in parallel.
* **Early Stop Signal:** Calling `set_found()` sets `eng->found = true` and broadcasts on `qnot_full` and `qnot_empty` to ensure all sleeping threads wake up and terminate immediately without deadlock.
