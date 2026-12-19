#include "pch.h"
#include "MsixManifest.h"

#include <algorithm>

#include <pugixml.hpp>

namespace Citrine::Windows {

	class MsixManifest::Impl {
	public:

		Impl(Impl const&) = delete;
		auto operator=(Impl const&) = delete;

		static auto OpenFromFile(Citrine::File&& file) -> MsixOperationResult<MsixManifest> {

			auto impl = std::unique_ptr<Impl, ImplDeleter>{ new Impl{ std::move(file) } };
			auto result = impl->Initialize();

			if (!result)
				return result.error();
			return MsixManifest{ std::move(impl) };
		}

		static auto OpenFromBuffer(BufferHandle&& buffer, std::span<std::uint8_t> bufferSpan) -> MsixOperationResult<MsixManifest> {

			auto impl = std::unique_ptr<Impl, ImplDeleter>{ new Impl{} };
			auto result = impl->Initialize(std::move(buffer), bufferSpan);

			if (!result)
				return result.error();
			return MsixManifest{ std::move(impl) };
		}

		auto Identity() const noexcept -> PackageIdentity const& {

			return identity;
		}

		auto Application() const noexcept -> MsixApplication const& {

			return applications.front();
		}

		auto Applications() const noexcept -> std::vector<MsixApplication> const& {

			return applications;
		}

		auto TargetDeviceFamilies() const noexcept -> std::vector<MsixTargetDeviceFamily> const& {

			return targetDeviceFamilies;
		}

		auto PackageDependencies() const noexcept -> std::vector<MsixPackageDependency> const& {

			return packageDependencies;
		}

		auto OSPackageDependencies() const noexcept -> std::vector<MsixOSPackageDependency> const& {

			return osPackageDependencies;
		}

		auto HostRuntimeDependencies() const noexcept -> std::vector<MsixHostRuntimeDependency> const& {

			return hostRuntimeDependencies;
		}

		auto CustomInstallExtension() const noexcept -> std::optional<MsixCustomInstallExtension> const& {

			return customInstallExtension;
		}

		auto RemoveCustomInstallExtension() -> void {

			for (auto const& extensionElement : xmlDocument.child("Package").child("Extensions")) {

				if (std::string_view{ extensionElement.name() } != "desktop6:Extension")
					continue;

				if (std::string_view{ extensionElement.attribute("Category").as_string() } != "windows.customInstall")
					continue;

				extensionElement.parent().remove_child(extensionElement);
				break;
			}

			customInstallExtension.reset();
		}

		auto SaveToFile() -> MsixOperationResult<> {

			class Writer : public pugi::xml_writer {
			public:

				Writer(Citrine::File& file) : file(file) {}

				auto write(void const* data, std::size_t size) -> void final override {

					if (hasError)
						return;

					if (!file.Write({ reinterpret_cast<std::uint8_t const*>(data), size }))
						hasError = true;
				}

				auto HasError() const noexcept -> bool {

					return hasError;
				}

			private:

				Citrine::File& file;
				bool hasError = false;
			};

			if (!file)
				return MsixError::FileNotOpen;

			if (!file.SeekToBegin())
				return MsixError::WritingFailed;

			auto writer = Writer{ file };
			xmlDocument.save(writer);

			if (writer.HasError() || !file.Truncate())
				return MsixError::WritingFailed;

			return {};
		}

		auto DetachFile() noexcept -> Citrine::File {

			return std::move(file);
		}

	private:

		Impl() noexcept = default;

		Impl(Citrine::File&& file) noexcept

			: file(std::move(file))
		{}

		auto Initialize() -> MsixOperationResult<> {

			if (!file)
				return MsixError::FileNotOpen;

			auto buffer = std::string{};
			if (!file.SeekToBegin() || !file.ReadToEnd(buffer))
				return MsixError::ReadingFailed;

			auto bufferSpan = MakeBufferSpan(buffer);
			return Initialize(MakeBufferHandle(std::move(buffer)), bufferSpan);
		}

		auto Initialize(BufferHandle&& buffer, std::span<std::uint8_t> bufferSpan) -> MsixOperationResult<> {

			rawXmlBuffer = std::move(buffer);
			rawXml = bufferSpan;
			return Parse();
		}

		auto Parse() -> MsixOperationResult<> {

			if (!xmlDocument.load_buffer_inplace(rawXml.data(), rawXml.size()))
				return MsixError::ParsingFailed;

			if (auto result = ParseIdentityElement(); !result)
				return result.error();

			if (auto result = ParseApplicationsElement(); !result)
				return result.error();

			if (auto result = ParseDependenciesElement(); !result)
				return result.error();

			if (auto result = ParseCustomInstallExtensionElement(); !result)
				return result.error();

			return {};
		}

		auto ParseIdentityElement() -> MsixOperationResult<> {

			auto identityElement = xmlDocument.child("Package").child("Identity");
			if (!identityElement)
				return MsixError::ParsingFailed;

			auto nameAttribute = identityElement.attribute("Name");
			auto versionAttribute = identityElement.attribute("Version");
			auto architectureAttribute = identityElement.attribute("ProcessorArchitecture");
			auto resourceIdAttribute = identityElement.attribute("ResourceId");
			auto publisherAttribute = identityElement.attribute("Publisher");

			if (!nameAttribute || !versionAttribute || !architectureAttribute || !publisherAttribute)
				return MsixError::ParsingFailed;

			identity = PackageIdentity{
				nameAttribute.as_string(),
				versionAttribute.as_string(),
				architectureAttribute.as_string(),
				resourceIdAttribute.as_string(),
				publisherAttribute.as_string()
			};

			if (!identity.IsValid())
				return MsixError::ParsingFailed;

			return {};
		}

		auto ParseApplicationsElement() -> MsixOperationResult<> {

			auto applicationsElement = xmlDocument.child("Package").child("Applications");
			if (!applicationsElement)
				return MsixError::ParsingFailed;

			for (auto const& applicationElement : applicationsElement) {

				if (std::string_view{ applicationElement.name() } != "Application")
					return MsixError::ParsingFailed;

				auto idAttribute = applicationElement.attribute("Id");
				auto executableAttribute = applicationElement.attribute("Executable");
				auto entryPointAttribute = applicationElement.attribute("EntryPoint");

				if (!idAttribute)
					return MsixError::ParsingFailed;

				auto& application = applications.emplace_back();
				application.Id = idAttribute.as_string();
				application.Executable = executableAttribute.as_string();
				application.EntryPoint = entryPointAttribute.as_string();

				for (auto const& extensionElement : applicationElement.child("Extensions")) {

					if (std::string_view{ extensionElement.name() } != "uap:Extension")
						continue;

					if (std::string_view{ extensionElement.attribute("Category").as_string() } != "windows.fileTypeAssociation")
						continue;

					auto entryPoint = extensionElement.attribute("EntryPoint").as_string();

					auto fileTypeAssociationElement = extensionElement.first_child();
					if (!fileTypeAssociationElement)
						return MsixError::ParsingFailed;

					if (std::string_view{ fileTypeAssociationElement.name() } != "uap:FileTypeAssociation")
						return MsixError::ParsingFailed;

					for (auto const& fileTypeElement : fileTypeAssociationElement.child("uap:SupportedFileTypes")) {

						auto fileTypeText = fileTypeElement.text();
						if (!fileTypeText)
							return MsixError::ParsingFailed;

						application.AssociatedFileTypes.emplace_back(fileTypeText.as_string(), entryPoint);
					}

					if (fileTypeAssociationElement.next_sibling())
						return MsixError::ParsingFailed;
				}
			}

			if (applications.empty())
				return MsixError::ParsingFailed;

			return {};
		}

		auto ParseDependenciesElement() -> MsixOperationResult<> {

			for (auto const& dependencyElement : xmlDocument.child("Package").child("Dependencies")) {

				auto elementName = std::string_view{ dependencyElement.name() };
				if (elementName == "TargetDeviceFamily") {

					auto nameAttribute = dependencyElement.attribute("Name");
					auto minVersionAttribute = dependencyElement.attribute("MinVersion");
					auto maxVersionTestedAttribute = dependencyElement.attribute("MaxVersionTested");

					if (!nameAttribute || !minVersionAttribute || !maxVersionTestedAttribute)
						return MsixError::ParsingFailed;

					auto& targetDeviceFamily = targetDeviceFamilies.emplace_back();
					targetDeviceFamily.Name = nameAttribute.as_string();

					if (!DeviceFamilyVersion::Parse(minVersionAttribute.as_string(), targetDeviceFamily.MinVersion))
						return MsixError::ParsingFailed;

					if (!DeviceFamilyVersion::Parse(maxVersionTestedAttribute.as_string(), targetDeviceFamily.MaxVersionTested))
						return MsixError::ParsingFailed;
				}
				else if (elementName == "PackageDependency" || elementName == "uap17:PackageDependency") {

					auto nameAttribute = dependencyElement.attribute("Name");
					auto publisherAttribute = dependencyElement.attribute("Publisher");
					auto minVersionAttribute = dependencyElement.attribute("MinVersion");
					auto maxMajorVersionTestedAttribute = dependencyElement.attribute("MaxMajorVersionTested");
					auto optionalAttribute = dependencyElement.attribute("uap6:Optional");

					if (!nameAttribute || !publisherAttribute || !minVersionAttribute)
						return MsixError::ParsingFailed;

					auto& packageDependency = packageDependencies.emplace_back();

					packageDependency.Name = nameAttribute.as_string();
					if (!ValidatePackageString(packageDependency.Name))
						return MsixError::ParsingFailed;

					packageDependency.Publisher = publisherAttribute.as_string();
					if (packageDependency.Publisher.empty())
						return MsixError::ParsingFailed;

					if (!PackageVersion::Parse(minVersionAttribute.as_string(), packageDependency.MinVersion))
						return MsixError::ParsingFailed;

					if (maxMajorVersionTestedAttribute)
						packageDependency.MaxMajorVersionTested = static_cast<std::uint16_t>(maxMajorVersionTestedAttribute.as_uint());

					if (optionalAttribute)
						packageDependency.Optional = optionalAttribute.as_bool();

					if (elementName != "uap17:PackageDependency")
						continue;

					auto typeAttribute = dependencyElement.attribute("Type");
					if (!typeAttribute)
						continue;

					auto type = std::string_view{ typeAttribute.as_string() };
					if (type == "install") {

						packageDependency.Type = MsixPackageDependencyType::Install;
					}
					else if (type == "installAndRuntime") {

						packageDependency.Type = MsixPackageDependencyType::InstallAndRuntime;
					}
					else {

						return MsixError::ParsingFailed;
					}
				}
				else if (elementName == "uap7:OSPackageDependency") {

					auto nameAttribute = dependencyElement.attribute("Name");
					auto versionAttribute = dependencyElement.attribute("Version");

					if (!nameAttribute || !versionAttribute)
						return MsixError::ParsingFailed;

					auto& osPackageDependency = osPackageDependencies.emplace_back();
					osPackageDependency.Name = nameAttribute.as_string();

					if (!PackageVersion::Parse(versionAttribute.as_string(), osPackageDependency.Version))
						return MsixError::ParsingFailed;
				}
				else if (elementName == "uap10:HostRuntimeDependency") {

					auto nameAttribute = dependencyElement.attribute("Name");
					auto publisherAttribute = dependencyElement.attribute("Publisher");
					auto minVersionAttribute = dependencyElement.attribute("MinVersion");

					if (!nameAttribute || !publisherAttribute || !minVersionAttribute)
						return MsixError::ParsingFailed;

					auto& hostRuntimeDependeny = hostRuntimeDependencies.emplace_back();

					hostRuntimeDependeny.Name = nameAttribute.as_string();
					if (!ValidatePackageString(hostRuntimeDependeny.Name))
						return MsixError::ParsingFailed;

					hostRuntimeDependeny.Publisher = publisherAttribute.as_string();
					if (hostRuntimeDependeny.Publisher.empty())
						return MsixError::ParsingFailed;

					if (!PackageVersion::Parse(minVersionAttribute.as_string(), hostRuntimeDependeny.MinVersion))
						return MsixError::ParsingFailed;
				}
			}
			return {};
		}

		auto ParseCustomInstallExtensionElement() -> MsixOperationResult<> {

			constexpr auto parseActionsElement = []<typename T>(pugi::xml_node const& actionsElement, std::vector<T>& actions) static -> bool {

				constexpr auto& expectedElementName = [] static -> auto& {

					if constexpr (std::same_as<T, MsixInstallAction>)
						return "desktop6:InstallAction";
					else if constexpr (std::same_as<T, MsixRepairAction>)
						return "desktop6:RepairAction";
					else if constexpr (std::same_as<T, MsixUninstallAction>)
						return "desktop6:UninstallAction";
				}();

				for (auto const& actionElement : actionsElement) {

					if (std::string_view{ actionElement.name() } != expectedElementName)
						return false;

					auto fileAttribute = actionElement.attribute("File");
					auto nameAttribute = actionElement.attribute("Name");
					auto argumentsAttribute = actionElement.attribute("Arguments");

					if (!fileAttribute || !nameAttribute)
						return false;

					actions.push_back({ fileAttribute.as_string(), nameAttribute.as_string(), argumentsAttribute.as_string() });
				}

				return true;
			};

			for (auto const& extensionElement : xmlDocument.child("Package").child("Extensions")) {

				if (std::string_view{ extensionElement.name() } != "desktop6:Extension")
					continue;

				if (std::string_view{ extensionElement.attribute("Category").as_string() } != "windows.customInstall")
					continue;

				auto customInstallElement = extensionElement.first_child();
				if (!customInstallElement)
					return MsixError::ParsingFailed;

				if (std::string_view{ customInstallElement.name() } != "desktop6:CustomInstall")
					return MsixError::ParsingFailed;

				auto folderAttribute = customInstallElement.attribute("Folder");
				auto runAsUserAttribute = customInstallElement.attribute("RunAsUser");

				if (!folderAttribute)
					return MsixError::ParsingFailed;

				customInstallExtension.emplace();
				customInstallExtension->FileDirectory = folderAttribute.as_string();
				customInstallExtension->RunAsUser = runAsUserAttribute.as_bool();

				for (auto const& actionsElement : customInstallElement) {

					auto elementName = std::string_view{ actionsElement.name() };
					if (elementName == "desktop6:InstallActions") {

						if (!parseActionsElement(actionsElement, customInstallExtension->InstallActions))
							return MsixError::ParsingFailed;
					}
					else if (elementName == "desktop6:RepairActions") {

						if (!parseActionsElement(actionsElement, customInstallExtension->RepairActions))
							return MsixError::ParsingFailed;
					}
					else if (elementName == "desktop6:UninstallActions") {

						if (!parseActionsElement(actionsElement, customInstallExtension->UninstallActions))
							return MsixError::ParsingFailed;
					}
				}

				if (customInstallElement.next_sibling())
					return MsixError::ParsingFailed;
			}

			return {};
		}

		Citrine::File file;
		BufferHandle rawXmlBuffer{ nullptr, nullptr };
		std::span<std::uint8_t> rawXml;
		pugi::xml_document xmlDocument;

		PackageIdentity identity;
		std::vector<MsixApplication> applications;
		std::vector<MsixTargetDeviceFamily> targetDeviceFamilies;
		std::vector<MsixPackageDependency> packageDependencies;
		std::vector<MsixOSPackageDependency> osPackageDependencies;
		std::vector<MsixHostRuntimeDependency> hostRuntimeDependencies;
		std::optional<MsixCustomInstallExtension> customInstallExtension;
	};

	auto MsixManifest::ImplDeleter::operator()(Impl* impl) const -> void {

		delete impl;
	}

	MsixManifest::MsixManifest(std::unique_ptr<Impl, ImplDeleter>&& impl) noexcept

		: impl(std::move(impl))
	{}

	auto MsixManifest::operator=(std::nullptr_t) noexcept -> MsixManifest& {

		impl.reset();
		return *this;
	}

	auto MsixManifest::OpenFromFile(Citrine::File&& file) -> MsixOperationResult<MsixManifest> {

		return Impl::OpenFromFile(std::move(file));
	}

	auto MsixManifest::OpenFromBuffer(BufferHandle&& buffer, std::span<std::uint8_t> bufferSpan) -> MsixOperationResult<MsixManifest> {

		return Impl::OpenFromBuffer(std::move(buffer), bufferSpan);
	}

	auto MsixManifest::Identity() const noexcept -> PackageIdentity const& {

		return impl->Identity();
	}

	auto MsixManifest::Application() const noexcept -> MsixApplication const& {

		return impl->Application();
	}

	auto MsixManifest::Applications() const noexcept -> std::vector<MsixApplication> const& {

		return impl->Applications();
	}

	auto MsixManifest::TargetDeviceFamilies() const noexcept -> std::vector<MsixTargetDeviceFamily> const& {

		return impl->TargetDeviceFamilies();
	}

	auto MsixManifest::PackageDependencies() const noexcept -> std::vector<MsixPackageDependency> const& {

		return impl->PackageDependencies();
	}

	auto MsixManifest::OSPackageDependencies() const noexcept -> std::vector<MsixOSPackageDependency> const& {

		return impl->OSPackageDependencies();
	}

	auto MsixManifest::HostRuntimeDependencies() const noexcept -> std::vector<MsixHostRuntimeDependency> const& {

		return impl->HostRuntimeDependencies();
	}

	auto MsixManifest::CustomInstallExtension() const noexcept -> std::optional<MsixCustomInstallExtension> const& {

		return impl->CustomInstallExtension();
	}

	auto MsixManifest::RemoveCustomInstallExtension() -> void {

		impl->RemoveCustomInstallExtension();
	}

	auto MsixManifest::SaveToFile() -> MsixOperationResult<> {

		return impl->SaveToFile();
	}

	MsixManifest::operator bool() const noexcept {

		return static_cast<bool>(impl);
	}

	auto MsixManifest::Release() noexcept -> void {

		impl.reset();
	}

	auto MsixManifest::File() && noexcept -> Citrine::File {

		return impl->DetachFile();
	}

	auto MsixManifest::swap(MsixManifest& other) -> void {

		impl.swap(other.impl);
	}
}