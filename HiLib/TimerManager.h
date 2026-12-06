#pragma once
#include <chrono>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <unordered_map>

class CTimerManager
{
public:
    using Clock = std::chrono::steady_clock;

    CTimerManager();
    virtual ~CTimerManager();

    static CTimerManager* GetInstance()
    {
        static CTimerManager instance;
        return &instance;
    }

    uint64_t Start(std::chrono::milliseconds dur, std::function<void()> handler);
    void Cancel(uint64_t id);

private:
    struct Timer
    {
        uint64_t id;
        Clock::time_point expiry;
        std::function<void()> handler;
        std::atomic<bool> cancelled{ false };

        Timer(uint64_t id_, Clock::time_point exp, std::function<void()> h)
            : id(id_), expiry(exp), handler(std::move(h)){}
    };

    struct CompareExpiry
    {
        bool operator()(const std::shared_ptr<Timer>& a,
            const std::shared_ptr<Timer>& b) const
        {
            return a->expiry > b->expiry;
        }
    };

    void Run(std::stop_token stoken);

    std::jthread worker_;
    std::condition_variable_any cv_;
    std::mutex mtx_;

    std::priority_queue<
        std::shared_ptr<Timer>,
        std::vector<std::shared_ptr<Timer>>,
        CompareExpiry
    > pq_;

    std::unordered_map<uint64_t, std::shared_ptr<Timer>> timers_;

    uint64_t last_id_ = 0;
};
