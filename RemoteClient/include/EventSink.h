#pragma once
#import "mstscax.dll" no_namespace named_guids

#define DISPID_CONNECTING					1
#define DISPID_CONNECTED					2
#define DISPID_LOGINCOMPLETE				3
#define DISPID_DISCONNECTED					4
#define DISPID_REQUESTGOFULLSCREEN          8
#define DISPID_REQUESTLEAVEFULLSCREEN		9
#define DISPID_FATALERROR					10
#define DISPID_REQUESTCONTAINERMINIMIZE		14
#define DISPID_CONFIRMCLOSE 				15

// Forward declaration to avoid vicious cycles
class RemoteClient;

// Even handler class
typedef class EventSink : public IDispEventSimpleImpl<1, EventSink, &DIID_IMsTscAxEvents>
{
public:
	// Constructor with pointer to client
	EventSink(RemoteClient* pClient);

	// Constructor & Destructor
	EventSink() = default;
	~EventSink() = default;

	// Disable copy semantics
	EventSink(const EventSink&) = delete;
	EventSink& operator=(const EventSink&) = delete;

	// Event Handlers
	void __stdcall OnConnecting();
	void __stdcall OnConnected();
	void __stdcall OnDisconnected(long reason);
	void __stdcall OnFatalError(long errorCode);
	void __stdcall OnLoginComplete();
	void __stdcall OnRequestContainerMinimize();
	void __stdcall OnRequestGoFullScreen();
	void __stdcall OnRequestLeaveFullScreen();
	void __stdcall OnConfirmClose();

	// Sink Map
	BEGIN_SINK_MAP(EventSink)
		SINK_ENTRY_INFO(1, DIID_IMsTscAxEvents, DISPID_CONNECTING, OnConnecting, &m_sOnConnecting)
		SINK_ENTRY_INFO(1, DIID_IMsTscAxEvents, DISPID_CONNECTED, OnConnected, &m_sOnConnected)
		SINK_ENTRY_INFO(1, DIID_IMsTscAxEvents, DISPID_DISCONNECTED, OnDisconnected, &m_sOnDisconnected)
		SINK_ENTRY_INFO(1, DIID_IMsTscAxEvents, DISPID_FATALERROR, OnFatalError, &m_sOnFatalError)
		SINK_ENTRY_INFO(1, DIID_IMsTscAxEvents, DISPID_LOGINCOMPLETE, OnLoginComplete, &m_sOnLoginComplete)
		SINK_ENTRY_INFO(1, DIID_IMsTscAxEvents, DISPID_REQUESTGOFULLSCREEN, OnRequestGoFullScreen, &m_sOnRequestGoFullScreen)
		SINK_ENTRY_INFO(1, DIID_IMsTscAxEvents, DISPID_REQUESTLEAVEFULLSCREEN, OnRequestLeaveFullScreen, &m_sOnRequestLeaveFullScreen)
		SINK_ENTRY_INFO(1, DIID_IMsTscAxEvents, DISPID_REQUESTCONTAINERMINIMIZE, OnRequestContainerMinimize, &m_sOnRequestContainerMinimize)
		SINK_ENTRY_INFO(1, DIID_IMsTscAxEvents, DISPID_CONFIRMCLOSE, OnConfirmClose, &m_sOnConfirmClose)
	END_SINK_MAP()

private:
	RemoteClient* m_pClient;

	static _ATL_FUNC_INFO m_sOnConnecting;
	static _ATL_FUNC_INFO m_sOnConnected;
	static _ATL_FUNC_INFO m_sOnDisconnected;
	static _ATL_FUNC_INFO m_sOnLoginComplete;
	static _ATL_FUNC_INFO m_sOnFatalError;
	static _ATL_FUNC_INFO m_sOnRequestContainerMinimize;
	static _ATL_FUNC_INFO m_sOnRequestGoFullScreen;
	static _ATL_FUNC_INFO m_sOnRequestLeaveFullScreen;
	static _ATL_FUNC_INFO m_sOnConfirmClose;
} EVENT_SINK;
