#pragma once

#include <inspectable.h>

#include <winrt/base.h>

template<typename D, typename... I>
struct ServiceImpl : winrt::implements<D, ::IInspectable, I...> {

	auto GetIids(::ULONG* iidCount, ::IID** iids) noexcept -> ::HRESULT {

		static constexpr auto interfaces = std::array{ __uuidof(::IInspectable), __uuidof(I)... };

		if (!iidCount || !iids)
			return E_POINTER;

		*iidCount = 0;
		*iids = nullptr;

		try {

			std::tie(*iidCount, *iids) = winrt::detach_abi(winrt::com_array(interfaces));
		}
		catch (winrt::hresult_error const& e) {

			return e.code();
		}
		return S_OK;
	}

	auto GetRuntimeClassName(::HSTRING* className) noexcept -> ::HRESULT {

		*className = nullptr;
		return S_OK;
	}

	auto GetTrustLevel(::TrustLevel* trustLevel) noexcept -> ::HRESULT {

		*trustLevel = ::BaseTrust;
		return S_OK;
	}
};