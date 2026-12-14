#pragma once

#include "Core/Storage/JsonStorage.h"

#include <map>

#include <glaze/json.hpp>

namespace Citrine {

	class ApplicationUIState {
	public:

		using TabSelectionsT = std::map<std::string, std::string, std::less<>>;
	
		template<typename Self>
		auto TabSelections(this Self& self) noexcept -> auto& {

			return std::forward_like<Self&>(self.storage->TabSelections);
		}

		auto Save() -> StorageOperationResult;
		auto Close() -> void;

	private:

		constexpr ApplicationUIState() = default;

		ApplicationUIState(ApplicationUIState const&) = delete;
		auto operator=(ApplicationUIState const&) = delete;

		auto Initialize(std::filesystem::path const& path) -> void;

		friend class ApplicationData;

		struct StateData {

			TabSelectionsT TabSelections;
		};

		friend struct ::glz::meta<StateData>;

		JsonStorage<StateData> storage;
	};
}

namespace glz {

	template<>
	struct meta<::Citrine::ApplicationUIState::StateData> {

		using T = ::Citrine::ApplicationUIState::StateData;

		static constexpr auto value = object(
			"TabSelections", &T::TabSelections
		);
	};
}
