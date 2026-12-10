#include "pch.h"
#include "CryptoKeyStore.h"

#include "Core/Unicode/Utf.h"

#include <ncrypt.h>

#include <wil/resource.h>

namespace {

	auto GetKeyStorageProvider() -> std::expected<::NCRYPT_PROV_HANDLE, std::int32_t> {

		static auto provider = [] static -> std::expected<wil::unique_ncrypt_prov, ::SECURITY_STATUS> {

			auto provider = wil::unique_ncrypt_prov{};

			auto status = ::NCryptOpenStorageProvider(&provider, MS_KEY_STORAGE_PROVIDER, 0);
			if (status != ERROR_SUCCESS)
				return std::unexpected{ status };

			return provider;
		}();

		if (!provider)
			return std::unexpected{ provider.error() };

		return provider->get();
	};

	template<typename T>
	auto SetKeyProperty(::NCRYPT_KEY_HANDLE key, wchar_t const* property, T const& value) -> ::SECURITY_STATUS {

		auto byteSpan = [&] {

			if constexpr (std::same_as<T, ::DWORD>) {

				auto data = reinterpret_cast<std::uint8_t const*>(&value);
				auto size = sizeof(value);

				return std::span{ data, size };
			}
			else if constexpr (std::same_as<T, std::wstring>) {

				auto data = reinterpret_cast<std::uint8_t const*>(value.data());
				auto size = (value.size() + 1) * sizeof(wchar_t);

				return std::span{ data, size };
			}
			else {

				static_assert(false, "Unsupported type");
			}
		}();

		auto status = ::NCryptSetProperty(
			key,
			property,
			const_cast<::PBYTE>(byteSpan.data()),
			static_cast<::DWORD>(byteSpan.size()),
			0
		);

		return status;
	}

	template<typename T>
	auto GetKeyProperty(::NCRYPT_KEY_HANDLE key, wchar_t const* property, T& value) -> ::SECURITY_STATUS {

		if constexpr (std::same_as<T, ::DWORD>) {

			value = {};

			auto bytesReceived = ::DWORD{};
			auto status = ::NCryptGetProperty(
				key,
				property,
				reinterpret_cast<::PBYTE>(&value),
				static_cast<::DWORD>(sizeof(value)),
				&bytesReceived,
				0
			);

			return status;
		}
		else if constexpr (std::same_as<T, std::wstring>) {

			value.clear();

			auto byteSize = ::DWORD{};
			auto status = ::NCryptGetProperty(
				key,
				property,
				nullptr,
				0,
				&byteSize,
				0
			);

			if (status != ERROR_SUCCESS)
				return status;

			value.resize_and_overwrite(byteSize / sizeof(wchar_t), [&](wchar_t* data, std::size_t size) {

				auto bytesReceived = ::DWORD{};
				status = ::NCryptGetProperty(
					key,
					property,
					reinterpret_cast<::PBYTE>(data),
					static_cast<::DWORD>(size * sizeof(wchar_t)),
					&bytesReceived,
					0
				);

				return status == ERROR_SUCCESS
					? bytesReceived / sizeof(wchar_t)
					: 0;
			});

			if (value.ends_with(L'\0'))
				value.pop_back();

			return status;
		}
		else {

			static_assert(false, "Unsupported type");
		}
	}
}

namespace Citrine {

	auto CryptoKeyStore::CreateKey(std::string_view name, CryptoKeyDefinition&& definition, CryptoKey& key) -> std::expected<void, std::int32_t> {

		auto provider = GetKeyStorageProvider();
		if (!provider)
			return std::unexpected{ provider.error() };

		auto& expectedAlgorithmName = definition.AlgorithmName;
		auto& expectedCurveName = definition.CurveName;
		auto& expectedKeySize = definition.KeySize;
		auto& keySizePolicy = definition.KeySizePolicy;

		auto keyHandle = wil::unique_ncrypt_key{};
		auto status = ::NCryptCreatePersistedKey(
			*provider,
			&keyHandle,
			ToUtf16(expectedAlgorithmName).c_str(),
			ToUtf16(name).c_str(),
			0,
			0
		);

		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		if (!expectedCurveName.empty()) {

			status = SetKeyProperty(keyHandle.get(), NCRYPT_ECC_CURVE_NAME_PROPERTY, ToUtf16(expectedCurveName));
			if (status != ERROR_SUCCESS)
				return std::unexpected{ status };
		}

		if (keySizePolicy != CryptoKeySizePolicy::Ignore) {

			status = SetKeyProperty(keyHandle.get(), NCRYPT_LENGTH_PROPERTY, ::DWORD{ expectedKeySize });
			if (status != ERROR_SUCCESS)
				return std::unexpected{ status };
		}

		status = ::NCryptFinalizeKey(keyHandle.get(), 0);
		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		auto keySize = ::DWORD{};

		status = GetKeyProperty(keyHandle.get(), NCRYPT_LENGTH_PROPERTY, keySize);
		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		status = key.Initialize(
			keyHandle.release(),
			{
				.AlgorithmName = std::move(definition.AlgorithmName),
				.CurveName = std::move(definition.CurveName),
				.KeySize = keySize
			}
		);

		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		return {};
	}

	auto CryptoKeyStore::OpenKey(std::string_view name, CryptoKey& key) -> std::expected<void, std::int32_t> {

		auto provider = GetKeyStorageProvider();
		if (!provider)
			return std::unexpected{ provider.error() };

		auto keyHandle = wil::unique_ncrypt_key{};
		auto status = ::NCryptOpenKey(
			*provider,
			&keyHandle,
			ToUtf16(name).c_str(),
			0,
			0
		);

		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		auto algorithmName = std::wstring{};
		auto curveName = std::wstring{};
		auto keySize = ::DWORD{};

		status = GetKeyProperty(keyHandle.get(), NCRYPT_ALGORITHM_PROPERTY, algorithmName);
		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		status = GetKeyProperty(keyHandle.get(), NCRYPT_ECC_CURVE_NAME_PROPERTY, curveName);
		if (status != ERROR_SUCCESS && status != NTE_NOT_FOUND)
			return std::unexpected{ status };

		status = GetKeyProperty(keyHandle.get(), NCRYPT_LENGTH_PROPERTY, keySize);
		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		status = key.Initialize(
			keyHandle.release(),
			{
				.AlgorithmName = ToUtf8(algorithmName),
				.CurveName = ToUtf8(curveName),
				.KeySize = keySize
			}
		);

		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		return {};
	}

	auto CryptoKeyStore::OpenKey(std::string_view name, CryptoKeyDefinition&& definition, CryptoKey& key) -> std::expected<void, std::int32_t> {

		auto provider = GetKeyStorageProvider();
		if (!provider)
			return std::unexpected{ provider.error() };

		auto& expectedAlgorithmName = definition.AlgorithmName;
		auto& expectedCurveName = definition.CurveName;
		auto& expectedKeySize = definition.KeySize;
		auto& keySizePolicy = definition.KeySizePolicy;

		auto keyHandle = wil::unique_ncrypt_key{};
		auto status = ::NCryptOpenKey(
			*provider,
			&keyHandle,
			ToUtf16(name).c_str(),
			0,
			0
		);

		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		auto algorithmName = std::wstring{};
		auto curveName = std::wstring{};
		auto keySize = ::DWORD{};

		status = GetKeyProperty(keyHandle.get(), NCRYPT_ALGORITHM_PROPERTY, algorithmName);
		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		status = GetKeyProperty(keyHandle.get(), NCRYPT_ECC_CURVE_NAME_PROPERTY, curveName);
		if (status != ERROR_SUCCESS && status != NTE_NOT_FOUND)
			return std::unexpected{ status };

		status = GetKeyProperty(keyHandle.get(), NCRYPT_LENGTH_PROPERTY, keySize);
		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		if (ToUtf8(algorithmName) != expectedAlgorithmName)
			return std::unexpected{ NTE_BAD_DATA };

		if (!expectedCurveName.empty() && ToUtf8(curveName) != expectedCurveName)
			return std::unexpected{ NTE_BAD_DATA };

		if (keySizePolicy == CryptoKeySizePolicy::Strict && keySize != expectedKeySize)
			return std::unexpected{ NTE_BAD_DATA };

		status = key.Initialize(
			keyHandle.release(),
			{
				.AlgorithmName = std::move(definition.AlgorithmName),
				.CurveName = std::move(definition.CurveName),
				.KeySize = keySize
			}
		);

		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		return {};
	}

	auto CryptoKeyStore::DeleteKey(std::string_view name) -> std::expected<void, std::int32_t> {

		auto provider = GetKeyStorageProvider();
		if (!provider)
			return std::unexpected{ provider.error() };

		auto keyHandle = wil::unique_ncrypt_key{};
		auto status = ::NCryptOpenKey(
			*provider,
			&keyHandle,
			ToUtf16(name).c_str(),
			0,
			0
		);

		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		status = ::NCryptDeleteKey(keyHandle.get(), 0);
		if (status != ERROR_SUCCESS)
			return std::unexpected{ status };

		keyHandle.release();

		return {};
	}
}