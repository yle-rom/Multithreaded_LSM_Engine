# Multithreaded_LSM_Engine

### Project Overview

This repository contains an extended, multithreaded implementation of the Kiwi storage engine, an educational key-value store based on a Log-Structured Merge-tree (LSM-tree) architecture. Unlike the original single-threaded baseline, this project was heavily modified to support safe, concurrent execution of read (`get`) and write (`add`) operations. It explores different concurrency control mechanisms using the POSIX Threads (pthreads) library and evaluates their performance under various synthetic workloads.

### The Kiwi Storage Engine Architecture

The storage engine is designed to handle high write throughput while maintaining fast lookups:
*   **Memtable & SSTables:** The architecture centers around an LSM-tree leveraging an in-memory Memtable (implemented via a Skip List) for recent inserts, and disk-bound Sorted String Tables (SST) for persistent storage. 
*   **Background Compaction:** When the Memtable fills, it is flushed to disk. A dedicated background thread asynchronously manages the compaction and merging of SST files across multiple hierarchical levels (0 to 6) to optimize disk space and lookup speed.

### Concurrency Architecture

We developed two main multi-threading paradigms to replace the initial unsafe single-threaded approach:

**1. Simple Approach (Mutual Exclusion)**
*   Employs a standard `pthread_mutex_t` to restrict entry into the critical zones of the `db_add` and `db_get` functions.
*   Ensures that only one operation thread utilizes the core engine at any single moment.
*   Utilizes a non-blocking `pthread_mutex_trylock` loop to check the status of the background compaction/merge process (`cv_lock`), mitigating race conditions with the background thread without causing application deadlocks.

**2. Advanced Approach (Readers-Writers Concurrency)**
*   Implemented using POSIX semaphores (`<semaphore.h>`) to decouple readers (`get`) and writers (`add`).
*   Restricts updates (`add`) to behave strictly in mutual exclusion, while allowing multiple concurrent lookup threads (`get`) to execute safely alongside each other.
*   Safeguards `sst_get` and `memtable_add` inside critical segments to avoid state pollution during active structural updates.

**3. Concurrency Benchmarking Extension (`readwrite`)**
*   Augmented the original single-operation driver code (`kiwi-bench`) to natively support arbitrary operation mixes and configurable thread scaling.
*   Introduced a shared multi-argument thread tracking context (`struct _data`) passed safely across POSIX thread boundaries to accurately measure throughput and latency for both individual operations and entire workloads.

### What was Learned

Through extensive benchmarking and testing, several key observations were made regarding the system's performance and behavior:

*   **Operation Complexity:** The write (`add`) operation is significantly more computationally demanding than the read (`get`) operation. This performance gap widens as the volume of keys increases, primarily because the write operation periodically triggers the background compaction and merge processes, which must reorganize data in the Memtable and SSTables.
*   **Hardware and Threading Overhead:** Overall costs and throughput fluctuate across experiments due to underlying hardware conditions and thread scheduling. For massive mixed workloads (e.g., 2,000,000 total operations), the context-switching overhead of the multithreaded readers-writers implementation can sometimes negate the performance benefits when compared to purely sequential execution.
*   **Thread Scaling:** The effectiveness of adding more reader threads depends heavily on the workload size. For smaller read volumes (e.g., 60,000 or 140,000 reads), utilizing 3 threads versus 5 threads yields nearly identical performance. However, as the read volume scales up (e.g., to 280,000 or higher), utilizing 5 reader threads begins to yield notably better performance and lower overall execution costs.

### How to Run

**1. Compile the Project**
Navigate to the root directory and build the executables using `make`:
```bash
make clean
make all
