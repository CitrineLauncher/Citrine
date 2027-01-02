#pragma once

#include "Common.h"

#include <string_view>

#include <Unknwn.h>

struct __declspec(uuid("396c99a7-2c48-494c-8174-6700a7d22f93")) IGameActivationInterop : ::IUnknown {

	virtual auto SetGameWindow(::HWND window) noexcept -> ::HRESULT = 0;
	virtual auto NotifyGameActivation(std::wstring_view argument, bool& handled) noexcept -> ::HRESULT = 0;
};

inline constexpr auto IID_IGameActivationInterop = ::IID(__uuidof(IGameActivationInterop));
inline constexpr auto CLSID_GameActivationInterop = ::CLSID("79fd0482-164a-4c39-b620-870a0443b2c3"_Guid);