#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <future>
#include <stdexcept>
#include <chrono>

struct thread_interrupted : std::exception {};

class interrupt_flag
{
	template<typename Lockable>
	struct custom_lock {
		interrupt_flag* self;
		Lockable& lk;
		custom_lock(interrupt_flag* self_,
				    std::condition_variable_any& cond,
					Lockable& lk_) : self(self_), lk(lk_)
		{
			self->set_clear_mutex.lock();
			self->thread_cond_any=&cond;
		}
		void unlock()
		{
			lk.unlock();
			self->set_clear_mutex.unlock();
		}
		void lock()
		{
			std::lock(self->set_clear_mutex, lk);
		}
		~custom_lock()
		{
			self->thread_cond_any = nullptr;
			self->set_clear_mutex.unlock();
		}
	};


	std::atomic<bool> flag;
	std::condition_variable* thread_cond;
	std::condition_variable_any* thread_cond_any;
	std::mutex set_clear_mutex;
public:
	interrupt_flag();
	void set();
	bool is_set();
	void set_condition_variable(std::condition_variable& cv);
	void clear_condition_variable();

	template<typename Lockable>
	void wait(std::condition_variable_any& cv, Lockable& lk);

	template<typename Lockable, typename Clock, typename Duration>
	std::cv_status wait_until(std::condition_variable_any& cv, Lockable& lk, std::chrono::time_point<Clock, Duration> const& abs_time);

	template<typename Lockable, typename Clock, typename Duration, typename Predicate>
	bool wait_until(std::condition_variable_any& cv, Lockable& lk, std::chrono::time_point<Clock, Duration> const& abs_time, Predicate pred);


	template<typename Lockable, typename Rep, typename Period>
	std::cv_status wait_for(std::condition_variable_any& cv, Lockable& lk, std::chrono::duration<Rep, Period> const& rel_time);

	template<typename Lockable, typename Rep, typename Period, typename Predicate>
	bool wait_for(std::condition_variable_any& cv, Lockable& lk, std::chrono::duration<Rep, Period> const& rel_time, Predicate pred);

	struct clear_cv_on_destruct
	{
		~clear_cv_on_destruct();
	};
};

inline thread_local interrupt_flag this_thread_interrupt_flag;

inline void interruption_point()
{
	if(this_thread_interrupt_flag.is_set())
	{
		throw thread_interrupted();
	}
};

template<typename Lockable>
void interruptible_wait(std::condition_variable_any& cv, Lockable& lk)
{
	this_thread_interrupt_flag.wait(cv, lk);
}

template<typename Lockable, typename Predicate>
void interruptible_wait(std::condition_variable_any& cv, Lockable& lk, Predicate pred)
{
	interruption_point();
	while(!pred()) {
		interruptible_wait(cv, lk);
	}
}

template<typename Lockable, typename Clock, typename Duration>
std::cv_status interruptible_wait_until(std::condition_variable_any& cv, Lockable& lk, std::chrono::time_point<Clock, Duration> const& abs_time)
{
	return this_thread_interrupt_flag.wait_until(cv, lk, abs_time);
}

template<typename Lockable, typename Clock, typename Duration, typename Predicate>
bool interruptible_wait_until(std::condition_variable_any& cv, Lockable& lk, std::chrono::time_point<Clock, Duration> const& abs_time, Predicate pred)
{
	return this_thread_interrupt_flag.wait_until(cv, lk, abs_time, std::move(pred));
}


template<typename Lockable, typename Rep, typename Period>
std::cv_status interruptible_wait_for(std::condition_variable_any& cv, Lockable& lk, std::chrono::duration<Rep, Period> const& rel_time)
{
	return this_thread_interrupt_flag.wait_for(cv, lk, rel_time);
}

template<typename Lockable, typename Rep, typename Period, typename Predicate>
bool interruptible_wait_for(std::condition_variable_any& cv, Lockable& lk, std::chrono::duration<Rep, Period> const& rel_time, Predicate pred)
{
	return this_thread_interrupt_flag.wait_for(cv, lk, rel_time, std::move(pred));
}


template<typename Lockable>
void interrupt_flag::wait(std::condition_variable_any& cv, Lockable& lk)
{
	custom_lock cl(this, cv, lk);
	interruption_point();
	cv.wait(cl);
	interruption_point();
}

template<typename Lockable, typename Clock, typename Duration>
std::cv_status interrupt_flag::wait_until(std::condition_variable_any& cv, Lockable& lk, std::chrono::time_point<Clock, Duration> const& abs_time)
{
	custom_lock cl(this, cv, lk);
	interruption_point();
	auto res = cv.wait_until(cl, abs_time);
	interruption_point();
	return res;
}

template<typename Lockable, typename Clock, typename Duration, typename Predicate>
bool interrupt_flag::wait_until(std::condition_variable_any& cv, Lockable& lk, std::chrono::time_point<Clock, Duration> const& abs_time, Predicate pred)
{
	interruption_point();
	while(!pred()) {
		if( wait_until(cv, lk, abs_time) == std::cv_status::timeout)
			return pred();
	}
	return true;
}


template<typename Lockable, typename Rep, typename Period>
std::cv_status interrupt_flag::wait_for(std::condition_variable_any& cv, Lockable& lk, std::chrono::duration<Rep, Period> const& rel_time)
{
	custom_lock cl(this, cv, lk);
	interruption_point();
	auto res = cv.wait_for(cl, rel_time);
	interruption_point();
	return res;
}

template<typename Lockable, typename Rep, typename Period, typename Predicate>
bool interrupt_flag::wait_for(std::condition_variable_any& cv, Lockable& lk, std::chrono::duration<Rep, Period> const& rel_time, Predicate pred)
{
	auto const deadline = std::chrono::steady_clock::now() + rel_time;
	return wait_until(cv, lk, deadline, std::move(pred));
}

