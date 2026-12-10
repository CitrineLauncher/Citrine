#pragma once

#include <expected>
#include <string>
#include <span>

#include <wil/resource.h>

namespace Citrine {

	enum struct DataProtectionScope {

		Unknown,
		CurrentUser,
		LocalMachine
	};

	using DataProtectionBuffer = wil::unique_hlocal_array_ptr<std::uint8_t>;

	struct DataProtection {

		static auto ProtectData(std::span<std::uint8_t const> data, DataProtectionScope scope) noexcept -> std::expected<DataProtectionBuffer, std::int32_t>;
		static auto UnprotectData(std::span<std::uint8_t const> data) noexcept -> std::expected<DataProtectionBuffer, std::int32_t>;
	};
}