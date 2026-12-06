//#pragma once
//#include <chrono>
//#include <condition_variable>
//#include <functional>
//#include <iostream>
//#include <memory>
//#include <mutex>
//#include <queue>
//#include <thread>
//#include <unordered_map>
//
//class CTimerManager
//{
//public:
//    using Clock = std::chrono::steady_clock;
//
//    CTimerManager()
//    {
//        worker_ = std::jthread([this](std::stop_token stoken) {
//            Run(stoken);
//            });
//    }
//
//    ~CTimerManager()
//    {
//        Stop();
//    }
//
//    static CTimerManager* GetInstance()
//    {
//        static CTimerManager instance;
//		return &instance;
//    }
//
//    uint64_t Start(std::chrono::milliseconds dur, std::function<void()> handler)
//    {
//        std::lock_guard lock(mtx_);
//
//        uint64_t id = ++last_id_;
//        auto t = std::make_shared<Timer>(id, Clock::now() + dur, std::move(handler));
//
//        timers_[id] = t;
//        pq_.push(t);
//
//        cv_.notify_all();
//        return id;
//    }
//
//    void Canel(uint64_t id)
//    {
//        std::lock_guard lock(mtx_);
//        if (auto it = timers_.find(id); it != timers_.end()) {
//            it->second->cancelled.store(true);
//        }
//        cv_.notify_all();
//    }
//
//    void Stop()
//    {
//        cv_.notify_all();
//        worker_.request_stop();
//    }
//
//private:
//    struct Timer
//    {
//        uint64_t id;
//        Clock::time_point expiry;
//        std::function<void()> handler;
//        std::atomic<bool> cancelled{ false };
//
//        Timer(uint64_t id_, Clock::time_point exp, std::function<void()> h)
//            : id(id_), expiry(exp), handler(std::move(h))
//        {
//        }
//    };
//
//    struct CompareExpiry
//    {
//        bool operator()(const std::shared_ptr<Timer>& a,
//            const std::shared_ptr<Timer>& b) const
//        {
//            return a->expiry > b->expiry;
//        }
//    };
//
//    void Run(std::stop_token stoken)
//    {
//        std::unique_lock lock(mtx_);
//
//        while (!stoken.stop_requested()) {
//
//            if (pq_.empty()) {
//                cv_.wait(lock, stoken, [this] {
//                    return !pq_.empty();
//                });
//                continue;
//            }
//
//            auto t = pq_.top();
//
//            if (t->cancelled.load()) {
//                pq_.pop();
//                timers_.erase(t->id);
//                continue;
//            }
//
//            auto now = Clock::now();
//            if (now >= t->expiry) {
//                pq_.pop();
//                timers_.erase(t->id);
//
//                auto handler = t->handler;
//                lock.unlock();
//                handler();
//                lock.lock();
//                continue;
//            }
//
//            cv_.wait_until(lock, stoken, t->expiry, [this, &t] {
//                return t->cancelled.load();
//            });
//        }
//    }
//
//    std::jthread worker_;
//    std::condition_variable_any cv_;
//    std::mutex mtx_;
//
//    std::priority_queue<
//        std::shared_ptr<Timer>,
//        std::vector<std::shared_ptr<Timer>>,
//        CompareExpiry
//    > pq_;
//
//    std::unordered_map<uint64_t, std::shared_ptr<Timer>> timers_;
//
//    uint64_t last_id_ = 0;
//};
//
//
//
//
//
//
//
//
//
//
////
////
////
////
////
////
////
////#include <mutex>
////#include <chrono>
////#include <condition_variable>
////#include <atomic>
////#include <future>
////
////class CDeadlineTimer
////{
////private:
////	std::mutex m_mtx;
////	std::condition_variable m_cv;
////	std::future<void> m_future;
////	std::function<void()> m_action;
////	std::atomic<bool> m_stop;
////	std::atomic<bool> m_update;
////	//std::atomic<bool> m_running;
////public:
////	CDeadlineTimer() :m_stop(false), m_update(false)/*, m_running(false)*/ {}
////	~CDeadlineTimer() { stop(); }
////
////	void run(std::function<void()> action, const std::chrono::milliseconds& ms);
////
////	void run_oneshot(std::function<void()> action, const std::chrono::milliseconds& ms);
////
////	void stop();
////};
//
////class SingleDeadlineTimer
////{
////public:
////    using Clock = std::chrono::steady_clock;
////
////    SingleDeadlineTimer() = default;
////
////    ~SingleDeadlineTimer()
////    {
////        stop();
////    }
////
////    // 正確に「呼び出し時点から duration 後」に発火する
////    void expires_after(std::chrono::milliseconds dur, std::function<void()> handler)
////    {
////        // ① 先に期限を計算して保存する（ここが重要）
////        const auto target = Clock::now() + dur;
////
////        // ② 古いスレッドを停止（時間が進んでも target は変わらない）
////        stop();
////
////        // ③ 新しい期限とハンドラをセット
////        {
////            std::lock_guard lock(mtx_);
////            expiry_ = target;
////            handler_ = std::move(handler);
////            cancelled_.store(false);
////        }
////
////        // ④ 新しい worker スレッドを起動
////        worker_ = std::jthread([this](std::stop_token stoken) {
////            run(stoken);
////            });
////    }
////
////    // Cancel → スレッド停止
////    void cancel()
////    {
////        stop();
////    }
////
////    // 完全停止
////    void stop()
////    {
////        if (worker_.joinable()) {
////            worker_.request_stop();
////            cv_.notify_all();
////            worker_.join();
////        }
////    }
////
////private:
////    void run(std::stop_token stoken)
////    {
////        std::unique_lock lock(mtx_);
////
////        while (!stoken.stop_requested()) {
////
////            if (cancelled_.load() || !handler_) {
////                return;  // 即終了
////            }
////
////            auto now = Clock::now();
////            if (now >= expiry_) {
////                auto handler = handler_;
////                handler_ = nullptr;
////
////                lock.unlock();
////                handler();
////                lock.lock();
////                return;  // 単一タイマーなので終了
////            }
////
////            cv_.wait_until(lock, expiry_, stoken);
////        }
////    }
////
////    std::jthread worker_;
////    std::condition_variable_any cv_;
////    std::mutex mtx_;
////
////    Clock::time_point expiry_{};
////    std::function<void()> handler_{ nullptr };
////    std::atomic<bool> cancelled_{ false };
////};
//
