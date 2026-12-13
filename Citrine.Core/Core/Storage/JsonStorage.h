#pragma once

#include "Common.h"
#include "StorageBase.h"

#include "Core/IO/File.h"

#include <string>
#include <concepts>
#include <functional>

#include <glaze/json.hpp>

namespace Citrine {

	class JsonStorageBase : StorageBase {
	public:

		using OperationCallback = std::move_only_function<auto(StorageOperationResult, std::string const&) -> void>;

		auto Open(std::filesystem::path const& path) -> StorageOperationResult;
		auto IsOpen() const noexcept -> bool;
		explicit operator bool() const noexcept;
		auto Close() noexcept -> void;

	protected:

		JsonStorageBase() noexcept = default;

		JsonStorageBase(JsonStorageBase const&) = delete;
		auto operator=(JsonStorageBase const&) = delete;

		using Base = JsonStorageBase;

		class ParseAction : public ActionBase<ParseAction> {
		public:

			using ActionBase::ActionBase;

			template<typename T>
			auto Execute(T& obj, std::string const& json) const -> glz::error_ctx {

				return glz::read<glz::opts{ .error_on_unknown_keys = false }>(obj, json);
			}
		};

		class SerializeAction : public ActionBase<SerializeAction> {
		public:

			using ActionBase::ActionBase;

			template<typename T>
			auto Execute(T const& obj, std::string& json) const -> glz::error_ctx {

				return glz::write<glz::opts{ .prettify = true }>(obj, json);
			}
		};

		class ClearAction : public ActionBase<ClearAction> {
		public:

			using ActionBase::ActionBase;

			template<typename T>
			auto Execute(T& obj) const -> void {

				obj = {};
			}
		};

		auto Load(ParseAction parseAction) -> StorageOperationResult;
		auto Load(ParseAction parseAction, OperationCallback&& callback) -> StorageOperationResult;

		auto Save(SerializeAction serializeAction) -> StorageOperationResult;
		auto Save(SerializeAction serializeAction, OperationCallback&& callback) -> StorageOperationResult;

		auto Clear(ClearAction clearAction) -> StorageOperationResult;

		File file;
		std::string buffer;
	};

	template<std::default_initializable T>
	class JsonStorage : public JsonStorageBase {
	public:

		using Base::Base;

		auto Load() -> StorageOperationResult {

			return Base::Load(obj);
		}

		auto Load(OperationCallback callback) -> StorageOperationResult {

			return Base::Load(obj, std::move(callback));
		}

		auto Save() -> StorageOperationResult {

			return Base::Save(obj);
		}

		auto Save(OperationCallback callback) -> StorageOperationResult {

			return Base::Save(obj, std::move(callback));
		}

		auto Clear() -> StorageOperationResult {

			return Base::Clear(obj);
		}

		template<typename Self>
		auto operator*(this Self&& self) noexcept -> decltype(auto) {

			return std::forward_like<Self&>(self.obj);
		}

		template<typename Self>
		auto operator->(this Self&& self) noexcept -> auto {

			return std::addressof(std::forward_like<Self&>(self.obj));
		}

	private:

		T obj{};
	};
}
