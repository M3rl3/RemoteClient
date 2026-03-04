#pragma once

#include "Renderer.h"
#include "EventSink.h"
#include "SessionParams.h"

class RemoteClient
{
public:
	// Object lifecycle
	RemoteClient();
	~RemoteClient();
	
	// Disable copy semantics
	RemoteClient(const RemoteClient&) = delete;
	RemoteClient& operator=(const RemoteClient&) = delete;

	// Disable move semantics
	RemoteClient(RemoteClient&&) = delete;
	RemoteClient& operator=(RemoteClient&&) = delete;
	
	// Client lifecycle methods
	BOOL Initialize(HINSTANCE hInstance, const WCHAR* className, const WCHAR* windowTitle);
	BOOL Connect(SESSION_PARAMS& session_info);
	BOOL ProcessMessages();
	VOID Shutdown();

	// Fullscreen toggle
	VOID ToggleFullScreen();
	VOID EnterRdpFullscreen();
	VOID ExitRdpFullscreen();
	
	// Getters & Setters
	inline HWND GetWindow() const { return m_hWnd; }
	inline HWND GetAxWindow() const { return m_hWndAx; }
	inline BOOL IsFullScreen() const { return m_bIsFullScreen; }
	inline BOOL IsConnected() const { return m_bIsConnected; }
	inline VOID SetConnected(BOOL status) { m_bIsConnected = status; }
	inline BOOL IsLoggedIn() const { return m_bIsUserLoggedIn; }
	inline VOID SetLoggedIn(BOOL status) { m_bIsUserLoggedIn = status; }
	inline BOOL GetCapureEnabled() const { return m_bIsCaptureEnabled; }
	inline VOID SetCaptureEnabled(BOOL status) { m_bIsCaptureEnabled = status; }
	inline BOOL GetLoggingEnabled() const { return m_bIsLoggingEnabled; }
	inline VOID SetFullScreen(BOOL status) { m_bIsFullScreen = status; }
	inline VOID SetOutputPath(CHAR* path) { strcpy_s(m_sOutputLogPath, path); };
	inline DXGI_RENDERER* GetRenderer() const { return m_pRenderer; }
	inline DWORD GetCaptureThreadID() const { return m_dwCaptureThreadID; }
	inline CComPtr<IMsRdpClient10> GetClient() const { return m_spRemoteClient; }
	inline CComPtr<IMsRdpClientAdvancedSettings6> GetSettings() const { return m_spAdvSettings; }

	VOID PrintVersion();
	VOID PrintWindowInfo();
	VOID SetLoggingEnabled(BOOL enabled);
	VOID PrintW(BOOL showMsgBox = FALSE, const WCHAR* fmt = nullptr, ...);

private:
	// Helpers
	VOID SetConnectionMetadata();
	inline VOID WipePassword(SESSION_PARAMS& sp) { SecureZeroMemory(sp.password, sizeof(sp.password)); }

	// Callback for window procedure
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

private:
	const WCHAR* m_sClassName;
	const WCHAR* m_sWindowTitle;
	DOUBLE m_iVersion;

	HWND m_hWnd;
	HWND m_hWndAx;
	HINSTANCE m_hInstance;

	INT m_winWidth;
	INT m_winHeight;
	UINT_PTR m_iTimer;

	BOOL m_bIsFullScreen;
	WINDOWPLACEMENT m_wpPrev;

	BOOL m_bIsConnected;
	BOOL m_bIsUserLoggedIn;

	BOOL m_bIsCaptureEnabled;
	DXGI_RENDERER* m_pRenderer;
	HANDLE m_hCaptureThread;
	DWORD m_dwCaptureThreadID;

	EVENT_SINK* m_pEventSink;
	CComPtr<IUnknown> m_spUnknown;

	BOOL m_bIsLoggingEnabled;
	FILE* m_pOutputLog;
	CHAR m_sOutputLogPath[MAX_PATH];

	CComPtr<IMsRdpClient10> m_spRemoteClient;
	CComPtr<IMsRdpClientAdvancedSettings6> m_spAdvSettings;
};
