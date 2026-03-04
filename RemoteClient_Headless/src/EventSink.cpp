#include "pch.h"
#include "EventSink.h"
#include "Helpers.h"
#include "HeadlessClient.h"

#define _ATL_IGNORE_NAMED_ARGS

// Define the _ATL_FUNC_INFO structures
_ATL_FUNC_INFO EventSink::m_sOnConnecting = { CC_STDCALL, VT_EMPTY, 0 };
_ATL_FUNC_INFO EventSink::m_sOnConnected = { CC_STDCALL, VT_EMPTY, 0 };
_ATL_FUNC_INFO EventSink::m_sOnDisconnected = { CC_STDCALL, VT_EMPTY, 1, { VT_I4 } };
_ATL_FUNC_INFO EventSink::m_sOnFatalError = { CC_STDCALL, VT_EMPTY, 1, { VT_I4 } };
_ATL_FUNC_INFO EventSink::m_sOnLoginComplete = { CC_STDCALL, VT_EMPTY, 0 };
_ATL_FUNC_INFO EventSink::m_sOnRequestGoFullScreen = { CC_STDCALL, VT_EMPTY, 0, {} };
_ATL_FUNC_INFO EventSink::m_sOnRequestLeaveFullScreen = { CC_STDCALL, VT_EMPTY, 0, {} };
_ATL_FUNC_INFO EventSink::m_sOnRequestContainerMinimize = { CC_STDCALL, VT_EMPTY, 0, {} };

// Constructor overload
EventSink::EventSink(HeadlessClient* pClient)
	: m_pClient(pClient)
{
}

void __stdcall EventSink::OnConnecting()
{
	if (!m_pClient) return;

	LONG port = {};
	WCHAR* server = {};
	m_pClient->GetClient()->get_Server(&server);
	m_pClient->GetSettings()->get_RDPPort(&port);
	PRINTW(L"Establishing connection to %ls:%lu ...\n", server, port);
}

void __stdcall EventSink::OnConnected()
{
	if (!m_pClient) return;

	auto client = m_pClient->GetClient();
	auto window = m_pClient->GetWindow();
	auto renderer = m_pClient->GetRenderer();

	if (!client || !window || !renderer) return;

	WCHAR* uname = nullptr;
	WCHAR* domain = nullptr;
	client->get_Domain(&domain);
	client->get_UserName(&uname);
	PRINTW(L"Client logged in as: %ls/%ls\n", domain, uname);
	m_pClient->SetLoggedIn(TRUE);

	//m_pClient->SetWindowPosition();
	InvalidateRect(window, nullptr, TRUE);
	UpdateWindow(window);
	RedrawWindow(window, nullptr, nullptr,
		RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN | RDW_FRAME);

	renderer->GetCaptureSession().StartCapture();
}

void __stdcall EventSink::OnDisconnected(long reason)
{
	if (!m_pClient) return;

	LONG port = {};
	WCHAR* server = {};
	m_pClient->GetClient()->get_Server(&server);
	m_pClient->GetSettings()->get_RDPPort(&port);
	m_pClient->SetLoggedIn(FALSE);
	m_pClient->SetConnected(FALSE);
	m_pClient->GetRenderer()->SetStopRequested(TRUE);
	PRINTW(L"Disconnected from %ls:%lu with code: 0x%08lX\n", server, port, reason);
	PostThreadMessage(m_pClient->GetCaptureThreadID(), WM_QUIT, 0, 0);
	PostThreadMessage(m_pClient->GetCrowThreadID(), WM_QUIT, 0, 0);
	PostThreadMessage(GetCurrentThreadId(), WM_QUIT, 0, 0);
	m_pClient->Shutdown();
}

void __stdcall EventSink::OnFatalError(long errorCode)
{
	PRINTW(L"Fatal error: 0x%08lX\n", errorCode);
	m_pClient->Shutdown();
}

void __stdcall EventSink::OnLoginComplete()
{
	if (!m_pClient) return;

	auto client = m_pClient->GetClient();
	WCHAR* uname = {};
	WCHAR* domain = {};
	client->get_Domain(&domain);
	client->get_UserName(&uname);
	m_pClient->SetLoggedIn(TRUE);
	PRINTW(L"Client logged in as: %ls/%ls\n", domain, uname);
}

void __stdcall EventSink::OnRequestContainerMinimize()
{
	if (!m_pClient) return;
}

void __stdcall EventSink::OnRequestGoFullScreen()
{
	if (!m_pClient) return;
}

void __stdcall EventSink::OnRequestLeaveFullScreen()
{
	if (!m_pClient) return;
}
