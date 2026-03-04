#pragma once

// pch.h: This is a precompiled header file.
// Must be included inside of all files, excluding headers.
// Files listed below are compiled only once, improving build performance for future builds.
// This also affects IntelliSense performance, including code completion and many code browsing features.
// However, files listed here are ALL re-compiled if any one of them is updated between builds.
// Do not add files here that you will be updating frequently as this negates the performance advantage.

#ifndef PCH_H
#define PCH_H

// add headers that you want to pre-compile here

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
#endif

#ifndef WINRT_LEAN_AND_MEAN
#define WINRT_LEAN_AND_MEAN
#endif

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS			// Ignore use of unsafe methods and functions
#endif

#ifndef _ATL_IGNORE_NAMED_ARGS
#define _ATL_IGNORE_NAMED_ARGS
#endif

// WINT RT
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.h>

// WIN API
#include <windows.h>
#include <stdio.h>
#include <strsafe.h>
#include <shellapi.h>
#include <shlobj_core.h>
#include <memory>
#include <new>
#include <wincred.h>

// DirectX Headers
#include <d3d11.h>
#include <dxgi1_2.h>

// Interop
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>

// ATL (Active Template Library)
#include <atlbase.h>
#include <atlwin.h>
#include <atlhost.h>

// Link with the required libraries for ATL
#pragma comment(lib, "atls.lib")
#pragma comment(lib, "Credui.lib")
#pragma comment(lib, "ole32.lib")

// Link with the required libraries for DirectX
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "windowsapp.lib")

#endif //PCH_H
