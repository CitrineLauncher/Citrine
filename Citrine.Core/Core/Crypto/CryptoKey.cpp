#include "pch.h"
#include "CryptoKey.h"

#include "Core/Unicode/Utf.h"

#include <ncrypt.h>

namespace Citrine {

    CryptoKeyDefinition::CryptoKeyDefinition(StringParameter algorithmName)

        : AlgorithmName(std::move(algorithmName))
    {}

    CryptoKeyDefinition::CryptoKeyDefinition(std::wstring_view algorithmName)

        : AlgorithmName(ToUtf8(algorithmName))
    {}

    CryptoKeyDefinition::CryptoKeyDefinition(StringParameter algorithmName, std::uint32_t keySize, CryptoKeySizePolicy keySizePolicy)

        : AlgorithmName(std::move(algorithmName))
        , KeySize(keySize)
        , KeySizePolicy(keySizePolicy)
    {}

    CryptoKeyDefinition::CryptoKeyDefinition(std::wstring_view algorithmName, std::uint32_t keySize, CryptoKeySizePolicy keySizePolicy)

        : AlgorithmName(ToUtf8(algorithmName))
        , KeySize(keySize)
        , KeySizePolicy(keySizePolicy)
    {}

    CryptoKeyDefinition::CryptoKeyDefinition(StringParameter algorithmName, StringParameter curveName)

        : AlgorithmName(std::move(algorithmName))
        , CurveName(std::move(curveName))
    {}

    CryptoKeyDefinition::CryptoKeyDefinition(std::wstring_view algorithmName, std::wstring_view curveName)

        : AlgorithmName(ToUtf8(algorithmName))
        , CurveName(ToUtf8(curveName))
    {}

    CryptoKey::CryptoKey(CryptoKey&& other) noexcept
    
        : handle(std::exchange(other.handle, {}))
        , metadata(std::exchange(other.metadata, {}))
    {}

    auto CryptoKey::operator=(CryptoKey&& other) noexcept -> CryptoKey& {

        if (this != &other) {

            Close();
            handle = std::exchange(other.handle, {});
            metadata = std::exchange(other.metadata, {});
        }
        return *this;
    }

    auto CryptoKey::Metadata() const noexcept -> CryptoKeyMetadata const& {

        return metadata;
    }

    auto CryptoKey::IsOpen() const noexcept -> bool {

        return static_cast<bool>(handle);
    }

    CryptoKey::operator bool() const noexcept {

        return IsOpen();
    }

    auto CryptoKey::Delete() noexcept -> std::expected<void, std::int32_t> {

        if (!IsOpen())
            return std::unexpected{ NTE_INVALID_HANDLE };

        auto status = ::NCryptDeleteKey(handle, 0);
        if (status != ERROR_SUCCESS)
            return std::unexpected{ status };

        {
            handle = {};
            metadata = {};
            OnClose();
        }
        return {};
    }

    auto CryptoKey::Close() noexcept -> void {

        if (IsOpen()) {

            ::NCryptFreeObject(handle);
            handle = {};
            metadata = {};
            OnClose();
        }
    }

    auto CryptoKey::NativeHandle() const noexcept -> HandleType {

        return handle;
    }

    auto CryptoKey::Initialize(HandleType handle, CryptoKeyMetadata&& metadata) -> std::int32_t {

        this->handle = handle;
        this->metadata = std::move(metadata);
        return OnInitialize();
    }

    auto CryptoKey::OnInitialize() -> std::int32_t {

        return ERROR_SUCCESS;
    }

    auto CryptoKey::OnClose() -> void {

    }

    CryptoKey::~CryptoKey() noexcept {

        if (handle)
            ::NCryptFreeObject(handle);
    }
}