#pragma once

#include <inspectable.h>

class ServiceHooks {
public:

	auto Install(::IInspectable& target) noexcept -> bool;

private:

	constexpr ServiceHooks() noexcept = default;

	using QueryInterfaceFunc = auto(*)(void*, ::IID const& riid, void** ppvObject) -> ::HRESULT;
	using GetIidsFunc = auto(*)(void*, ::ULONG* iidCount, ::IID** iids) -> ::HRESULT;

	template<auto&>
	friend consteval auto MakeServiceHooks() -> ServiceHooks;

	QueryInterfaceFunc queryInterfaceFunc;
	GetIidsFunc getIidsFunc;
};

template<auto& instancePtr>
consteval auto MakeServiceHooks() -> ServiceHooks {

	auto hooks = ServiceHooks{};

	hooks.queryInterfaceFunc = [](void*, ::IID const& riid, void** ppvObject) static -> ::HRESULT {

		return instancePtr->QueryInterface(riid, ppvObject);
	};

	hooks.getIidsFunc = [](void*, ::ULONG* iidCount, ::IID** iids) static -> ::HRESULT {

		return instancePtr->GetIids(iidCount, iids);
	};

	return hooks;
}
