#pragma once

#include <utility>
#include <algorithm>

namespace Citrine {

	template<std::size_t, std::size_t...>
	struct CodecAlphabet;

	template<std::size_t N>
	struct CodecAlphabet<N> {

		struct Letter {

			constexpr operator std::uint8_t() const noexcept {

				return Value[0];
			}

			constexpr auto begin() const noexcept -> std::uint8_t const* {

				return std::data(Value);
			}

			constexpr auto end() const noexcept -> std::uint8_t const* {

				return begin() + std::size(Value);
			}

			std::uint8_t Value[1];
		};

		constexpr auto operator[](std::size_t index) const noexcept -> Letter {

			return { Letters[index] };
		}

		static constexpr auto Size = N;
		std::uint8_t Letters[N];
	};

	template<std::size_t N, std::size_t Count>
	struct CodecAlphabet<N, Count> {

		struct Letters {

			constexpr auto begin() const noexcept -> std::uint8_t const* {

				return std::data(Values);
			}

			constexpr auto end() const noexcept -> std::uint8_t const* {

				return begin() + std::size(Values);
			}

			std::uint8_t Values[Count];
		};

		constexpr auto operator[](std::size_t index) const noexcept -> Letters {

			return [&]<std::size_t... I>(std::index_sequence<I...>) -> Letters {

				return { Alphabets[I]->Letters[index]... };

			}(std::make_index_sequence<Count>());
		}

		static constexpr auto Size = N;
		CodecAlphabet<N> const* Alphabets[Count];
	};

	template<std::size_t N, std::size_t... CountL, std::size_t... CountR>
	consteval auto operator|(CodecAlphabet<N, CountL...> const& left, CodecAlphabet<N, CountR...> const& right) -> auto {

		if constexpr (sizeof...(CountL) == 0 || sizeof...(CountR) == 0) {

			constexpr auto transform = []<std::size_t... Count>(CodecAlphabet<N, Count...> const& alphabet) static -> decltype(auto) {

				if constexpr (sizeof...(Count) == 0)
					return CodecAlphabet<N, 1>{ &alphabet };
				else
					return (alphabet);
			};
			return operator|(transform(left), transform(right));
		}
		else {

			constexpr auto countL = (CountL + ...);
			constexpr auto countR = (CountR + ...);
			auto combined = CodecAlphabet<N, countL + countR>{};

			auto out = combined.Alphabets;
			out = std::ranges::copy(left.Alphabets, out).out;
			out = std::ranges::copy(right.Alphabets, out).out;

			return combined;
		}
	}

	template<typename T, std::size_t N>
	concept IsCodecAlphabet = requires(T t) {

		[]<std::size_t... Count>(CodecAlphabet<N, Count...> const&) {}(t);
	};
}