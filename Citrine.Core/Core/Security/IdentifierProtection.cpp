#include "pch.h"
#include "IdentifierProtection.h"

#include "Core/Util/StringLiteral.h"
#include "Core/Codec/Base64.h"
#include "Core/Codec/Base32Crockford.h"

#include <botan/aead.h>
#include <botan/mac.h>
#include <botan/system_rng.h>

#include <ncrypt.h>

namespace Citrine {

	struct IdentifierProtectionKey::DerivedKeys {

		std::array<std::uint8_t, 32> Aes256Key;
		std::array<std::uint8_t, 32> HmacSha256Key;
	};

	auto IdentifierProtectionKey::DerivedKeysDeleter::operator()(DerivedKeys* derivedKeys) noexcept -> void {

		delete derivedKeys;
	}

	auto IdentifierProtectionKey::KeyDefinition() -> CryptoKeyDefinition {

		return { NCRYPT_SP800108_CTR_HMAC_ALGORITHM, 256, CryptoKeySizePolicy::Hint };
	}

	auto IdentifierProtectionKey::OnInitialize() -> std::int32_t {

		auto deriveKey = [this](std::string_view label, std::span<std::uint8_t, 32> derivedKey) -> ::SECURITY_STATUS {

			constexpr auto makeParam = [](::ULONG type, auto const& value) static {

				auto view = std::span{ value };
				using ViewT = decltype(view);

				return NCryptBuffer{

					.cbBuffer = static_cast<::ULONG>(view.size_bytes()),
					.BufferType = type,
					.pvBuffer = const_cast<std::remove_const_t<typename ViewT::element_type>*>(view.data())
				};
			};

			auto params = std::to_array<NCryptBuffer>({

				makeParam(KDF_LABEL, label),
				makeParam(KDF_CONTEXT, "Citrine.IdentifierProtection"),
				makeParam(KDF_HASH_ALGORITHM, NCRYPT_SHA256_ALGORITHM)
			});

			auto paramsDesc = ::NCryptBufferDesc{

				.ulVersion = NCRYPTBUFFER_VERSION,
				.cBuffers = static_cast<::ULONG>(params.size()),
				.pBuffers = params.data()
			};

			auto bytesReceived = ::DWORD{};
			auto status = ::NCryptKeyDerivation(
				NativeHandle(),
				&paramsDesc,
				derivedKey.data(),
				static_cast<::ULONG>(derivedKey.size()),
				&bytesReceived,
				0
			);

			if (status == ERROR_SUCCESS && bytesReceived != derivedKey.size())
				return NTE_BAD_DATA;

			return status;
		};

		derivedKeys.reset(new DerivedKeys{});

		if (auto status = deriveKey("AES-256", derivedKeys->Aes256Key); status != ERROR_SUCCESS)
			return status;

		if (auto status = deriveKey("HMAC-SHA256", derivedKeys->HmacSha256Key); status != ERROR_SUCCESS)
			return status;

		return ERROR_SUCCESS;
	}

	auto IdentifierProtectionKey::OnClose() noexcept -> void {

		derivedKeys.reset();
	}

	auto IdentifierProtection::ProtectIdentifier(std::string_view identifier, IdentifierProtectionKey const& key) -> std::string {

		if (!key)
			throw std::invalid_argument{ "Invalid key" };

		auto blobSize = 12 + identifier.size() + 16;

		auto buffer = Botan::secure_vector<std::uint8_t>{};
		buffer.reserve(blobSize);
		buffer.assign_range(identifier);

		auto encryptor = Botan::AEAD_Mode::create("AES-256/GCM-SIV", Botan::Cipher_Dir::Encryption);
		auto nonce = Botan::system_rng().random_array<12>();

		encryptor->set_key(key.derivedKeys->Aes256Key);
		encryptor->start(nonce);

		encryptor->finish(buffer);
		buffer.insert_range(buffer.begin(), nonce);

		auto cipherText = std::string{};
		Base64::Encode(buffer, cipherText);
		return cipherText;
	}

	auto IdentifierProtection::UnprotectIdentifier(std::string_view cipherText, IdentifierProtectionKey const& key) -> std::optional<std::string> {

		if (!key)
			throw std::invalid_argument{ "Invalid key" };

		auto blobSize = Base64::DecodedSize(cipherText);
		if (blobSize < 28)
			return std::nullopt;

		auto buffer = Botan::secure_vector<std::uint8_t>{};
		buffer.resize(blobSize);
		if (!Base64::Decode(cipherText, buffer.data()))
			return std::nullopt;

		auto decryptor = Botan::AEAD_Mode::create("AES-256/GCM-SIV", Botan::Cipher_Dir::Decryption);
		auto nonce = std::span{ buffer.data(), 12 };

		decryptor->set_key(key.derivedKeys->Aes256Key);
		decryptor->start(nonce);

		try {

			buffer.erase(buffer.begin(), buffer.begin() + nonce.size());
			decryptor->finish(buffer);
		}
		catch (std::exception const&) {
		
			return std::nullopt;
		}

		auto identifier = std::string{};
		identifier.assign_range(buffer);
		return identifier;
	}

	auto IdentifierProtection::PseudonymizeIdentifier(std::string_view identifier, IdentifierProtectionKey const& key) -> std::string {

		if (!key)
			throw std::invalid_argument{ "Invalid key" };

		auto hmac = Botan::MessageAuthenticationCode::create("HMAC(SHA-256)");
		hmac->set_key(key.derivedKeys->HmacSha256Key);

		auto hmacTag = std::array<std::uint8_t, 32>{};
		hmac->update(identifier);
		hmac->final(hmacTag);

		auto pseudonymized = std::string{};
		Base32Crockford::EncodeUpper({ hmacTag.data(), 20 }, pseudonymized); // Take 20 bytes for a 32 char base32 string
		return pseudonymized;
	}
}