#include "pch.h"
#include "RemoteClient.h"
#include "Helpers.h"
#include "Global.h"

// Constructor
RemoteClient::RemoteClient()
	: 
	m_sClassName(L"\0"),
	m_sWindowTitle(L"\0"),
	m_iVersion(0.0),
	m_hWnd(nullptr),
	m_hWndAx(nullptr),
	m_hInstance(nullptr),
	m_spUnknown(nullptr),
	m_spRemoteClient(nullptr),
	m_spAdvSettings(nullptr),
	m_pRenderer(nullptr),
	m_pEventSink(nullptr),
	m_hCaptureThread(nullptr),
	m_dwCaptureThreadID(0L),
	m_bIsCaptureEnabled(FALSE),
	m_bIsConnected(FALSE),
	m_bIsUserLoggedIn(FALSE),
	m_bIsFullScreen(FALSE),
	m_wpPrev({sizeof(m_wpPrev)}),
	m_bIsLoggingEnabled(FALSE),
	m_pOutputLog(nullptr),
	m_winWidth(1280),
	m_winHeight(680),
	m_iTimer(0)
{
	m_sOutputLogPath[0] = '\0';
}

// Destructor
RemoteClient::~RemoteClient()
{
}

// Initialize the RemoteClient
BOOL RemoteClient::Initialize(HINSTANCE hInstance, const WCHAR* className, const WCHAR* windowTitle)
{
	// Print version info
	PrintVersion();

	// Initialize COM library
	HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
	if (FAILED(hr))
	{
		PrintW(TRUE, L"CoInitializeEx failed: 0x%08lX\n", hr);
		return false;
	}

	// Initialize ATL for hosting ActiveX controls
	if (!AtlAxWinInit()) 
	{
		PrintW(TRUE, L"AtlAxWinInit failed: 0x%08lX\n", GetLastError());
		CoUninitialize();
		return false;
	}

	// Store instance and class name
	m_hInstance = hInstance;
	m_sClassName = className;
	m_sWindowTitle = windowTitle;

	// Set window metadata
	WNDCLASS winClass = {};
	winClass.lpfnWndProc = WndProc;
	winClass.hInstance = m_hInstance;
	winClass.lpszClassName = m_sClassName;
	winClass.hIcon = LoadIcon(NULL, IDI_SHIELD);
	winClass.hCursor = LoadCursor(NULL, IDC_ARROW);

	// Register the window class
	if (!RegisterClass(&winClass))
	{
		PrintW(TRUE, L"RegisterClass failed: 0x%08lX\n", GetLastError());
		CoUninitialize();
		return false;
	}

	DWORD flags = WS_MINIMIZEBOX | WS_SYSMENU | WS_OVERLAPPEDWINDOW | WS_CAPTION |
				  WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | CS_HREDRAW | CS_VREDRAW;

	// Create the main application window
	m_hWnd = CreateWindowW(
		m_sClassName,
		windowTitle,
		flags,
		0,
		0,
		m_winWidth,
		m_winHeight,
		nullptr,
		nullptr,
		m_hInstance,
		this
	);
	if (!m_hWnd)
	{
		PrintW(TRUE, L"CreateWindow failed: 0x%08lX\n", GetLastError());
		UnregisterClass(m_sClassName, m_hInstance);
		CoUninitialize();
		return false;
	}

	// Make sure the window is shown and updated
	ShowWindow(m_hWnd, SW_SHOW);
	UpdateWindow(m_hWnd);

	DWORD childFlags = WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | 
					   WS_CLIPSIBLINGS | CS_HREDRAW | CS_VREDRAW;

	// Create the ATL window hosting the RDP ActiveX control
	m_hWndAx = CreateWindow(
		L"AtlAxWin140",                 // ATL hosting window class
		L"MsTscAx.MsTscAx.10",			// ProgID of the RDP control
		childFlags,
		0, 
		0, 
		m_winWidth, 
		m_winHeight,
		m_hWnd,							// Parent window
		nullptr,
		m_hInstance,
		nullptr
	);
	if (!m_hWndAx) 
	{
		PrintW(TRUE, L"CreateWindowAX failed: 0x%08lX\n", GetLastError());
		DestroyWindow(m_hWnd);
		UnregisterClass(m_sClassName, m_hInstance);
		CoUninitialize();
		return false;
	}

	// Get control from the ATL window
	hr = AtlAxGetControl(m_hWndAx, &m_spUnknown);
	if (FAILED(hr) || !m_spUnknown)
	{
		PrintW(TRUE, L"AtlAxGetControl failed: 0x%08lX\n", hr);
		DestroyWindow(m_hWndAx);
		DestroyWindow(m_hWnd);
		UnregisterClass(m_sClassName, m_hInstance);
		CoUninitialize();
		return false;
	}

	// Print window info for debugging
	PrintWindowInfo();
	
	// Resize the ActiveX window to fit
	DWORD style = GetWindowLong(m_hWndAx, GWL_STYLE);
	SetWindowLong(m_hWndAx, GWL_STYLE, style & ~WS_BORDER & ~WS_CAPTION);
	SetWindowPos(m_hWnd, m_hWndAx, 0, 0, m_winWidth, m_winHeight, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

	// Activate in-place
	CComPtr<IOleInPlaceObject> spInPlace = {};
	hr = m_spUnknown->QueryInterface(IID_IOleInPlaceObject, (void**)&spInPlace);
	if (SUCCEEDED(hr) && spInPlace)
	{
		RECT rc = {};
		GetClientRect(m_hWndAx, &rc);
		spInPlace->SetObjectRects(&rc, &rc);
	}
	else
	{
		PrintW(TRUE, L"QueryInterface for IOleInPlaceObject failed: 0x%08lX\n", hr);
		DestroyWindow(m_hWndAx);
		DestroyWindow(m_hWnd);
		UnregisterClass(m_sClassName, m_hInstance);
		CoUninitialize();
		return false;
	}

	// Register the event handler sink
	m_pEventSink = new (std::nothrow) EVENT_SINK(this);
	hr = m_pEventSink->DispEventAdvise(m_spUnknown);
	if (FAILED(hr) || !m_pEventSink)
	{
		PrintW(TRUE, L"DispEventAdvise failed: 0x%08lX\n", hr);
		return false;
	}

	// Initialize the renderer
	m_pRenderer = new (std::nothrow) DXGI_RENDERER();

	char sAppName[64] = {};
	if (!ToAnsiString(m_sWindowTitle, sAppName, sizeof(sAppName)))
	{
		PrintW(TRUE, L"ToAnsiString failed on window title\n");
		return false;
	}
		
	if (!m_pRenderer->Initialize(m_hWnd, sAppName, m_bIsCaptureEnabled))
	{
		PrintW(TRUE, L"Initialize failed on renderer: 0x%08lX\n", hr);
		return false;
	}
}

// Connect to the remote server
BOOL RemoteClient::Connect(SESSION_PARAMS& session_info)
{
	// Validate session parameters
	if (session_info.hostaddr[0] == '\0' ||
        session_info.username[0] == '\0' ||
        session_info.password[0] == '\0' ||
        session_info.port <= 0)
    {
        PrintW(TRUE, L"Invalid session parameters provided: 0x%08lX\n", E_INVALIDARG);
		WipePassword(session_info);
        return false;
    }

	// Validate window handles
	if (!m_hWnd || !m_hWndAx || !m_spUnknown)
	{
		PrintW(TRUE, L"Invalid window or control handles: 0x%08lX\n", E_INVALIDARG);
		WipePassword(session_info);
		return false;
	}

	// Get the IMsRdpClient interface
	HRESULT hr = m_spUnknown->QueryInterface(IID_IMsRdpClient10, (void**)&m_spRemoteClient);
	if (FAILED(hr) || !m_spRemoteClient)
	{
		PrintW(TRUE, L"QueryInterface for IMsRdpClient10 failed: 0x%08lX\n", hr);
		WipePassword(session_info);
		return false;
	}

	// Get the advanced settings interface
	hr = m_spRemoteClient->get_AdvancedSettings7(&m_spAdvSettings);
	if (FAILED(hr) || !m_spAdvSettings)
	{
		PrintW(TRUE, L"get_AdvancedSettings failed: 0x%08lX\n", hr);
		WipePassword(session_info);
		return false;
	}

	// Set connection parameters
	m_spRemoteClient->put_Server(CComBSTR(session_info.hostaddr));
	m_spRemoteClient->put_Domain(CComBSTR(session_info.domain));
	m_spRemoteClient->put_UserName(CComBSTR(session_info.username));
	m_spAdvSettings->put_ClearTextPassword(CComBSTR(session_info.password));
	m_spAdvSettings->put_RDPPort(session_info.port);

	// Additional connection settings
	SetConnectionMetadata();

	// Attempt to connect
	hr = m_spRemoteClient->Connect();
	if (FAILED(hr))
	{
		SHORT connected = 0;
		m_spRemoteClient->get_Connected(&connected);
		WipePassword(session_info);
		PrintW(TRUE, L"Connect() failed: 0x%08lX\nConnection State: %ld\n", hr, connected);
		return false;
	}
	
	// Start the capture thread if enabled
	if (m_bIsCaptureEnabled && m_pRenderer)
	{
		m_hCaptureThread = CreateThread(nullptr, 0,
			DXGI_RENDERER::CaptureThreadProc,
			m_pRenderer, 0, &m_dwCaptureThreadID
		);
		if (!m_hCaptureThread)
		{
			PrintW(TRUE, L"Capture thread creation failed: %lu\n", GetLastError());
			WipePassword(session_info);
			return false;
		}
	}

	// Zero the password buffer
	WipePassword(session_info);
	return true;
}

// Process Windows messages
BOOL RemoteClient::ProcessMessages()
{
	MSG msg = {};

	while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
	{
		if (msg.message == WM_QUIT)
		{
			return false;
		}

		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return true;
}

// Gracefully shutdown the RemoteClient
VOID RemoteClient::Shutdown()
{
	if (m_spRemoteClient && m_bIsConnected)
	{
		LONG port = {};
		WCHAR* server = {};

		m_spRemoteClient->get_Server(&server);
		m_spAdvSettings->get_RDPPort(&port);
		PrintW(FALSE, L"Disconnected from %ls:%lu with code: 0x%08lX\n", server, port, GetLastError());

		PrintW(FALSE, L"Remote session ended by the host\n");
		m_spRemoteClient->Disconnect();
		m_spRemoteClient = nullptr;
		SetConnected(FALSE);
		
		if (m_bIsUserLoggedIn) SetLoggedIn(FALSE);
	}

	if (m_pEventSink)
	{
		m_pEventSink->DispEventUnadvise(m_spUnknown);
		m_pEventSink->Release();
		delete m_pEventSink;
		m_pEventSink = nullptr;
	}

	if (m_spUnknown)
	{
		m_spUnknown = nullptr;
	}

	if (m_spAdvSettings)
	{
		m_spAdvSettings = nullptr;
	}

	if (m_hWndAx)
	{
		DestroyWindow(m_hWndAx);
		m_hWndAx = nullptr;
	}

	if (m_hWnd)
	{
		DestroyWindow(m_hWnd);
		m_hWnd = nullptr;
	}

	if (m_pOutputLog)
	{
		fclose(m_pOutputLog);
		m_pOutputLog = nullptr;
	}

	if (m_pRenderer)
	{
		m_pRenderer->Shutdown();
		delete m_pRenderer;
		m_pRenderer = nullptr;
	}

	_AtlModule.Term();
	UnregisterClass(m_sClassName, m_hInstance);
	CoUninitialize();
	m_hInstance = nullptr;
}

// Toggle fullscreen mode
VOID RemoteClient::ToggleFullScreen()
{
	if (!m_hWnd || !m_hWndAx) return;

	if (m_bIsFullScreen)
	{
		// Save current window style and position
		GetWindowPlacement(m_hWnd, &m_wpPrev);

		MONITORINFO mi = { sizeof(mi) };
		GetMonitorInfo(MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTOPRIMARY), &mi);

		SetWindowLong(m_hWnd, GWL_STYLE, WS_VISIBLE);
		SetWindowPos(m_hWnd, HWND_TOP,
			mi.rcMonitor.left, mi.rcMonitor.top,
			mi.rcMonitor.right - mi.rcMonitor.left,
			mi.rcMonitor.bottom - mi.rcMonitor.top,
			SWP_FRAMECHANGED);
	}
	else
	{
		SetWindowLong(m_hWnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
		SetWindowPlacement(m_hWnd, &m_wpPrev);
		SetWindowPos(m_hWnd, NULL, 0, 0, 0, 0,
			SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	}

	if (m_spRemoteClient) m_spRemoteClient->put_FullScreen(m_bIsFullScreen);
}

void RemoteClient::EnterRdpFullscreen()
{
	if (!IsConnected() || m_bIsFullScreen || !m_spRemoteClient)
		return;

	m_spRemoteClient->put_FullScreen(VARIANT_TRUE);
	m_bIsFullScreen = true;
}

void RemoteClient::ExitRdpFullscreen()
{
	if (!IsConnected() || !m_bIsFullScreen || !m_spRemoteClient)
		return;

	m_spRemoteClient->put_FullScreen(VARIANT_FALSE);
	m_bIsFullScreen = false;
}

VOID RemoteClient::SetLoggingEnabled(BOOL enabled)
{
	m_bIsLoggingEnabled = enabled;

	// Check if logging is enabled and path is set
	if (!enabled || !m_sOutputLogPath[0]) return;

	char outPath[MAX_PATH] = {};
	strcpy_s(outPath, m_sOutputLogPath);

	// Open the log file for writing
	errno_t err = fopen_s(&m_pOutputLog, outPath, "w");
	if (err != 0 || !m_pOutputLog)
	{
		PrintW(TRUE, L"fopen failed: %d\n", outPath);
		m_bIsLoggingEnabled = FALSE;
		return;
	}

	// Set line buffering for the log file
	setvbuf(m_pOutputLog, nullptr, _IOLBF, BUFSIZ);
}

VOID RemoteClient::PrintVersion()
{
	m_iVersion = 1.22474487139;
	PrintW(FALSE, L"Remote Client [Version %.11lf]\n", m_iVersion);
	PrintW(FALSE, L"(c) 2025 Audix Technologies. All rights reserved.\n\n");
}

VOID RemoteClient::PrintWindowInfo()
{
	MONITORINFO mi = { sizeof(mi) };
	GetMonitorInfo(MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTOPRIMARY), &mi);
	PrintW(FALSE, L"Monitor Area: (%ld, %ld) - Size: (%ld x %ld)\n",
		mi.rcMonitor.left, mi.rcMonitor.top,
		mi.rcMonitor.right - mi.rcMonitor.left,
		mi.rcMonitor.bottom - mi.rcMonitor.top
	);

	RECT rect = {};
	GetWindowRect(m_hWnd, &rect);
	PrintW(FALSE, L"Main Window Handle: 0x%p\n", m_hWnd);
	PrintW(FALSE, L"Position: (%ld, %ld) - Size: (%ld x %ld)\n",
		rect.left, rect.top,
		rect.right - rect.left,
		rect.bottom - rect.top
	);
	RECT axRect = {};
	GetWindowRect(m_hWndAx, &axRect);
	PrintW(FALSE, L"ActiveX Window Handle: 0x%p\n", m_hWndAx);
	PrintW(FALSE, L"Position: (%ld, %ld) - Size: (%ld x %ld)\n",
		axRect.left, axRect.top,
		axRect.right - axRect.left,
		axRect.bottom - axRect.top
	);
}

// Additional connection parameters
VOID RemoteClient::SetConnectionMetadata()
{
	m_spRemoteClient->put_DesktopWidth(m_winWidth);							// Window Width
	m_spRemoteClient->put_DesktopHeight(m_winHeight);						// Window Height
	m_spRemoteClient->put_ColorDepth(32);									// 32-bit color depth
	m_spRemoteClient->put_FullScreen(m_bIsFullScreen);						// Fullscreen support

	m_spAdvSettings->put_AuthenticationLevel(2);							// Require server authentication
	m_spAdvSettings->put_EnableCredSspSupport(TRUE);						// Use CredSSP
	m_spAdvSettings->put_SmartSizing(FALSE);								// software-based display scaling
	m_spAdvSettings->put_DisableRdpdr(FALSE);								// Enable drive redirection
	m_spAdvSettings->put_allowBackgroundInput(TRUE);						// Allow background input
	m_spAdvSettings->put_GrabFocusOnConnect(TRUE);							// Grab focus when connected
	m_spAdvSettings->put_SmoothScroll(TRUE);								// Enable smooth scrolling
	m_spAdvSettings->put_TransportType(0);									// Use UDP if available
	m_spAdvSettings->put_EnableAutoReconnect(TRUE);							// Enable auto-reconnect
	m_spAdvSettings->put_MaxReconnectAttempts(5);							// Max reconnect attempts
	m_spAdvSettings->put_AcceleratorPassthrough(FALSE);						// Full accelerator passthrough
	m_spAdvSettings->put_BitmapPersistence(0);								// Disable bitmap caching
	m_spAdvSettings->put_Compress(0);										// Enable compression	

	if (!m_bIsCaptureEnabled)
	{
		m_spAdvSettings->put_ContainerHandledFullScreen(VARIANT_FALSE);		// Let container handle fullscreen
		m_spAdvSettings->put_DisplayConnectionBar(TRUE);					// Show connection bar in fullscreen
		m_spAdvSettings->put_PinConnectionBar(TRUE);						// Pin connection bar in fullscreen
		m_spAdvSettings->put_ConnectionBarShowMinimizeButton(TRUE);			// Show connection bar in fullscreen
		m_spAdvSettings->put_ConnectionBarShowRestoreButton(TRUE);			// Show connection bar in fullscreen
		m_spAdvSettings->put_ConnectionBarShowPinButton(TRUE);				// Show connection bar in fullscreen
	}
	else
	{
		m_spAdvSettings->put_ContainerHandledFullScreen(VARIANT_TRUE);		// RDP handles fullscreen
		m_spAdvSettings->put_DisplayConnectionBar(FALSE);					// Show connection bar in fullscreen
		m_spAdvSettings->put_PinConnectionBar(FALSE);						// Pin connection bar in fullscreen
		m_spAdvSettings->put_ConnectionBarShowMinimizeButton(FALSE);			// Show connection bar in fullscreen
		m_spAdvSettings->put_ConnectionBarShowRestoreButton(FALSE);			// Show connection bar in fullscreen
		m_spAdvSettings->put_ConnectionBarShowPinButton(FALSE);				// Show connection bar in fullscreen
	}

	m_spRemoteClient->put_DisconnectedText((WCHAR*)(L"Disconnected"));
	m_spRemoteClient->put_ConnectingText((WCHAR*)(L"Plese Wait ..."));
}

VOID RemoteClient::PrintW(BOOL showMsgBox, const WCHAR* fmt, ...)
{
	SYSTEMTIME lt = {};
	GetLocalTime(&lt);

	wchar_t buffer[1024] = {};
	int prefixLen = swprintf_s
	(
		buffer, 1024,							// buffer
		L"[%04d-%02d-%02d %02d:%02d:%02d] ",	// date && time format
		lt.wYear, lt.wMonth, lt.wDay,			// append local date
		lt.wHour, lt.wMinute, lt.wSecond		// append local time
	);
	if (prefixLen < 0) return;

	va_list args = {};
	va_start(args, fmt);
	int len = _vsnwprintf_s
	(
		buffer + prefixLen,		// where to continue writing
		1024 - prefixLen,		// remaining space
		_TRUNCATE,				// safely truncate if too long
		fmt, args				// string to be printed
	);
	va_end(args);

	if (len < 0) return;

	// Console output
	fputws(buffer, stdout);
	fflush(stdout);

	// Debug output
	OutputDebugString(buffer);

	// Show message box
	if (showMsgBox)
	{
		MessageBox(NULL, buffer, L"Info", MB_OK | MB_ICONINFORMATION);
	}

	// Write to file
	if (m_bIsLoggingEnabled && m_pOutputLog)
	{
		// Convert to UTF-8 before writing to file
		char utf8buf[2048];
		int size = WideCharToMultiByte(
			CP_UTF8, 0,
			buffer, -1,
			utf8buf, sizeof(utf8buf),
			NULL, NULL
		);

		if (size > 0)
		{
			fwrite(utf8buf, 1, size - 1, m_pOutputLog); // size includes null terminator
			fflush(m_pOutputLog);
		}
	}
}

// Window process handler
LRESULT CALLBACK RemoteClient::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	RemoteClient* pThis = (RemoteClient*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (uMsg)
	{
	case WM_CREATE:		// Window creation
	{
		LPCREATESTRUCT pcs = (LPCREATESTRUCT)lParam;
		pThis = (RemoteClient*)pcs->lpCreateParams;
		SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)pThis);
		return 0;
	}
	case WM_SIZE:		// Window resize
	{
		UINT width = pThis->m_winWidth = LOWORD(lParam);
		UINT height = pThis->m_winHeight = HIWORD(lParam);
		auto client = pThis->GetClient();

		// Skip on minimize
		if (wParam == SIZE_MINIMIZED) return 0;

		// Skip invalid size
		if (width <= 0 || height <= 0) return 0;

		if (client)
		{
			client->put_DesktopWidth(width);
			client->put_DesktopHeight(height);
		}

		if (!pThis->m_bIsCaptureEnabled)
		{
			if (wParam == SIZE_MAXIMIZED)
			{
				pThis->EnterRdpFullscreen();
			}

			if (wParam == SIZE_RESTORED)
			{
				pThis->ExitRdpFullscreen();
			}
		}

		// Update RDP desktop size if connected
		if (client && pThis->IsConnected())
		{
			MoveWindow(pThis->GetAxWindow(), 0, 0, width, height, TRUE);
		}

		if (pThis->m_iTimer) KillTimer(hWnd, pThis->m_iTimer);
		pThis->m_iTimer = SetTimer(hWnd, 1, 100, NULL);  // Call after resize stops

		return 0;
	}
	case WM_TIMER:		// Execute after resize delay
	{
		// Resize handling
		if (wParam == 1 && pThis->m_iTimer)
		{
			KillTimer(hWnd, pThis->m_iTimer);
			pThis->m_iTimer = 0;

			// Update RDP desktop size if connected
			auto client = pThis->GetClient();
			if (client && pThis->IsConnected())
			{
				if (!pThis->m_bIsCaptureEnabled)
				{
					client->SyncSessionDisplaySettings();
				}
				else
				{
					client->UpdateSessionDisplaySettings(
						pThis->m_winWidth,		// New width
						pThis->m_winHeight,		// New height
						pThis->m_winWidth,		// Physical width
						pThis->m_winHeight,		// Physical height
						0,						// Orientation
						100,					// Desktop scale factor
						100);					// Device scale factor
				}
			}
		}
		return 0;
	}
	case WM_PAINT:		// Paint the window
	{
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		FillRect(hdc, &ps.rcPaint, (HBRUSH)(COLOR_WINDOW + 1));
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_NCHITTEST:		// Disable window resizing
	{
		LRESULT hit = DefWindowProc(hWnd, uMsg, wParam, lParam);
		if (hit == HTLEFT || hit == HTRIGHT || hit == HTTOP || hit == HTBOTTOM ||
			hit == HTTOPLEFT || hit == HTTOPRIGHT || hit == HTBOTTOMLEFT || hit == HTBOTTOMRIGHT)
		{
			return HTCLIENT;	// treat edge clicks as client area, not resize
		}
		return hit;
	}
	case WM_CLOSE:		// Window close
	{
		DestroyWindow(hWnd);
		return 0;
	}
	case WM_DESTROY:	// Window destroy
	{
		PostQuitMessage(0);

		// Force exit
		pThis->Shutdown();
		PostThreadMessage(pThis->GetCaptureThreadID(), WM_QUIT, 0, 0);
		PostThreadMessage(GetCurrentThreadId(), WM_QUIT, 0, 0);
		return 0;
	}
	default: return DefWindowProc(hWnd, uMsg, wParam, lParam);
	}
}
