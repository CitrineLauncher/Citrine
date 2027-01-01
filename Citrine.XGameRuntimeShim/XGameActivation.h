#pragma once

#include "Common.h"
#include "XThreading.h"

#include <Unknwn.h>
#include <hstring.h>

enum struct XGameActivationType : uint32_t {

    Protocol = 0,
    File = 1,
    PendingGameInvite = 2,
    AcceptedGameInvite = 3
}; 

struct XGameActivationInfo {

    XGameActivationType type;
    union
    {
        char const* protocolUri;
        char const* file;
        char const* inviteUri;
    };
};

using XGameActivationCallback = auto CALLBACK(void* context, const XGameActivationInfo* activationInfo) -> void;

struct __declspec(uuid("2e4f76fe-0fc7-461e-ab4d-a4499434c3cf")) IXGameActivationImpl1 : public ::IUnknown {
    
    virtual auto XGameActivationRegisterForEvent(
        XTaskQueueHandle queue,
        void* context,
        XGameActivationCallback* callback,
        XTaskQueueRegistrationToken* token
    ) -> ::HRESULT = 0;

    virtual auto XGameActivationUnregisterForEvent(
        XTaskQueueRegistrationToken token,
        bool wait
    ) -> bool = 0;

    virtual auto XGameActivationAcceptPendingInvite(
        const char* inviteUri
    ) -> ::HRESULT = 0;
 };

inline constexpr auto IID_IXGameActivationImpl1 = ::IID(__uuidof(IXGameActivationImpl1));
inline constexpr auto CLSID_XGameActivationImpl = ::CLSID("7f0fe8b8-e075-49ab-9aa7-a1e065489a9e"_Guid);
