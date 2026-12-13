#include "pch.h"
#include "GameConfig.h"

#include "Core/IO/File.h"
#include "Core/Util/Scope.h"

using namespace Citrine;
using namespace Minecraft::Bedrock;

namespace {

	auto LoadGameConfig(std::filesystem::path const& path, GameConfig& gameConfig, std::string& buffer) -> StorageOperationResult {

		auto file = File{ path, FileMode::OpenExisting, FileAccess::Read, FileShare::Read | FileShare::Delete };
		if (!file) {

			return {

				(file.LastError() == ERROR_FILE_NOT_FOUND) ? StorageError::NotFound : StorageError::OpeningFailed,
				::HRESULT_FROM_WIN32(file.LastError())
			};
		}

		if (!file.ReadToEnd(buffer))
			return { StorageError::ReadingFailed, ::HRESULT_FROM_WIN32(file.LastError()) };

		if (auto ec = glz::read<glz::opts{ .error_on_unknown_keys = false }>(gameConfig, buffer); ec)
			return { StorageError::DeserializationFailed };

		return {};
	}

	auto SaveGameConfig(std::filesystem::path const& path, GameConfig const& gameConfig, std::string& buffer) -> StorageOperationResult {

		auto tempFile = File{ path.native() + L".tmp", FileMode::OpenAlways, FileAccess::Write | FileAccess::Delete, FileShare::Read | FileShare::Delete };
		if (!tempFile)
			return { StorageError::OpeningFailed, ::HRESULT_FROM_WIN32(tempFile.LastError()) };

		auto deleteTempFile = ScopeExit{ [&tempFile] { tempFile.Delete(); } };

		if (auto ec = glz::write<glz::opts{ .prettify = true }>(gameConfig, buffer); ec)
			return { StorageError::SerializationFailed };

		if (!tempFile.Write(buffer) || !tempFile.Truncate())
			return { StorageError::WritingFailed, ::HRESULT_FROM_WIN32(tempFile.LastError()) };

		if (!tempFile.Rename(path, true))
			return { StorageError::WritingFailed, ::HRESULT_FROM_WIN32(tempFile.LastError()) };

		deleteTempFile.Release();
		return {};
	}
}

namespace Citrine::Minecraft::Bedrock {

	auto GameConfig::Load(std::filesystem::path const& path) -> std::expected<GameConfig, StorageErrorInfo> {

		auto gameConfig = std::expected<GameConfig, StorageErrorInfo>{};

		auto buffer = std::string{};
		auto result = LoadGameConfig(path, *gameConfig, buffer);

		if (!result)
			gameConfig = std::unexpected{ result.ErrorInfo };
		return gameConfig;
	}

	auto GameConfig::Load(std::filesystem::path const& path, OperationCallback callback) -> std::expected<GameConfig, StorageErrorInfo> {

		auto gameConfig = std::expected<GameConfig, StorageErrorInfo>{};

		auto buffer = std::string{};
		auto result = LoadGameConfig(path, *gameConfig, buffer);

		callback(result, buffer);

		if (!result)
			gameConfig = std::unexpected{ result.ErrorInfo };
		return gameConfig;
	}

	auto GameConfig::Save(this GameConfig const& gameConfig, std::filesystem::path const& path) -> std::expected<void, StorageErrorInfo> {

		auto buffer = std::string{};
		auto result = SaveGameConfig(path, gameConfig, buffer);

		if (!result)
			return std::unexpected{ result.ErrorInfo };
		return {};
	}

	auto GameConfig::Save(this GameConfig const& gameConfig, std::filesystem::path const& path, OperationCallback callback) -> std::expected<void, StorageErrorInfo> {

		auto buffer = std::string{};
		auto result = SaveGameConfig(path, gameConfig, buffer);

		callback(result, buffer);

		if (!result)
			return std::unexpected{ result.ErrorInfo };
		return {};
	}
}