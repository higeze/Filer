#include "TimerManager.h"
#include <limits>

CTimerManager::CTimerManager()
{
    worker_ = std::jthread([this](std::stop_token stoken) {
        Run(stoken);
        });
}

CTimerManager::~CTimerManager()
{
    worker_.request_stop();
    cv_.notify_all();
    if (worker_.joinable()) {
        worker_.join();
    }
}

uint64_t CTimerManager::Start(std::chrono::milliseconds dur, std::function<void()> handler)
{
    const uint64_t max_id = (std::numeric_limits<uint64_t>::max)();
    auto now = Clock::now();

    std::lock_guard lock(mtx_);
    last_id_ = last_id_ == max_id ? 1 : last_id_ + 1;
    uint64_t id = last_id_;
    auto t = std::make_shared<Timer>(id, now + dur, std::move(handler));

    timers_[id] = t;
    pq_.push(t);

    cv_.notify_all();
    return id;
}

void CTimerManager::Cancel(uint64_t id)
{
    std::lock_guard lock(mtx_);
	auto it = timers_.find(id);
    if(it!= timers_.end()) {
        it->second->cancelled.store(true);
        cv_.notify_all();
    }
}

void CTimerManager::Run(std::stop_token stoken)
{
    std::unique_lock lock(mtx_);

    while (!stoken.stop_requested()) {

        if (pq_.empty()) {
            cv_.wait(lock, stoken, [this] {
                return !pq_.empty();
                });
            continue;
        }

        auto t = pq_.top();

        if (t->cancelled.load()) {
            pq_.pop();
            timers_.erase(t->id);
            continue;
        }

        auto now = Clock::now();
        if (now >= t->expiry) {
            pq_.pop();
            timers_.erase(t->id);

            auto handler = t->handler;
            lock.unlock();
            handler();
            lock.lock();
            continue;
        }

        cv_.wait_until(lock, stoken, t->expiry, [this, &t] {
            return t->cancelled.load();
            });
    }
}