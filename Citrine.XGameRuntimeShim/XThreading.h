#pragma once

#include "Common.h"

#include <Unknwn.h>
#include <hstring.h>

enum class XAsyncOp : uint32_t
{
    Begin,
    DoWork,
    GetResult,
    Cancel,
    Cleanup
};

struct XAsyncBlock;

using XAsyncWork = auto CALLBACK(XAsyncBlock* asyncBlock) -> void;
using XAsyncCompletionRoutine = auto CALLBACK(XAsyncBlock* asyncBlock) -> void;

enum struct XTaskQueueDispatchMode : uint32_t {

    Manual,
    ThreadPool,
    SerializedThreadPool,
    Immediate
};

enum struct XTaskQueuePort : uint32_t {

    Work,
    Completion
};

struct XTaskQueueObject;
using XTaskQueueHandle = XTaskQueueObject*;

struct XTaskQueuePortObject;
using XTaskQueuePortHandle = XTaskQueuePortObject*;

using XTaskQueueCallback = auto CALLBACK(void* context, bool canceled) -> void;
using XTaskQueueTerminatedCallback = auto CALLBACK(void* context) -> void;
using XTaskQueueMonitorCallback = auto CALLBACK(void* context, XTaskQueueHandle queue, XTaskQueuePort port) -> void;

struct XTaskQueueRegistrationToken {

    uint64_t token;
};

struct XAsyncBlock {

    XTaskQueueHandle queue;
    void* context;
    XAsyncCompletionRoutine* callback;
    unsigned char internal[sizeof(void*) * 4];
};

struct XAsyncProviderData {

    XAsyncBlock* async;
    size_t bufferSize;
    void* buffer;
    void* context;
};

using XAsyncProvider = auto CALLBACK(XAsyncOp op, XAsyncProviderData const* data) -> ::HRESULT;

struct __declspec(uuid("073b7dcb-1fcf-4030-94be-e3c9eb623428")) IXThreadingImpl1 : ::IUnknown {

    virtual auto XAsyncGetStatus(
        XAsyncBlock* asyncBlock,
        bool wait
    ) -> ::HRESULT = 0;

    virtual auto XAsyncGetResultSize(
        XAsyncBlock* asyncBlock,
        size_t* bufferSize
    ) -> ::HRESULT = 0;

    virtual auto XAsyncCancel(
        XAsyncBlock* asyncBlock
    ) -> void = 0;

    virtual auto XAsyncRun(
        XAsyncBlock* asyncBlock,
        XAsyncWork* work
    ) -> ::HRESULT = 0;

    virtual auto XAsyncBegin(
        XAsyncBlock* asyncBlock,
        void* context,
        void const* identity,
        char const* identityName,
        XAsyncProvider* provider
    ) -> ::HRESULT = 0;

    virtual auto _Deprecated_XAsyncBeginAlloc() -> ::HRESULT = 0;

    virtual auto XAsyncSchedule(
        XAsyncBlock* asyncBlock,
        uint32_t delayInMs
    ) -> ::HRESULT = 0;

    virtual auto XAsyncComplete(
        XAsyncBlock* asyncBlock,
        ::HRESULT result,
        size_t requiredBufferSize
    ) -> void = 0;

    virtual auto XAsyncGetResult(
        XAsyncBlock* asyncBlock,
        void const* identity,
        size_t bufferSize,
        void* buffer,
        size_t* bufferUsed
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueCreate(
        XTaskQueueDispatchMode workDispatchMode,
        XTaskQueueDispatchMode completionDispatchMode,
        XTaskQueueHandle* queue
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueCreateComposite(
        XTaskQueuePortHandle workPort,
        XTaskQueuePortHandle completionPort,
        XTaskQueueHandle* queue
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueGetPort(
        XTaskQueueHandle queue,
        XTaskQueuePort port,
        XTaskQueuePortHandle* portHandle
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueDuplicateHandle(
        XTaskQueueHandle queueHandle,
        XTaskQueueHandle* duplicatedHandle
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueDispatch(
        XTaskQueueHandle queue,
        XTaskQueuePort port,
        uint32_t timeoutInMs
    ) -> bool = 0;

    virtual auto XTaskQueueCloseHandle(
        XTaskQueueHandle queue
    ) -> void = 0;

    virtual auto XTaskQueueSubmitCallback(
        XTaskQueueHandle queue,
        XTaskQueuePort port,
        void* callbackContext,
        XTaskQueueCallback* callback
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueSubmitDelayedCallback(
        XTaskQueueHandle queue,
        XTaskQueuePort port,
        uint32_t delayMs,
        void* callbackContext,
        XTaskQueueCallback* callback
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueRegisterWaiter(
        XTaskQueueHandle queue,
        XTaskQueuePort port,
        ::HANDLE waitHandle,
        void* callbackContext,
        XTaskQueueCallback* callback,
        XTaskQueueRegistrationToken* token
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueUnregisterWaiter(
        XTaskQueueHandle queue,
        XTaskQueueRegistrationToken token
    ) -> void = 0;

    virtual auto XTaskQueueTerminate(
        XTaskQueueHandle queue,
        bool wait,
        void* callbackContext,
        XTaskQueueTerminatedCallback* callback
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueRegisterMonitor(
        XTaskQueueHandle queue,
        void* callbackContext,
        XTaskQueueMonitorCallback* callback,
        XTaskQueueRegistrationToken* token
    ) -> ::HRESULT = 0;

    virtual auto XTaskQueueUnregisterMonitor(
        XTaskQueueHandle queue,
        XTaskQueueRegistrationToken token
    ) -> void = 0;

    virtual auto XTaskQueueGetCurrentProcessTaskQueue(
        XTaskQueueHandle* queue
    ) -> bool = 0;

    virtual auto XTaskQueueSetCurrentProcessTaskQueue(
        XTaskQueueHandle queue
    ) -> void = 0;

    virtual auto XThreadSetTimeSensitive(
        bool isTimeSensitiveThread
    ) -> ::HRESULT = 0;
    
    virtual auto XThreadVerifyNotTimeSensitive() -> ::HRESULT = 0;

    virtual auto XThreadAssertNotTimeSensitive() -> void = 0;

    virtual auto XThreadIsTimeSensitive() -> bool = 0;
};

inline constexpr auto IID_IXThreadingImpl1 = ::IID(__uuidof(IXThreadingImpl1));
inline constexpr auto CLSID_XThreadingImpl = ::CLSID("073b7dcb-1fcf-4030-94be-e3c9eb623428"_Guid);