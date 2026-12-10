#pragma once

#include "CryptoKey.h"

#include <string>
#include <expected>

namespace Citrine {

	class CryptoKeyStore {
	public:

		static auto CreateKey(std::string_view name, CryptoKeyDefinition definition) -> std::expected<CryptoKey, std::int32_t> {

			auto key = CryptoKey{};

			auto result = CreateKey(name, std::move(definition), key);
			if (!result)
				return std::unexpected{ result.error() };

			return key;
		}

		template<typename KeyT>
		static auto CreateKey(std::string_view name) -> std::expected<KeyT, std::int32_t> {

			auto key = KeyT{};

			auto result = CreateKey(name, KeyT::KeyDefinition(), key);
			if (!result)
				return std::unexpected{ result.error() };

			return key;
		}

		static auto OpenKey(std::string_view name) -> std::expected<CryptoKey, std::int32_t> {

			auto key = CryptoKey{};

			auto result = OpenKey(name, key);
			if (!result)
				return std::unexpected{ result.error() };

			return key;
		}

		static auto OpenKey(std::string_view name, CryptoKeyDefinition definition) -> std::expected<CryptoKey, std::int32_t> {

			auto key = CryptoKey{};

			auto result = OpenKey(name, std::move(definition), key);
			if (!result)
				return std::unexpected{ result.error() };

			return key;
		}

		template<typename KeyT>
		static auto OpenKey(std::string_view name) -> std::expected<KeyT, std::int32_t> {

			auto key = KeyT{};

			auto result = OpenKey(name, KeyT::KeyDefinition(), key);
			if (!result)
				return std::unexpected{ result.error() };

			return key;
		}

		static auto DeleteKey(std::string_view name) -> std::expected<void, std::int32_t>;

	private:

		static auto CreateKey(std::string_view name, CryptoKeyDefinition&& definition, CryptoKey& key) -> std::expected<void, std::int32_t>;
		static auto OpenKey(std::string_view name, CryptoKey& key) -> std::expected<void, std::int32_t>;
		static auto OpenKey(std::string_view name, CryptoKeyDefinition&& definition, CryptoKey& key) -> std::expected<void, std::int32_t>;
	};
}
