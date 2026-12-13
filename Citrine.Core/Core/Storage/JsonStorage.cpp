#include "pch.h"
#include "JsonStorage.h"

namespace Citrine {

	auto JsonStorageBase::Open(std::filesystem::path const& path) -> StorageOperationResult {

		if (!file.Open(path, FileMode::OpenAlways, FileAccess::ReadWrite))
			return { StorageError::OpeningFailed, ::HRESULT_FROM_WIN32(file.LastError()) };

		return {};
	}

	auto JsonStorageBase::Load(ParseAction parseAction) -> StorageOperationResult {

		if (!file)
			return { StorageError::NotOpen };

		file.SeekToBegin();
		if (!file.ReadToEnd(buffer))
			return { StorageError::ReadingFailed, ::HRESULT_FROM_WIN32(file.LastError()) };

		if (auto ec = parseAction(buffer))
			return { StorageError::DeserializationFailed };

		return {};
	}

	auto JsonStorageBase::Load(ParseAction parseAction, OperationCallback&& callback) -> StorageOperationResult {

		auto result = Load(std::move(parseAction));
		callback(result, buffer);
		return result;
	}

	auto JsonStorageBase::Save(SerializeAction serializeAction) -> StorageOperationResult {

		if (!file)
			return { StorageError::NotOpen };

		if (auto ec = serializeAction(buffer))
			return { StorageError::SerializationFailed };

		file.SeekToBegin();
		if (!file.Write(buffer) || !file.Truncate())
			return { StorageError::WritingFailed, ::HRESULT_FROM_WIN32(file.LastError()) };

		return {};
	}

	auto JsonStorageBase::Save(SerializeAction serializeAction, OperationCallback&& callback) -> StorageOperationResult {

		auto result = Save(std::move(serializeAction));
		callback(result, buffer);
		return result;
	}

	auto JsonStorageBase::Clear(ClearAction clearAction) -> StorageOperationResult {

		if (!file)
			return { StorageError::NotOpen };

		clearAction();

		file.SeekToBegin();
		if (!file.Truncate())
			return { StorageError::WritingFailed, ::HRESULT_FROM_WIN32(file.LastError()) };

		return {};
	}

	auto JsonStorageBase::IsOpen() const noexcept -> bool {

		return file.IsOpen();
	}

	JsonStorageBase::operator bool() const noexcept {

		return IsOpen();
	}

	auto JsonStorageBase::Close() noexcept -> void {

		file.Close();
	}
}