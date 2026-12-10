#pragma once

#include "Core/Util/Param.h"

#include <string>
#include <memory>
#include <optional>
#include <expected>

namespace Citrine {

    enum struct CryptoKeySizePolicy {

        Ignore,
        Hint,
        Strict
    };

    struct CryptoKeyDefinition {

        constexpr CryptoKeyDefinition() = default;

        CryptoKeyDefinition(StringParameter algorithmName);
        CryptoKeyDefinition(std::wstring_view algorithmName);

        CryptoKeyDefinition(StringParameter algorithmName, std::uint32_t keySize, CryptoKeySizePolicy keySizePolicy);
        CryptoKeyDefinition(std::wstring_view algorithmName, std::uint32_t keySize, CryptoKeySizePolicy keySizePolicy);

        CryptoKeyDefinition(StringParameter algorithmName, StringParameter curveName);
        CryptoKeyDefinition(std::wstring_view algorithmName, std::wstring_view curveName);

        std::string AlgorithmName;
        std::string CurveName;
        std::uint32_t KeySize{};
        CryptoKeySizePolicy KeySizePolicy{};
    };

    struct CryptoKeyMetadata {

        std::string AlgorithmName;
        std::string CurveName;
        std::uint32_t KeySize{};
    };

    class CryptoKey {
    public:

        using HandleType = std::uintptr_t;

        constexpr CryptoKey() noexcept {}

        CryptoKey(CryptoKey const&) = delete;
        auto operator=(CryptoKey const&) = delete;

        CryptoKey(CryptoKey&& other) noexcept;
        auto operator=(CryptoKey&& other) noexcept -> CryptoKey&;

        auto Metadata() const noexcept -> CryptoKeyMetadata const&;

        auto Delete() noexcept -> std::expected<void, std::int32_t>;

        auto IsOpen() const noexcept -> bool;
        explicit operator bool() const noexcept;
        auto Close() noexcept -> void;

        auto NativeHandle() const noexcept -> HandleType;

        ~CryptoKey() noexcept;

    private:

        friend class CryptoKeyStore;

        auto Initialize(HandleType handle, CryptoKeyMetadata&& metadata) -> std::int32_t;

        virtual auto OnInitialize() -> std::int32_t;
        virtual auto OnClose() -> void;

        HandleType handle{};
        CryptoKeyMetadata metadata;
    };
}