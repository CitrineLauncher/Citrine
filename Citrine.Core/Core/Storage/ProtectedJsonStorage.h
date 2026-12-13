#pragma once

#include "Common.h"
#include "StorageBase.h"

#include "Core/IO/File.h"
#include "Core/Security/DataProtection.h"

#include <string>
#include <concepts>
#include <functional>

#include <glaze/json.hpp>

namespace Citrine {

	class ProtectedJsonStorageBase : StorageBase {
	public:

		auto Open(std::filesystem::path const& path, DataProtectionScope scope) -> StorageOperationResult;
		auto IsOpen() const noexcept -> bool;
		explicit operator bool() const noexcept;
		auto Close() noexcept -> void;

	protected:

		ProtectedJsonStorageBase() noexcept = default;

		ProtectedJsonStorageBase(ProtectedJsonStorageBase const&) = delete;
		auto operator=(ProtectedJsonStorageBase const&) = delete;

		using Base = ProtectedJsonStorageBase;

		class ParseAction : public ActionBase<ParseAction> {
		public:

			using ActionBase::ActionBase;

			template<typename T>
			auto Execute(T& obj, std::string_view json) const -> glz::error_ctx {

				return glz::read<glz::opts{ .null_terminated = false, .error_on_unknown_keys = false }>(obj, json);
			}
		};

		class SerializeAction : public ActionBase<SerializeAction> {
		public:

			using ActionBase::ActionBase;

			template<typename T>
			auto Execute(T const& obj, std::string& json) const -> glz::error_ctx {

				return glz::write<glz::opts{}>(obj, json);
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
		auto Save(SerializeAction serializeAction) -> StorageOperationResult;
		auto Clear(ClearAction clearAction) -> StorageOperationResult;

		File file;
		DataProtectionScope protectionScope{};
	};

	template<std::default_initializable T>
	class ProtectedJsonStorage : public ProtectedJsonStorageBase {
	public:

		using Base::Base;

		auto Load() -> StorageOperationResult {

			return Base::Load(obj);
		}

		auto Save() -> StorageOperationResult {

			return Base::Save(obj);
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
