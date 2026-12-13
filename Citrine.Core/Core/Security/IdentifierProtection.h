#pragma once

#include "Core/Crypto/CryptoKey.h"

#include <memory>
#include <optional>
#include <string>

namespace Citrine {

	class IdentifierProtectionKey final : public CryptoKey {
	public:

		static auto KeyDefinition() -> CryptoKeyDefinition;

		using CryptoKey::CryptoKey;

	private:

		friend class IdentifierProtection;

		auto OnInitialize() -> std::int32_t final override;
		auto OnClose() noexcept -> void final override;

		struct DerivedKeys;
		struct DerivedKeysDeleter {

			static auto operator()(DerivedKeys* derivedKeys) noexcept -> void;
		};

		std::unique_ptr<DerivedKeys, DerivedKeysDeleter> derivedKeys{ nullptr };
	};

	class IdentifierProtection {
	public:

		static auto ProtectIdentifier(std::string_view identifier, IdentifierProtectionKey const& key) -> std::string;
		static auto UnprotectIdentifier(std::string_view cipherText, IdentifierProtectionKey const& key) -> std::optional<std::string>;
		static auto PseudonymizeIdentifier(std::string_view identifier, IdentifierProtectionKey const& key) -> std::string;
	};
}
