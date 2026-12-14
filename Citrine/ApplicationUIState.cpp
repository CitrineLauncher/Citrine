#include "pch.h"
#include "ApplicationUIState.h"

namespace Citrine {

	auto ApplicationUIState::Initialize(std::filesystem::path const& path) -> void {

		storage.Open(path);

		if (!storage.Load())
			storage.Save();
	}

	auto ApplicationUIState::Save() -> StorageOperationResult {

		return storage.Save();
	}

	auto ApplicationUIState::Close() -> void {

		storage.Close();
	}
}