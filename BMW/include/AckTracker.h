#pragma once

#include <cmath>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <type_traits>
#include <chrono>
#include "Interrupt.h"
#include "cadef.h"


class AckTracker {
	struct State
	{
		std::mutex mut;
		std::condition_variable_any cond;
		std::size_t remaining{0};
		bool failed{false};
		bool aborted{false};
	};

	struct InterruptGuard
	{
		State& s;
		bool completed{false};
		~InterruptGuard() {
			if( !completed ) s.aborted = true;
		}
	};

	std::shared_ptr<State> state_ = std::make_shared<State>();

	template<typename T>
	static bool matches(T const& desired, T const& value) {
		if constexpr ( std::is_floating_point_v<T>) {
			return std::abs( desired - value) <= static_cast<T>( 1e-6 );
		} else {
			return desired == value;
		}
	}

public:
	auto expect() {
		{
			std::lock_guard lk(state_->mut);
			state_->remaining++;
		}
		return [state = state_](int status) {
			bool wake = false;
			{
				std::lock_guard lk(state->mut);
				if( status != ECA_NORMAL ) {
					state->failed = true;
					wake = true;
				} else if (--state->remaining == 0) {
					wake = true;
				}
			}
			if(wake) state->cond.notify_all();
		};
	}
	template<typename T>
	auto check(T const desired) {
		{
			std::lock_guard lk(state_->mut);
			state_->remaining++;
		}
		return [state = state_, desired](int status, T value) {
			bool wake = false;
			{
				std::lock_guard lk(state->mut);
				if( state->aborted == true) return;
				if( status != ECA_NORMAL || !matches(desired, value) ) {
					state->failed = true;
					wake = true;
				} else if (--state->remaining == 0) {
					wake = true;
				}
			}
			if(wake) state->cond.notify_all();
		};
	}

	template<typename InterruptibleFn>
	bool wait(InterruptibleFn&& interruptible_wait) {
		std::unique_lock lk(state_->mut);
		InterruptGuard guard{*state_};

		interruptible_wait(state_->cond, lk, [this] {
			return state_->remaining == 0 || state_->failed;
		});
		bool success= !state_->failed && state_->remaining == 0;
		if( success ) {
			guard.completed = true;
		}
		return success;
	}
	template<typename InterruptibleFn, typename Rep, typename Period>
	bool wait_for(InterruptibleFn&& interruptible_wait, std::chrono::duration<Rep, Period> const& timeout) {
		std::unique_lock lk(state_->mut);
		InterruptGuard guard{*state_};

		interruptible_wait(state_->cond, lk, timeout, [this] {
			return state_->remaining == 0 || state_->failed;
		});

		bool success= !state_->failed && state_->remaining == 0;
		if( success ) {
			guard.completed = true;
		}
		return success;
	}

};
