#pragma once
#include "EventSink.h"
#include "SessionParams.h"
#include "Renderer.h"

#include <crow/app.h>

/*
*	Headless version of the RDP client
* 
*	Creates a dummy window because the control demands it
*	Window is rendered beyond the regular bounds of the screen
*	~1px visible on the main display
* 
*	Acts like an api of sorts that returns RDP pixel data
*	The pixel data can be buffered and rendered elsewhere
*/
class HeadlessClient
{
public:
	// Object lifecycle
	HeadlessClient();
	~HeadlessClient();

	// Disable copy 
	HeadlessClient(const HeadlessClient&) = delete;
	HeadlessClient& operator=(const HeadlessClient&) = delete;

	// Application lifecycle
	BOOL Initialize();
	BOOL Connect(SESSION_PARAMS* session_info);
	BOOL ProcessMessages();
	VOID Shutdown();

	// Getters && Setters
	BOOL IsConnected() const { return m_bIsConnected; }
	BOOL SetConnected(BOOL status) { return m_bIsConnected = status; }
	BOOL IsLoggedIn() const { return m_bIsUserLoggedIn; }
	BOOL SetLoggedIn(BOOL status) { return m_bIsUserLoggedIn = status; }
	BOOL SetWindowPosition() const;
	HWND GetWindow() const { return m_hDummyWindow; }
	DWORD GetCaptureThreadID() const { return m_dwCaptureThreadID; }
	DWORD GetCrowThreadID() const { return m_dwCrowThreadID; }
	DXGI_RENDERER* GetRenderer() const { return m_pRenderer; }
	CComPtr<IMsRdpClient10> GetClient() const { return m_spHeadlessClient; }
	CComPtr<IMsRdpClientAdvancedSettings6> GetSettings() const { return m_spAdvSettings; }

private:
	// Helpers
	void StartCrow();
	void SetConnectionMetadata();
	bool MakeProcessDPIAware();
	void CreateRendererWithSpecificWindow(HWND hRealWindow);

	// Static process methods
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	static DWORD WINAPI CrowThreadProc(LPVOID lpParam);

private:
	const WCHAR* m_sClassName;
	INT m_iWidth;
	INT m_iHeight;

	BOOL m_bIsConnected;
	BOOL m_bIsUserLoggedIn;
	EventSink* m_pEventHandler;

	HWND m_hDummyWindow;
	HINSTANCE m_hInstance;

	HANDLE m_hCaptureThread;
	DWORD m_dwCaptureThreadID;

	HANDLE m_hCrowThread;
	DWORD m_dwCrowThreadID;

	DXGI_RENDERER* m_pRenderer;
	crow::SimpleApp m_CrowApp;

	CComPtr<IUnknown> m_spControl;
	CComPtr<IMsRdpClient10> m_spHeadlessClient;
	CComPtr<IMsRdpClientAdvancedSettings6> m_spAdvSettings;
};