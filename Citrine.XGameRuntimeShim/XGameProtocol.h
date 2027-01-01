#pragma once

#include "Common.h"
#include "XThreading.h"

#include <Unknwn.h>
#include <hstring.h>

using XGameProtocolActivationCallback = auto CALLBACK(void* context, char const* protocolUri) -> void;

struct __declspec(uuid("026b010c-06c3-4cdd-bbcb-43f229db1cff")) IXGameProtocolImpl1 : public ::IUnknown {

    virtual auto XGameProtocolRegisterForActivation(
        XTaskQueueHandle queue,
        void* context,
        XGameProtocolActivationCallback* callback,
        XTaskQueueRegistrationToken* token
    ) -> ::HRESULT = 0;

    virtual auto XGameProtocolUnregisterForActivation(
        XTaskQueueRegistrationToken token,
        bool wait
    ) -> bool = 0;
};

inline constexpr auto IID_IXGameProtocolImpl1 = ::IID(__uuidof(IXGameProtocolImpl1));
inline constexpr auto CLSID_XGameProtocolImpl = ::CLSID("95fd18d2-74dd-4d7c-aa1b-0b51827665d6"_Guid);

struct __declspec(uuid("f2746100-46b0-45c1-8403-9bafe4253fa9")) IXGameProtocolActivationCallbacks1 : public ::IUnknown {

    virtual auto OnGameProtocolActivation(::HSTRING uri) -> ::HRESULT = 0;
    virtual auto OnIsCallerAlive(int* isAlive) -> ::HRESULT = 0;
};

struct __declspec(uuid("2a4c9647-50bd-46ad-99d3-9dd1b543aa6b")) IXGameProtocolActivationCallbacks2 : public IXGameProtocolActivationCallbacks1 {

    virtual auto OnGameFileActivation(::HSTRING filePath) -> ::HRESULT = 0;
};

inline constexpr auto IID_IXGameProtocolActivationCallbacks1 = ::IID(__uuidof(IXGameProtocolActivationCallbacks1));
inline constexpr auto IID_IXGameProtocolActivationCallbacks2 = ::IID(__uuidof(IXGameProtocolActivationCallbacks2));

struct __declspec(uuid("36822329-19db-4db4-af5c-1625476de335")) IXGameProtocolServer1 : public ::IUnknown {

    virtual auto RegisterGameProtocolActivationCallbacks(IXGameProtocolActivationCallbacks1* callbacks, ::IUnknown** registrationToken) -> ::HRESULT = 0;
};

struct __declspec(uuid("cdf164c6-f371-46b9-a01d-07609a17789d")) IXGameProtocolServer2 : public IXGameProtocolServer1 {

    virtual auto RegisterGameActivationCallbacks2(IXGameProtocolActivationCallbacks2* callbacks, ::IUnknown** registrationToken) -> ::HRESULT = 0;
};

inline constexpr auto IID_IXGameProtocolServer1 = ::IID(__uuidof(IXGameProtocolServer1));
inline constexpr auto IID_IXGameProtocolServer2 = ::IID(__uuidof(IXGameProtocolServer2));

struct __declspec(uuid("f58e3884-1f75-4c66-9127-a66161818693")) IXGameProtocolProvider1 : public ::IUnknown {

    virtual auto NotifyGameProtocolActivation(unsigned int titleId, ::HSTRING uri, int* wasRegistered) -> ::HRESULT = 0;
    virtual auto HandleStateShare(unsigned int titleId, ::HSTRING stateShareId, ::HSTRING recipientXuid, int* wasHandled) -> ::HRESULT = 0;
};

struct __declspec(uuid("80bb78ad-711a-4bd6-a9fc-3c912af1cb46")) IXGameProtocolProvider2 : public IXGameProtocolProvider1 {

    virtual auto NotifyGameFileActivation(unsigned int titleId, ::HSTRING filePath, int* wasRegistered) -> ::HRESULT = 0;
};

inline constexpr auto IID_IXGameProtocolProvider1 = ::IID(__uuidof(IXGameProtocolProvider1));
inline constexpr auto IID_IXGameProtocolProvider2 = ::IID(__uuidof(IXGameProtocolProvider2));

inline constexpr auto CLSID_XGameProtocolService = ::CLSID("dea688f3-0625-45ab-af1a-efcf9bb440f6"_Guid);