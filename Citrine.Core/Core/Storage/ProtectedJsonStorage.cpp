#include "pch.h"
#include "ProtectedJsonStorage.h"

namespace Citrine {

	auto ProtectedJsonStorageBase::Open(std::filesystem::path const& path, DataProtectionScope scope) -> StorageOperationResult {

		if (!file.Open(path, FileMode::OpenAlways, FileAccess::ReadWrite))
			return { StorageError::OpeningFailed, ::HRESULT_FROM_WIN32(file.LastError()) };

		protectionScope = scope;
		return {};
	}

	auto ProtectedJsonStorageBase::Load(ParseAction parseAction) -> StorageOperationResult {

		if (!file)
			return { StorageError::NotOpen };

		auto blob = std::string{};
		file.SeekToBegin();
		if (!file.ReadToEnd(blob))
			return { StorageError::ReadingFailed, ::HRESULT_FROM_WIN32(file.LastError()) };

		auto json = DataProtection::UnprotectData({ reinterpret_cast<std::uint8_t const*>(blob.data()), blob.size() });
		if (!json)
			return { StorageError::DecryptionFailed, json.error() };

		if (auto ec = parseAction({ reinterpret_cast<char const*>(json->data()), json->size() }))
			return { StorageError::DeserializationFailed };

		return {};
	}

	auto ProtectedJsonStorageBase::Save(SerializeAction serializeAction) -> StorageOperationResult {

		if (!file)
			return { StorageError::NotOpen };

		auto json = std::string{};
		if (auto ec = serializeAction(json))
			return { StorageError::SerializationFailed };

		auto blob = DataProtection::ProtectData({ reinterpret_cast<std::uint8_t const*>(json.data()), json.size() }, protectionScope);
		if (!blob)
			return { StorageError::EncryptionFailed, blob.error() };

		file.SeekToBegin();
		if (!file.Write(*blob) || !file.Truncate())
			return { StorageError::WritingFailed, ::HRESULT_FROM_WIN32(file.LastError()) };

		return {};
	}

	auto ProtectedJsonStorageBase::Clear(ClearAction clearAction) -> StorageOperationResult {

		if (!file)
			return { StorageError::NotOpen };

		clearAction();

		file.SeekToBegin();
		if (!file.Truncate())
			return { StorageError::WritingFailed, ::HRESULT_FROM_WIN32(file.LastError()) };

		return {};
	}

	auto ProtectedJsonStorageBase::IsOpen() const noexcept -> bool {

		return file.IsOpen();
	}

	ProtectedJsonStorageBase::operator bool() const noexcept {

		return IsOpen();
	}

	auto ProtectedJsonStorageBase::Close() noexcept -> void {

		file.Close();
		protectionScope = {};
	}
}