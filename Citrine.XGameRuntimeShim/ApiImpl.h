#pragma once

#include <combaseapi.h>

auto QueryApiImpl(::GUID const* guidService, ::IID const* riid, void** ppv) -> ::HRESULT;