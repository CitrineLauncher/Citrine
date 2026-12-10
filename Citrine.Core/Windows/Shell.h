#pragma once

#include "Core/Coroutine/Task.h"
#include "Core/Environment/EnvironmentVariable.h"

#include <string>
#include <expected>
#include <filesystem>
#include <vector>

#include <wil/resource.h>

namespace Citrine::Windows {

	template<typename T = void>
	using ShellResult = std::expected<T, std::int32_t>;

	template<typename T = void>
	using AsyncShellResult = Task<ShellResult<T>>;

	class Shell {
	public:

		static auto OpenFolderAsync(std::filesystem::path path) -> AsyncShellResult<>;
		static auto ExecuteAsync(std::filesystem::path path, std::string_view arguments = {}, bool runAsAdmin = false, std::vector<EnvironmentVariable> envVariables = {}) -> AsyncShellResult<wil::unique_process_handle>;
		static auto ExecuteViaExplorerAsync(std::filesystem::path path, std::string_view arguments = {}, bool runAsAdmin = false) -> AsyncShellResult<>;
		static auto CreateShortcut(std::filesystem::path const& path, std::filesystem::path const& targetPath, std::string_view arguments, std::string_view aumid) -> ShellResult<>;
	};
}
