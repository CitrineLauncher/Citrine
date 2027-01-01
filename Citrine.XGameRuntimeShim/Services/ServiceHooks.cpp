#include "pch.h"
#include "ServiceHooks.h"

#include "Core/Util/Scope.h"

#include <shared_mutex>

#include <memoryapi.h>

using namespace Citrine;

namespace {

	using VTableEntry = auto(*)(void*, ...) -> ::HRESULT;

	struct VTable {

		static constexpr auto QueryInterface = 0;
		static constexpr auto AddRef = 1;
		static constexpr auto Release = 2;
		static constexpr auto GetIids = 3;
		static constexpr auto GetRuntimeClassName = 4;
		static constexpr auto GetTrustLevel = 5;

		static constexpr auto Size = 6;
	};

	auto installationMutex = std::shared_mutex{};
}

auto ServiceHooks::Install(::IInspectable& target) noexcept -> bool {

	auto lock = std::scoped_lock{ installationMutex };

	auto vTable = *reinterpret_cast<VTableEntry**>(&target);
	auto vTableSize = VTable::Size;

	auto oldProtection = ::DWORD{};
	if (!::VirtualProtect(vTable, sizeof(VTableEntry) * vTableSize, PAGE_READWRITE, &oldProtection))
		return false;

	auto restoreProtection = ScopeExit{ [&] { ::VirtualProtect(vTable, sizeof(VTableEntry) * vTableSize, oldProtection, &oldProtection); } };

	vTable[VTable::QueryInterface] = reinterpret_cast<VTableEntry>(queryInterfaceFunc);
	vTable[VTable::GetIids] = reinterpret_cast<VTableEntry>(getIidsFunc);

	return true;
}