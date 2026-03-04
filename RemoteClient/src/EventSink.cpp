#include "pch.h"
#include "EventSink.h"
#include "RemoteClient.h"

// Define the _ATL_FUNC_INFO structures
_ATL_FUNC_INFO EventSink::m_sOnConnecting = { CC_STDCALL, VT_EMPTY, 0 };
_ATL_FUNC_INFO EventSink::m_sOnConnected = { CC_STDCALL, VT_EMPTY, 0 };
_ATL_FUNC_INFO EventSink::m_sOnDisconnected = { CC_STDCALL, VT_EMPTY, 1, { VT_I4 } };
_ATL_FUNC_INFO EventSink::m_sOnFatalError = { CC_STDCALL, VT_EMPTY, 1, { VT_I4 } };
_ATL_FUNC_INFO EventSink::m_sOnLoginComplete = { CC_STDCALL, VT_EMPTY, 0 };
_ATL_FUNC_INFO EventSink::m_sOnRequestGoFullScreen = { CC_STDCALL, VT_EMPTY, 0, {} };
_ATL_FUNC_INFO EventSink::m_sOnRequestLeaveFullScreen = { CC_STDCALL, VT_EMPTY, 0, {} };
_ATL_FUNC_INFO EventSink::m_sOnRequestContainerMinimize = { CC_STDCALL, VT_EMPTY, 0, {} };
_ATL_FUNC_INFO EventSink::m_sOnConfirmClose = { CC_STDCALL, VT_EMPTY, 0, {} };

// Constructor overload
EventSink::EventSink(RemoteClient* pClient)
	: m_pClient(pClient)
{
}

void __stdcall EventSink::OnConnecting()
{
	if (!m_pClient) return;

	LONG port = {};
	WCHAR* server = {};
	auto client = m_pClient->GetClient();

	client->get_Server(&server);
	m_pClient->GetSettings()->get_RDPPort(&port);

	WCHAR buf[128];
	StringCchPrintf(buf, ARRAYSIZE(buf), L"Establishing connection to %ls:%lu ...\n", server, port);
	client->put_ConnectingText(buf);
	m_pClient->PrintW(FALSE, buf);
}

void __stdcall EventSink::OnConnected()
{
	if (!m_pClient) return;

	auto window = m_pClient->GetWindow();
	auto client = m_pClient->GetClient();
	auto renderer = m_pClient->GetRenderer();
	auto settings = m_pClient->GetSettings();

	if (!client || !window || !renderer || !settings) return;

	LONG port = {};
	WCHAR* server = {};

	client->get_Server(&server);
	settings->get_RDPPort(&port);

	WCHAR buf[128];
	StringCchPrintf(buf, ARRAYSIZE(buf), L"Connection established with %ls:%lu\n", server, port);
	client->put_ConnectedStatusText(buf);

	m_pClient->PrintW(FALSE, buf);
	m_pClient->SetConnected(TRUE);

	if (!m_pClient->GetCapureEnabled()) return;
	renderer->GetCaptureSession().StartCapture();
}

void __stdcall EventSink::OnDisconnected(long reason)
{
	if (!m_pClient) return;

	auto client = m_pClient->GetClient();
	auto settings = m_pClient->GetSettings();

	if (!client || !settings) return;

	LONG port = {};
	WCHAR* server = {};

	client->get_Server(&server);
	settings->get_RDPPort(&port);

	m_pClient->PrintW(FALSE, L"Disconnected from %ls:%lu with code: 0x%08lX\n", server, port, GetLastError());
	m_pClient->SetConnected(FALSE);
	m_pClient->Shutdown();
}

void __stdcall EventSink::OnFatalError(long errorCode)
{
	m_pClient->PrintW(FALSE, L"Fatal error: 0x%08lX\n", errorCode);
	m_pClient->Shutdown();
}

void __stdcall EventSink::OnLoginComplete()
{
	if (!m_pClient) return;

	auto client = m_pClient->GetClient();

	if (!client) return;

	WCHAR* uname = {};
	WCHAR* domain = {};

	client->get_Domain(&domain);
	client->get_UserName(&uname);
	m_pClient->SetLoggedIn(TRUE);

	m_pClient->PrintW(FALSE, L"Logged in as: %ls/%ls\n", domain, uname);
}

void __stdcall EventSink::OnRequestContainerMinimize()
{
	if (!m_pClient) return;

	PostMessage(m_pClient->GetWindow(), WM_SYSCOMMAND, SC_MINIMIZE, 0);
}

void __stdcall EventSink::OnRequestGoFullScreen()
{
	if (!m_pClient) return;

	// m_pClient->SetFullScreen(TRUE);
	// m_pClient->ToggleFullScreen();
}

void __stdcall EventSink::OnRequestLeaveFullScreen()
{
	if (!m_pClient && !m_pClient->IsFullScreen()) return;
	
	// PostMessage(m_pClient->GetWindow(), WM_SYSCOMMAND, SC_RESTORE, 0);
	// m_pClient->SetFullScreen(FALSE);
	// m_pClient->ToggleFullScreen();
}

void __stdcall EventSink::OnConfirmClose()
{
	if (!m_pClient) return;

	m_pClient->Shutdown();
}
