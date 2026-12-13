#pragma once

#include "Core/Util/Concepts.h"
#include "Core/Util/StringLiteral.h"
#include "Core/Util/FormatInteger.h"

#include <compare>
#include <format>
#include <algorithm>

namespace Citrine {

	enum struct StorageError {

		None,
		NotOpen,
		NotFound,
		OpeningFailed,
		ReadingFailed,
		WritingFailed,
		SerializationFailed,
		DeserializationFailed,
		EncryptionFailed,
		DecryptionFailed
	};

	struct StorageErrorInfo {

		constexpr auto operator==(StorageError value) const noexcept -> bool {

			return Error == value;
		}

		StorageError Error{};
		std::int32_t ExtendedErrorCode{};
	};

	struct StorageOperationResult {

		constexpr StorageOperationResult() noexcept = default;

		constexpr StorageOperationResult(StorageError error, std::int32_t extendedErrorCode = 0) noexcept

			: ErrorInfo{ error, extendedErrorCode }
		{}

		explicit constexpr operator bool() const noexcept {

			return ErrorInfo == StorageError::None;
		}

		constexpr auto operator==(StorageError value) const noexcept -> bool {

			return ErrorInfo == value;
		}

		StorageErrorInfo ErrorInfo;
	};
}

namespace std {

	template<::Citrine::IsAnyOf<char, wchar_t> CharT>
	struct formatter<::Citrine::StorageError, CharT> : formatter<int, CharT> {

		constexpr auto parse(std::basic_format_parse_context<CharT>& ctx) const -> auto {

			return ctx.begin();
		}

		auto format(::Citrine::StorageError error, auto& ctx) const -> auto {

			using enum ::Citrine::StorageError;

			auto str = std::string_view{};
			switch (error) {
			case NotOpen:				str = "NotOpen";				break;
			case NotFound:				str = "NotFound";				break;
			case OpeningFailed:			str = "OpeningFailed";			break;
			case ReadingFailed:			str = "ReadingFailed";			break;
			case WritingFailed:			str = "WritingFailed";			break;
			case SerializationFailed:	str = "SerializationFailed";	break;
			case DeserializationFailed:	str = "DeserializationFailed";	break;
			case EncryptionFailed:		str = "EncryptionFailed";		break;
			case DecryptionFailed:		str = "DecryptionFailed";		break;
			}

			if (!str.empty())
				return std::ranges::copy(str, ctx.out()).out;
			else
				return std::ranges::copy(::Citrine::FormatInteger<CharT>(std::to_underlying(error)), ctx.out()).out;
		}
	};


	template<::Citrine::IsAnyOf<char, wchar_t> CharT>
	struct formatter<::Citrine::StorageErrorInfo, CharT> {

		static constexpr auto FormatStr = ::Citrine::StringLiteralCast<CharT>(
			"(Error: {}, ExtendedErrorCode: {})"
		);

		constexpr auto parse(std::basic_format_parse_context<CharT>& ctx) const -> auto {

			return ctx.begin();
		}

		auto format(::Citrine::StorageErrorInfo const& info, auto& ctx) const -> auto {

			return format_to(ctx.out(), FormatStr, info.Error, info.ExtendedErrorCode);
		}
	};
}