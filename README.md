# Thread Pool Task Runner (C++)

## Project Overview
This project implements a reusable Thread Pool in C++ using:
- Worker threads
- Job queue
- Futures for result retrieval
- Benchmark comparison with single-thread execution

## Features
- Fixed-size thread pool
- Task submission with future results
- Condition variable synchronization
- Performance benchmarking

## Benchmark Result
Single-thread: ~8 seconds  
Thread pool (4 threads): ~2 seconds  

## Technologies
- C++17
- std::thread
- std::future
- std::mutex
- std::condition_variable

## How to Compile
