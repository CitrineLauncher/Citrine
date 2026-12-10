#pragma once

#include "TaskPromise.h"
#include "LazyTask.h"

namespace Citrine {

	template<typename T = void>
	class [[nodiscard]] Task {
	public:

		using promise_type = TaskPromise<T>;

		constexpr Task() noexcept = default;

		constexpr Task(std::nullptr_t) noexcept : handle(nullptr) {}

		Task(std::coroutine_handle<promise_type> handle) noexcept
			
			: handle(handle)
		{
			handle.promise().Start();
		}

		explicit Task(LazyTask<T>&& lazyTask) noexcept

			: handle(std::exchange(lazyTask.handle, nullptr))
		{
			handle.promise().TryStart();
		}

		Task(Task const&) = delete;
		auto operator=(Task const&) = delete;

		Task(Task&& other) noexcept

			: handle(std::exchange(other.handle, nullptr))
		{}

		auto operator=(Task&& other) noexcept -> Task& {

			Task{ std::move(other) }.swap(*this);
			return *this;
		}

		auto operator=(std::nullptr_t) noexcept -> Task& {

			Task{ nullptr }.swap(*this);
			return *this;
		}

		explicit operator bool() const noexcept {

			return bool{ handle };
		}

		auto Cancel() -> void {

			handle.promise().Cancel();
		}

		auto IsCancelled() noexcept -> bool {

			return handle.promise().IsCancelled();
		}

		auto IsReady() noexcept -> bool {

			return handle.promise().AwaitReady();
		}

		template<typename Self>
		auto ResumeAgile(this Self&& self) -> decltype(auto) {

			self.handle.promise().ResumeAgile();
			return std::forward_like<Self>(self);
		}

		class Awaitable : public TaskAwaiterBase<T> {
		public:

			using TaskAwaiterBase<T>::TaskAwaiterBase;

			auto await_ready() const noexcept -> bool {

				return this->GetPromise().AwaitReady();
			}

			template<typename Promise>
			auto await_suspend(std::coroutine_handle<Promise> continuation) noexcept -> bool {

				this->SetCanceller(continuation, cancellerRevoker);
				return this->GetPromise().AwaitSuspend(continuation);
			}

			auto await_resume() -> decltype(auto) {

				return std::move(this->GetPromise()).GetResult();
			}

		private:

			Awaitable::CancellerRevoker cancellerRevoker;
		};

		auto operator co_await() && -> Awaitable {

			return { handle };
		}

		auto swap(Task& other) noexcept -> void {

			std::swap(handle, other.handle);
		}

		~Task() {

			Abandon();
		}

	private:

		auto Abandon() noexcept -> void {

			if (handle)
				handle.promise().Abandon();
		}

		std::coroutine_handle<promise_type> handle{ nullptr };
	};

	template<typename T>
	Task(LazyTask<T>) -> Task<T>;
}