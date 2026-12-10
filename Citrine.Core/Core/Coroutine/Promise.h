#pragma once

#include <cstdint>
#include <coroutine>
#include <atomic>
#include <winrt/base.h>

namespace Citrine {

	class PromiseBase {
	protected:

		struct StateSentinel {

			operator void* (this StateSentinel self) noexcept {

				return reinterpret_cast<void*>(self.Value);
			}

			std::uintptr_t Value{};
		};
	};

	class CancellablePromiseBase : public PromiseBase, public winrt::cancellable_promise {
	public:

		CancellablePromiseBase() noexcept {

			enable_cancellation_propagation(true);
		}

		CancellablePromiseBase(CancellablePromiseBase const&) = delete;
		auto operator=(CancellablePromiseBase const&) = delete;

		auto set_canceller(canceller_t canceller, void* param) -> bool {

			auto expected = static_cast<void*>(nullptr);

			cancellerParam = param;
			if (!cancellerState.compare_exchange_strong(expected, reinterpret_cast<void*>(canceller), std::memory_order::release, std::memory_order::relaxed)) {

				canceller(param);
				return true;
			}
			return false;
		}

		auto revoke_canceller() -> void {

			auto existing = cancellerState.load(std::memory_order::relaxed);
			do {

				while (existing == CancellerState::Cancelling) {

					std::this_thread::yield();
					existing = cancellerState.load(std::memory_order::relaxed);
				}

				if (existing == CancellerState::Cancelled) {

					std::atomic_thread_fence(std::memory_order::acquire);
					break;
				}

			} while (!cancellerState.compare_exchange_weak(existing, nullptr, std::memory_order::acquire, std::memory_order::relaxed));
		}

		auto Cancel() -> void {

			auto canceller = cancellerState.load(std::memory_order::relaxed);
			do {

				if (canceller == CancellerState::Cancelling || canceller == CancellerState::Cancelled)
					return;

			} while (!cancellerState.compare_exchange_weak(canceller, CancellerState::Cancelling, std::memory_order::acquire, std::memory_order::relaxed));

			struct Lock {

				~Lock() noexcept {

					promise.cancellerState.store(CancellerState::Cancelled, std::memory_order::release);
				}

				CancellablePromiseBase& promise;
			};

			auto lock = Lock{ *this };
			if (canceller) {

				reinterpret_cast<canceller_t>(canceller)(cancellerParam);
			}

			cancellable_promise::cancel();
		}

	private:

		struct CancellerState {

			static constexpr auto Cancelling = StateSentinel{ 1 };
			static constexpr auto Cancelled = StateSentinel{ 2 };
		};

		std::atomic<void*> cancellerState{ nullptr };
		void* cancellerParam{ nullptr };
	};

	class CancellableAwaiterBase {
	public:

		CancellableAwaiterBase() noexcept = default;

		CancellableAwaiterBase(CancellableAwaiterBase const&) = delete;
		auto operator=(CancellableAwaiterBase const&) = delete;

	protected:

		class CancellerRevoker {
		public:

			~CancellerRevoker() {

				if (awaiter)
					awaiter->RevokeCanceller();
			}

		private:

			friend CancellableAwaiterBase;

			CancellableAwaiterBase* awaiter{ nullptr };
		};

		template<typename Promise>
		auto SetCanceller(this auto& self, std::coroutine_handle<Promise> canceller, CancellerRevoker& revoker) -> bool {

			revoker.awaiter = &self;

			if constexpr (std::derived_from<Promise, CancellablePromiseBase>) {

				self.promise = &canceller.promise();
				return self.enable_cancellation(self.promise);
			}
			else if constexpr (std::derived_from<Promise, winrt::cancellable_promise>) {

				self.winRTPromise = &canceller.promise();
				self.enable_cancellation(self.winRTPromise);

				return false;
			}
			else {

				return false;
			}
		}

		auto RevokeCanceller() -> void {

			if (promise) {

				promise->revoke_canceller();
			}
			else if (winRTPromise) {

				winRTPromise->revoke_canceller();
			}
		}

	private:

		CancellablePromiseBase* promise{ nullptr };
		winrt::cancellable_promise* winRTPromise{ nullptr };
	};
}