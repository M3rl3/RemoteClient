#include "pch.h"
#include "HeadlessClient.h"
#include "Helpers.h"

#define MAX_COORDINATES -5000

// Define the global ATL module instance for EXE hosts
class CRemoteClientModule : public CAtlExeModuleT<CRemoteClientModule> {};
CRemoteClientModule _AtlModule;

// Constructor
HeadlessClient::HeadlessClient()
	:
	m_sClassName(L"HeadlessClient"),
	m_iWidth(0),
	m_iHeight(0),
	m_dwCaptureThreadID(0LL),
	m_dwCrowThreadID(0LL),
	m_bIsConnected(FALSE),
	m_bIsUserLoggedIn(FALSE),
	m_pEventHandler(nullptr),
	m_hDummyWindow(nullptr),
	m_hInstance(nullptr),
	m_hCaptureThread(nullptr),
	m_spHeadlessClient(nullptr),
	m_spAdvSettings(nullptr),
	m_pRenderer(nullptr),
	m_CrowApp(nullptr),
	m_hCrowThread(nullptr)
{
}

// Destructor
HeadlessClient::~HeadlessClient()
{
}

// Init client
BOOL HeadlessClient::Initialize()
{
	DOUBLE version = 1.22474487139;
	PRINTW(L"RDP Client - Headless ver.%.11lf\n", version);

	// Initialize COM
	HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	if (FAILED(hr)) 
	{
		PRINTW(L"CoInitializeEx failed: 0x%08lX\n", hr);
		return false;
	}

	// Initialize ATL for hosting ActiveX controls
	if (!AtlAxWinInit()) 
	{
		PRINTW(L"AtlAxWinInit failed: 0x%08lX\n", GetLastError());
		CoUninitialize();
		return false;
	}

	// Get handle (pid) of the exe
	m_hInstance = GetModuleHandle(nullptr);
	if (!m_hInstance)
	{
		PRINTW(L"GetModuleHandle failed: 0x%08lX\n", GetLastError());
		CoUninitialize();
		return false;
	}

	// Set window metadata (start disabled)
	WNDCLASS winClass = {};
	winClass.lpfnWndProc = WndProc;
	winClass.hInstance = m_hInstance;
	winClass.lpszClassName = m_sClassName;
	winClass.style = CS_DISABLE;

	// Register the window class
	if (!RegisterClass(&winClass))
	{
		PRINTW(L"RegisterClass failed: 0x%08lX\n", GetLastError());
		CoUninitialize();
		return false;
	}

	if (!MakeProcessDPIAware())
	{
		PRINTW(L"MakeProcessDPIAware failed: 0x%08lX\n", GetLastError());
		UnregisterClass(m_sClassName, m_hInstance);
		CoUninitialize();
		return false;
	}

	DWORD dwFlags = WS_POPUP | WS_VISIBLE;
	DWORD dwExFlags = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;

	// Create the main application window (not visible because headless)
	m_hDummyWindow = CreateWindowExW(
		dwExFlags,
		L"AtlAxWin140",                 // ATL hosting window class
		L"MsTscAx.MsTscAx.10",			// ProgID of the RDP control
		dwFlags,
		0,
		0,
		m_iWidth,
		m_iHeight,
		nullptr,						// Parent window
		nullptr,
		m_hInstance,
		nullptr
	);
	if (!m_hDummyWindow)
	{
		PRINTW(L"CreateWindowW failed: 0x%08lX\n", GetLastError());
		UnregisterClass(m_sClassName, m_hInstance);
		CoUninitialize();
		return false;
	}

	// Set window position
	//if (!SetWindowPosition())
	//{
	//	PRINTW(L"SetWindowPosition failed: 0x%08lX\n", GetLastError());
	//	UnregisterClass(m_sClassName, m_hInstance);
	//	CoUninitialize();
	//	return false;
	//}
	//
	// Get control from the ATL window
	hr = AtlAxGetControl(m_hDummyWindow, &m_spControl);
	if (FAILED(hr) || !m_spControl)
	{
		PRINTW(L"AtlAxGetControl failed: 0x%08lX\n", hr);

		DestroyWindow(m_hDummyWindow);
		UnregisterClass(m_sClassName, m_hInstance);
		CoUninitialize();
		return false;
	}

	// Init event handler
	m_pEventHandler = new (std::nothrow) EVENT_SINK(this);
	hr = m_pEventHandler->DispEventAdvise(m_spControl);
	if (FAILED(hr) || !m_pEventHandler)
	{
		PRINTW(L"DispEventAdvise failed: 0x%08lX\n", hr);
		return false;
	}

	//// Fetch child window from the main ActiveX window
	//HWND hRealRdpWindow = FindWindowEx(m_hDummyWindow, nullptr, L"TSSHELLWND", nullptr);
	//if (!hRealRdpWindow)
	//{
	//	PRINTW(L"Could not find the real slim shady: 0x%08lX\n", GetLastError());
	//	return false;
	//}

	// Init renderer
	m_pRenderer = new (std::nothrow) DXGI_RENDERER(m_hDummyWindow);
	if (!m_pRenderer->Initialize())
	{
		PRINTW(L"Initialize failed on renderer: 0x%08lX\n", hr);
		return false;
	}

	// Start crow process
	CROW_ROUTE(m_CrowApp, "/")(
		[](const crow::request& req)
		{
			return crow::response(200, "RDP Headless Client is running.");
		});

	m_hCrowThread = CreateThread(nullptr, 0, 
		CrowThreadProc, this, 
		NULL, &m_dwCrowThreadID);
	{
		if (!m_hCrowThread)
		{
			PRINTW(L"Crow thread creation failed: 0x%08lX\n", GetLastError());
			return false;
		}
	}

	return true;
}

// Connect to the remote server
BOOL HeadlessClient::Connect(SESSION_PARAMS* session_info)
{
	// Basic sanity checks
	if (!m_hDummyWindow || !m_spControl) return false;

	// Get the IMsRdpClient interface
	HRESULT hr = m_spControl->QueryInterface(IID_IMsRdpClient10, (void**)&m_spHeadlessClient);
	if (FAILED(hr) || !m_spHeadlessClient)
	{
		PRINTW(L"QueryInterface for IMsRdpClient10 failed: 0x%08lX\n", hr);
		SecureZeroMemory(session_info->password, sizeof(session_info->password));
		return false;
	}

	// Get the advanced settings interface
	hr = m_spHeadlessClient->get_AdvancedSettings7(&m_spAdvSettings);
	if (FAILED(hr) || !m_spAdvSettings)
	{
		PRINTW(L"get_AdvancedSettings failed: 0x%08lX\n", hr);
		SecureZeroMemory(session_info->password, sizeof(session_info->password));
		return false;
	}

	// Set connection parameters
	m_spHeadlessClient->put_Server(CComBSTR(session_info->hostaddr));
	m_spHeadlessClient->put_Domain(CComBSTR(session_info->domain));
	m_spHeadlessClient->put_UserName(CComBSTR(session_info->username));
	m_spAdvSettings->put_ClearTextPassword(CComBSTR(session_info->password));
	m_spAdvSettings->put_RDPPort(session_info->port);

	// Set additional settings
	SetConnectionMetadata();

	// Attempt to connect
	hr = m_spHeadlessClient->Connect();
	if (FAILED(hr))
	{
		SHORT connected = 0;
		m_spHeadlessClient->get_Connected(&connected);
		SecureZeroMemory(session_info->password, sizeof(session_info->password));
		PRINTW(L"Connect() failed: 0x%08lX\nConnection State: %ld\n", hr, connected);
		return false;
	}

	m_hCaptureThread = CreateThread(nullptr, 0,
		DXGI_RENDERER::CaptureThreadProc,
		m_pRenderer, 0, &m_dwCaptureThreadID
	);
	if (!m_hCaptureThread)
	{
		PRINTW(L"Capture thread creation failed: %lu\n", GetLastError());
		return false;
	}

	// Zero the password buffer
	SecureZeroMemory(session_info->password, sizeof(session_info->password));
	return true;
}

// Main message loop
BOOL HeadlessClient::ProcessMessages()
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

// Gracefully close
VOID HeadlessClient::Shutdown()
{
	if (m_spHeadlessClient && m_bIsConnected)
	{
		m_spHeadlessClient->Disconnect();
		m_spHeadlessClient.Release();
		m_bIsUserLoggedIn = FALSE;
		m_bIsConnected = FALSE;
	}

	if (m_pEventHandler)
	{
		m_pEventHandler->DispEventUnadvise(m_spControl);
		m_pEventHandler->Release();
		delete m_pEventHandler;
		m_pEventHandler = nullptr;
	}

	if (m_spControl)
	{
		m_spControl.Release();
	}

	if (m_spAdvSettings)
	{
		m_spAdvSettings.Release();
	}

	if (m_pRenderer)
	{
		m_pRenderer->Shutdown();
		delete m_pRenderer;
		m_pRenderer = nullptr;
	}

	if (m_hDummyWindow)
	{
		DestroyWindow(m_hDummyWindow);
		m_hDummyWindow = nullptr;
	}

	_AtlModule.Term();
	UnregisterClass(m_sClassName, m_hInstance);
	CoUninitialize();
	m_hInstance = nullptr;
}

void HeadlessClient::StartCrow()
{
	m_CrowApp.bindaddr("127.0.0.1")
			 .port(18080)
			 .multithreaded()
			 .run();
}

// Helper to set additional settings
VOID HeadlessClient::SetConnectionMetadata()
{
	m_spAdvSettings->put_AuthenticationLevel(2);					// Require server authentication
	m_spAdvSettings->put_EnableCredSspSupport(TRUE);				// Use CredSSP
	m_spAdvSettings->put_DisableRdpdr(VARIANT_TRUE);				// Enable drive redirection
	m_spAdvSettings->put_TransportType(0);							// Use UDP if available
	m_spAdvSettings->put_EnableAutoReconnect(TRUE);					// Enable auto-reconnect
	m_spAdvSettings->put_MaxReconnectAttempts(5);					// Max reconnect attempts
	m_spAdvSettings->put_BitmapPersistence(0);						// Disable bitmap caching
	m_spAdvSettings->put_Compress(0);								// Enable compression	
}

// Process that handles window functions
LRESULT HeadlessClient::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	HeadlessClient* pThis = (HeadlessClient*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

	switch (uMsg)
	{
	case WM_CLOSE:
	{
		DestroyWindow(hWnd);
		return 0;
	}
	case WM_DESTROY:
	{
		PostQuitMessage(0);

		// Force exit
		PostThreadMessage(pThis->GetCaptureThreadID(), WM_QUIT, 0, 0);
		PostThreadMessage(pThis->GetCrowThreadID(), WM_QUIT, 0, 0);
		PostThreadMessage(GetCurrentThreadId(), WM_QUIT, 0, 0);
		return 0;
	}
	case WM_WINDOWPOSCHANGED:
	{
		PRINTW(L"Postion Changed\n");
		return 0;
	}
	default: return DefWindowProc(hWnd, uMsg, wParam, lParam);
	}
}

DWORD __stdcall HeadlessClient::CrowThreadProc(LPVOID lpParam)
{
	HeadlessClient* pClient = (HeadlessClient*)lpParam;
	pClient->StartCrow();
	return 0;
}

bool HeadlessClient::MakeProcessDPIAware()
{
	// Make the process DPI aware (so GetSystemMetrics returns actual pixels)
	if (!SetProcessDPIAware())
	{
		// fallback for Windows 10+
		if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
		{
			PRINTW(L"SetProcessDPIAware failed\n");
			return false;
		}
	}

	// Fetch the primary monitor dimensions dynamically
	HMONITOR hMon = MonitorFromWindow(nullptr, MONITOR_DEFAULTTOPRIMARY);
	MONITORINFO mi = { sizeof(mi) };
	if (!GetMonitorInfo(hMon, &mi))
	{
		return false;
	}

	m_iWidth = mi.rcMonitor.right - mi.rcMonitor.left;
	m_iHeight = mi.rcMonitor.bottom - mi.rcMonitor.top;

	return true;
}

void HeadlessClient::CreateRendererWithSpecificWindow(HWND hRealWindow)
{
	if (m_pRenderer)
	{
		m_pRenderer->Shutdown();
		delete m_pRenderer;
	}

	m_pRenderer = new Renderer(hRealWindow);
}

BOOL HeadlessClient::SetWindowPosition() const
{
	MONITORINFO mi = { sizeof(mi) };
	if (!GetMonitorInfo(MonitorFromWindow(nullptr, MONITOR_DEFAULTTOPRIMARY), &mi))
		return false;

	int monLeft = mi.rcMonitor.left;
	int monTop = mi.rcMonitor.top;
	int monRight = mi.rcMonitor.right;
	int monBottom = mi.rcMonitor.bottom;

	// Place window just 1 pixel to the right of the primary monitor
	int offX = mi.rcMonitor.left - m_iWidth + 1;
	int offY = mi.rcMonitor.top - m_iHeight + 1;

	if (!SetWindowPos(
		m_hDummyWindow,
		HWND_TOPMOST,
		offX, offY,
		m_iWidth, m_iHeight,
		SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOSENDCHANGING))
	{
		PRINTW(L"SetWindowPos failed: %u\n", GetLastError());
		return false;
	}

	ShowWindow(m_hDummyWindow, SW_SHOWNA);
	UpdateWindow(m_hDummyWindow);

	PRINTW(L"Window Position: offX=%d offY=%d\n", offX, offY);
	PRINTW(L"Window Dimensions: %dx%d\n", m_iWidth, m_iHeight);

	return true;
}
