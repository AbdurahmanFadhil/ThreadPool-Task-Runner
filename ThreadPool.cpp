// ==========================
// STANDARD LIBRARY INCLUDES
// ==========================

// Input/output stream (cout, endl)
#include <iostream>

// Container to store worker threads
#include <vector>

// Queue to store pending tasks
#include <queue>

// Thread support
#include <thread>

// Mutex for thread synchronization
#include <mutex>

// Condition variable for thread waiting and notification
#include <condition_variable>

// Future and promise support for async results
#include <future>

// Function wrapper (std::function)
#include <functional>

// Time utilities for benchmarking
#include <chrono>

// ==========================
// THREAD POOL IMPLEMENTATION
// ==========================
class ThreadPool {
public:
    // Constructor: creates a thread pool with a fixed number of threads
    explicit ThreadPool(size_t numThreads) : stop(false) {

        // Create the specified number of worker threads
        for (size_t i = 0; i < numThreads; ++i) {

            // Each worker runs this lambda function
            workers.emplace_back([this] {

                // Infinite loop so the worker keeps running
                while (true) {

                    // Variable to hold the next task
                    std::function<void()> task;

                    {
                        // Lock the task queue
                        std::unique_lock<std::mutex> lock(queueMutex);

                        // Wait until there is a task or stop signal
                        condition.wait(lock, [this] {
                            return stop || !tasks.empty();
                        });

                        // If stopping and no tasks left, exit thread
                        if (stop && tasks.empty())
                            return;

                        // Take the first task from the queue
                        task = std::move(tasks.front());

                        // Remove task from the queue
                        tasks.pop();
                    }

                    // Execute the task outside the lock
                    task();
                }
            });
        }
    }

    // Submit a task to the pool and get a future result
    template<class F, class... Args>
    auto submit(F&& f, Args&&... args)
        -> std::future<typename std::invoke_result<F, Args...>::type>
    {
        // Deduce the return type of the function
        using return_type = typename std::invoke_result<F, Args...>::type;

        // Wrap the function into a packaged_task
        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        // Get future result
        std::future<return_type> result = task->get_future();

        {
            // Lock the queue before pushing the task
            std::lock_guard<std::mutex> lock(queueMutex);

            // Push a void task that executes the packaged_task
            tasks.emplace([task]() { (*task)(); });
        }

        // Notify one worker thread
        condition.notify_one();

        // Return future to caller
        return result;
    }

    // Destructor: clean shutdown of the thread pool
    ~ThreadPool() {
        {
            // Lock and signal stop
            std::lock_guard<std::mutex> lock(queueMutex);
            stop = true;
        }

        // Wake up all threads
        condition.notify_all();

        // Join all worker threads
        for (std::thread &worker : workers)
            worker.join();
    }

private:
    // Vector holding worker threads
    std::vector<std::thread> workers;

    // Queue holding pending tasks
    std::queue<std::function<void()>> tasks;

    // Mutex to protect the task queue
    std::mutex queueMutex;

    // Condition variable for synchronization
    std::condition_variable condition;

    // Flag to stop the pool
    bool stop;
};

// ==========================
// EXAMPLE HEAVY TASK
// ==========================
int heavyTask(int id) {
    // Simulate heavy work (1 second delay)
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    // Print task execution details
    std::cout << "Task " << id << " done by thread "
              << std::this_thread::get_id() << "\n";

    // Return result
    return id * id;
}

// ==========================
// MAIN FUNCTION (BENCHMARK)
// ==========================
int main() {

    // Number of tasks to execute
    const int TASK_COUNT = 8;

    // ==========================
    // SINGLE-THREAD EXECUTION
    // ==========================
    std::cout << "===== Single-thread execution =====\n";

    // Start timing
    auto startSingle = std::chrono::high_resolution_clock::now();

    // Execute tasks sequentially
    for (int i = 0; i < TASK_COUNT; ++i) {
        heavyTask(i);
    }

    // End timing
    auto endSingle = std::chrono::high_resolution_clock::now();

    // Print execution time
    std::cout << "Single-thread time: "
              << std::chrono::duration_cast<std::chrono::milliseconds>(
                     endSingle - startSingle).count()
              << " ms\n\n";

    // ==========================
    // THREAD POOL EXECUTION
    // ==========================
    std::cout << "===== Thread pool execution =====\n";

    // Create a thread pool with 4 worker threads
    ThreadPool pool(4);

    // Start timing
    auto startPool = std::chrono::high_resolution_clock::now();

    // Vector to store futures
    std::vector<std::future<int>> results;

    // Submit tasks to the pool
    for (int i = 0; i < TASK_COUNT; ++i) {
        results.emplace_back(pool.submit(heavyTask, i));
    }

    // Retrieve results
    for (auto &res : results) {
        res.get();
    }

    // End timing
    auto endPool = std::chrono::high_resolution_clock::now();

    // Print execution time
    std::cout << "Thread pool time: "
              << std::chrono::duration_cast<std::chrono::milliseconds>(
                     endPool - startPool).count()
              << " ms\n";

    return 0;
}
