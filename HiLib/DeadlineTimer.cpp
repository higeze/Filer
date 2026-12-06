//#include "DeadlineTimer.h"
//#include "ThreadPool.h"
//
//void CDeadlineTimer::run(std::function<void()> action, const std::chrono::milliseconds& ms)
//{
//	if (m_future.valid() && m_future.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
//		std::lock_guard<std::mutex> guard(m_mtx);
//		m_action = action;
//		m_cv.notify_one();
//	} else {
//		m_action = action;
//		auto fun = [this, ms]
//		{
//			std::unique_lock<std::mutex> lock(m_mtx);
//			while (!m_stop.load()) {
//				auto abs_time = std::chrono::steady_clock::now() + ms;
//				auto status = m_cv.wait_until(lock, abs_time);
//				if (status == std::cv_status::timeout) { // timeout
//					auto act = m_action;
//					lock.unlock();
//					if (act) {
//						act();
//					}
//					break;
//				} else if (m_stop.load()) { // no_timeout. stop
//					break;
//				}
//			}
//			return;
//		};
//		m_future = CThreadPool::GetInstance()->enqueue(FILE_LINE_FUNC, 0, fun);
//	}
//}
//
//void CDeadlineTimer::run_oneshot(std::function<void()> action, const std::chrono::milliseconds& ms)
//{
//	// Thread started, not finished
//	if (m_future.valid() && m_future.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
//		std::lock_guard<std::mutex> guard(m_mtx);
//		m_action = action;
//	} else {
//		m_action = action;
//		auto fun = [this, ms]()
//		{
//			std::this_thread::sleep_for(ms);
//			std::function<void()> act;
//			{
//				std::lock_guard<std::mutex> guard(m_mtx);
//				if (m_action && !m_stop.load()) {
//					act = m_action;
//				}
//			}
//			if (act) {
//				act();
//			}
//			return;
//		};
//		m_future = CThreadPool::GetInstance()->enqueue(FILE_LINE_FUNC, 0, fun);
//	}
//}
//
//void CDeadlineTimer::stop()
//{
//    std::future<void> future;
//
//    {
//        std::lock_guard<std::mutex> lock(m_mtx);
//
//        m_stop.store(true);
//        m_cv.notify_one();
//
//        if (m_future.valid()) {
//            future = std::move(m_future);
//        }
//    }
//
//    if (future.valid()) {
//        future.get();
//    }
//
//    m_stop.store(false);
//}
//
