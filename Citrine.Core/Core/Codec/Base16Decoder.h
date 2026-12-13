#pragma once

#include "Common.h"

#include "Core/Util/Append.h"

#include <array>
#include <vector>
#include <string>
#include <bit>
#include <algorithm>

namespace Citrine {

	class Base16Decoder {
	public:

		static constexpr auto DecodedSize(std::size_t inSize) noexcept -> std::size_t {

			return ValidateInputSize(inSize) ? CalculateOutputSize(inSize) : 0;
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto Decode(auto in, auto* out) noexcept -> decltype(out)
			requires(std::size(in) == 2)
		{
			return DecodeTwoBytes<Alphabet>(in, out);
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto Decode(auto const* in, std::size_t inSize, auto* out) noexcept -> decltype(out) {

			return ValidateInputSize(inSize) ? DecodeBytes<Alphabet>(in, inSize, out) : nullptr;
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto Decode(auto const* in, std::size_t inSize, std::vector<std::uint8_t>& output) -> bool {

			output.clear();
			return Decode<Alphabet>(in, inSize, AppendTo(output));
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto Decode(auto const* in, std::size_t inSize, AppendTo<std::vector<std::uint8_t>> output) -> bool {

			if (!ValidateInputSize(inSize))
				return false;

			auto const oldSize = output->size();
			auto const newSize = oldSize + CalculateOutputSize(inSize);

			output->resize(newSize);
			if (!DecodeBytes<Alphabet>(in, inSize, output->data() + oldSize)) {

				output->resize(oldSize);
				return false;
			}
			return true;
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto Decode(auto const* in, std::size_t inSize, std::string& output) -> bool {

			output.clear();
			return Decode<Alphabet>(in, inSize, AppendTo(output));
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto Decode(auto const* in, std::size_t inSize, AppendTo<std::string> output) -> bool {

			if (!ValidateInputSize(inSize))
				return false;

			auto const oldSize = output->size();
			auto const newSize = oldSize + CalculateOutputSize(inSize);

			output->resize_and_overwrite(newSize, [&](char* data, std::size_t size) {

				return DecodeBytes<Alphabet>(in, inSize, data + oldSize) ? size : oldSize;
			});
			return output->size() > oldSize || inSize == 0;
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto Validate(auto in) noexcept -> bool
			requires(std::size(in) == 2)
		{
			return ValidateTwoBytes<Alphabet>(in);
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto Validate(auto const* in, std::size_t inSize) noexcept -> bool {

			return ValidateInputSize(inSize) && ValidateBytes<Alphabet>(in, inSize);
		}

	private:

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto DecodeTable0 = [] static {

			auto decodeTable = std::array<std::uint16_t, 256>{};
			std::ranges::fill(decodeTable, std::uint16_t{ 0xFFFF });
			for (auto i = 0uz; i < 16; ++i) {

				auto value = static_cast<std::uint16_t>(static_cast<std::uint16_t>(i) << 12);
				if constexpr (std::endian::native == std::endian::little)
					value = std::byteswap(value);

				for (auto ch : Alphabet[i])
					decodeTable[ch] = value;
			}
			return decodeTable;
		}();

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto DecodeTable1 = [] static {

			auto decodeTable = std::array<std::uint16_t, 256>{};
			std::ranges::fill(decodeTable, std::uint16_t{ 0xFFFF });
			for (auto i = 0uz; i < 16; ++i) {

				auto value = static_cast<std::uint16_t>(static_cast<std::uint16_t>(i) << 8);
				if constexpr (std::endian::native == std::endian::little)
					value = std::byteswap(value);

				for (auto ch : Alphabet[i])
					decodeTable[ch] = value;
			}
			return decodeTable;
		}();

		template<std::size_t Count> requires (Count == 1)
		struct Decoded {

			constexpr auto Copy(auto* out) const noexcept -> auto* {

				std::copy(Data, Data + Count, out);
				return out + Count;
			}

			constexpr explicit operator bool() const noexcept {

				return std::bit_cast<std::uint16_t>(Data) != 0xFFFF;
			}

			static constexpr auto Size = Count;
			std::uint8_t Data[2];
		};

		static constexpr auto ValidateInputSize(std::size_t inSize) noexcept -> bool {

			return (inSize & 1) == 0;
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto ValidateTwoBytes(auto in) noexcept -> bool {

			auto a = std::bit_cast<std::uint8_t>(in[0]);
			auto b = std::bit_cast<std::uint8_t>(in[1]);

			auto decoded = std::bit_cast<Decoded<1>, std::uint16_t>(DecodeTable0<Alphabet>[a] | DecodeTable1<Alphabet>[b]);
			return bool{ decoded };
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto ValidateBytes(auto const* in, std::size_t inSize) noexcept -> bool {

			for (auto const end = in + inSize; in < end;) {

				auto a = std::bit_cast<std::uint8_t>(in[0]);
				auto b = std::bit_cast<std::uint8_t>(in[1]);
				in += 2;

				auto decoded = std::bit_cast<Decoded<1>, std::uint16_t>(DecodeTable0<Alphabet>[a] | DecodeTable1<Alphabet>[b]);
				if (!decoded) return false;
			}
			return true;
		}

		static constexpr auto CalculateOutputSize(std::size_t inSize) noexcept -> std::size_t {

			return inSize >> 1;
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto DecodeTwoBytes(auto in, auto* out) noexcept -> decltype(out) {

			auto a = std::bit_cast<std::uint8_t>(in[0]);
			auto b = std::bit_cast<std::uint8_t>(in[1]);

			auto decoded = std::bit_cast<Decoded<1>, std::uint16_t>(DecodeTable0<Alphabet>[a] | DecodeTable1<Alphabet>[b]);
			return decoded ? decoded.Copy(out) : nullptr;
		}

		template<IsCodecAlphabet<16> auto const& Alphabet>
		static constexpr auto DecodeBytes(auto const* in, std::size_t inSize, auto* out) noexcept -> decltype(out) {

			for (auto const end = in + inSize; in < end;) {

				auto a = std::bit_cast<std::uint8_t>(in[0]);
				auto b = std::bit_cast<std::uint8_t>(in[1]);
				in += 2;

				auto decoded = std::bit_cast<Decoded<1>, std::uint16_t>(DecodeTable0<Alphabet>[a] | DecodeTable1<Alphabet>[b]);
				if (!decoded) return nullptr;
				out = decoded.Copy(out);
			}

			return out;
		}
	};
}