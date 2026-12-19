#include "pch.h"

#include "ApplicationMutex.h"
#include "App.xaml.h"

#include "Core/Util/Scope.h"
#include "Core/Unicode/Utf.h"
#include "Core/Coroutine/FireAndForget.h"
#include "Core/Service/ServiceActionRunner.h"
#include "Windows/Shell.h"

#include <span>

#include <wil/stl.h>
#include <wil/token_helpers.h>
#include <wil/resource.h>
#include <wil/win32_helpers.h>

using namespace Citrine;
using winrt::Citrine::implementation::App;

namespace winrt {

    using namespace Microsoft::UI::Xaml;
    using namespace Microsoft::UI::Xaml::Settings;
}

auto __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) -> int {

    auto args = std::span<wchar_t*>{ __wargv, static_cast<std::size_t>(__argc) };
    if (args.size() == 3 && std::wstring_view{ args[1] } == L"RunServiceAction") {

        winrt::init_apartment(winrt::apartment_type::multi_threaded);

        ServiceActionRunner::ExecuteAction(ToUtf8(args[2]));
        std::quick_exit(0);
    }

    if (wil::get_token_information<::TOKEN_ELEVATION_TYPE>(::GetCurrentProcessToken()) == ::TokenElevationTypeFull) {

        winrt::init_apartment(winrt::apartment_type::multi_threaded);

        auto completedEvent = wil::shared_event{};
        completedEvent.create();

        [completedEvent](this auto self) -> FireAndForget {

            co_await Windows::Shell::ExecuteViaExplorerAsync(wil::GetModuleFileNameW<std::wstring>());
            completedEvent.SetEvent();
        }();

        ::WaitForSingleObject(completedEvent.get(), 15000);
        std::quick_exit(0);
    }

    auto mutex = ApplicationMutex{ App::MutexName };
    if (!mutex) {

        ::MessageBoxW(nullptr, L"Creating single instance mutex failed.", L"Citrine", MB_ICONERROR | MB_OK);
        std::quick_exit(0);
    }

    if (!mutex.IsLocked()) {

        auto redirectEventId = ::RegisterWindowMessageW(App::RedirectEventName);
        ::PostMessageW(HWND_BROADCAST, redirectEventId, 0, 0);
    }
    else {

        winrt::init_apartment(winrt::apartment_type::single_threaded);
        auto uninitApartment = ScopeExit{ [] { winrt::uninit_apartment(); } };

        winrt::XamlOptionalChanges::EnableChange(winrt::XamlChangeId::IconNoGridOptimization);
        winrt::XamlOptionalChanges::EnableChange(winrt::XamlChangeId::OptimizeApplyStyles);
        winrt::XamlOptionalChanges::EnableChange(winrt::XamlChangeId::DefaultStyleOptimizations);
        winrt::XamlOptionalChanges::EnableChange(winrt::XamlChangeId::DeferContextFlyoutInit);

        winrt::Application::Start([&](auto&&) { winrt::make<App>(std::move(mutex)); });
    }
    std::quick_exit(0);
}