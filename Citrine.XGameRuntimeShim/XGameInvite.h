#pragma once

#include "Common.h"
#include "XThreading.h"

#include <Unknwn.h>
#include <hstring.h>

using XGameInviteEventCallback = auto CALLBACK(void* context, const char* inviteUri) -> void;

struct __declspec(uuid("0651aae2-4012-4077-bf84-8b9097090e2c")) IXGameInviteImpl1 : public ::IUnknown {

    virtual auto XGameInviteRegisterForEvent(
        XTaskQueueHandle queue,
        void* context,
        XGameInviteEventCallback* callback,
        XTaskQueueRegistrationToken* token
    ) -> ::HRESULT = 0;

    virtual auto XGameInviteUnregisterForEvent(
        XTaskQueueRegistrationToken token,
        bool wait
    ) -> bool = 0;
};

struct __declspec(uuid("014d1cc3-bcfe-41ff-b2f0-e1ef07155828")) IXGameInviteImpl2 : public IXGameInviteImpl1 {

    virtual auto XGameInviteRegisterForPendingEvent(
        XTaskQueueHandle queue,
        void* context,
        XGameInviteEventCallback* callback,
        XTaskQueueRegistrationToken* token
    ) -> ::HRESULT = 0;

    virtual auto XGameInviteUnregisterForPendingEvent(
        XTaskQueueRegistrationToken token,
        bool wait
    ) -> bool = 0;

    virtual auto XGameInviteAcceptPendingInvite(
        const char* inviteUri
    ) -> ::HRESULT = 0;
};

inline constexpr auto IID_IXGameInviteImpl1 = ::IID(__uuidof(IXGameInviteImpl1));
inline constexpr auto IID_IXGameInviteImpl2 = ::IID(__uuidof(IXGameInviteImpl2));
inline constexpr auto CLSID_XGameInviteImpl = ::CLSID("0651aae2-4012-4077-bf84-8b9097090e2c"_Guid);

struct __declspec(uuid("44564d39-2e0e-46c5-acd4-c24260c440f6")) IXGameInviteCallbacks1 : public ::IUnknown {

    virtual auto OnGameInvite(::HSTRING inviteUri) -> ::HRESULT = 0;
    virtual auto OnIsCallerAlive(int* isAlive) -> ::HRESULT = 0;
};

struct __declspec(uuid("5b8e8405-b8ea-4444-85de-6756b0edfc8e")) IXGameInviteCallbacks2 : public IXGameInviteCallbacks1 {

    virtual auto OnPendingGameInvite(::HSTRING inviteUri) -> ::HRESULT = 0;
};

inline constexpr auto IID_IXGameInviteCallbacks1 = ::IID(__uuidof(IXGameInviteCallbacks1));
inline constexpr auto IID_IXGameInviteCallbacks2 = ::IID(__uuidof(IXGameInviteCallbacks2));

struct __declspec(uuid("f6a5d79e-ae9d-4cac-bbcc-7f145e07ec2a")) IXGameInviteServer1 : public ::IUnknown {

    virtual auto RegisterGameInviteCallbacks(IXGameInviteCallbacks1* callbacks, ::IUnknown** registrationToken) -> ::HRESULT = 0;
};

struct __declspec(uuid("2fd1a9d2-6da9-4ad2-bc1c-7589330f051c")) IXGameInviteServer2 : public IXGameInviteServer1 {

    virtual auto RegisterGameInviteCallbacks2(IXGameInviteCallbacks2* callbacks, ::IUnknown** registrationToken) -> ::HRESULT = 0;
    virtual auto AcceptPendingGameInvite(::HSTRING inviteUri) -> ::HRESULT = 0;
};

inline constexpr auto IID_IXGameInviteServer1 = ::IID(__uuidof(IXGameInviteServer1));
inline constexpr auto IID_IXGameInviteServer2 = ::IID(__uuidof(IXGameInviteServer2));

inline constexpr auto CLSID_XGameInviteService = ::CLSID("22372f89-f1f5-49b3-9fa5-42dffc914d1f"_Guid);