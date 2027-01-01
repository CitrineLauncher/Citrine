#pragma once

#include <span>

#include <inspectable.h>

class IService {
public:

	virtual auto Initialize() -> ::HRESULT = 0;
	virtual auto GetServiceGuids() -> std::span<::GUID const> = 0;
	virtual auto IsActive() -> bool = 0;
	virtual auto InstallHooks(::IInspectable& target) -> bool = 0;
	virtual auto QueryInterface(::IID const& riid, void** ppvObject) -> ::HRESULT = 0;
	virtual auto GetIids(::ULONG* iidCount, ::IID** iids) -> ::HRESULT = 0;
};