#pragma once
#include <vector>
#include <thread>
#include <queue>
#include <future>
#include <functional>
#include <condition_variable>
#include <atomic>
#include <type_traits>
#include <stdexcept>
#include <memory>
#include <mutex>

// Simple ThreadPool (C++14 compatible)
// - Uses std::result_of_t instead of the C++17-only std::invoke_result_t.
// - Requires /std:c++14 (or higher) in MSVC project settings.
//   (Works on C++17+ too, and avoids the "std has no member invoke_result_t" error.)
class ThreadPool {
public:
    ThreadPool(size_t numThreads = std::thread::hardware_concurrency());
    ~ThreadPool();

    // Enqueue a task and get a future for its result.
    template<class F, class... Args>
    auto enqueue(F&& f, Args&&... args)
        -> std::future<std::result_of_t<F(Args...)>>;

    // number of worker threads
    size_t size() const { return workers.size(); }

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    mutable std::mutex queueMutex;
    std::condition_variable condition;
    bool stop = false;
};

// Template implementation (must be in header)
template<class F, class... Args>
auto ThreadPool::enqueue(F&& f, Args&&... args)
-> std::future<std::result_of_t<F(Args...)>>
{
    using return_type = std::result_of_t<F(Args...)>;

    // Wrap the function+args into a packaged_task
    auto taskPtr = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    std::future<return_type> res = taskPtr->get_future();

    {
        std::lock_guard<std::mutex> lock(queueMutex);
        if (stop) throw std::runtime_error("enqueue on stopped ThreadPool");
        tasks.emplace([taskPtr]() { (*taskPtr)(); });
    }
    condition.notify_one();
    return res;
}