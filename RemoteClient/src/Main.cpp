#include "pch.h"
#include "RemoteClient.h"
#include "Helpers.h"

int WINAPI WinMain(
	_In_	  HINSTANCE hInstance,
	_In_opt_  HINSTANCE hPrevInstance,
	_In_	  PSTR lpCmdLine,
	_In_	  INT nCmdShow
)
{
	// Create RemoteClient instance
	auto pClient = std::make_unique<RemoteClient>();
	if (!pClient)
	{
		pClient->PrintW(FALSE, L"Failed to allocate RemoteClient.\n");
		return -1;
	}
	
	// Parse command line arguments
	SESSION_PARAMS sessionParams = {};
	if (!GetSessionInfoFromArgs(pClient.get(), &sessionParams))
	{
		pClient->PrintW(FALSE, L"Failed to parse command line arguments\n");
		return -1;
	}

	// Initialize the client window
	if (!pClient->Initialize(hInstance, L"RemoteClient", L"Remote Desktop Client"))
	{
		pClient->PrintW(FALSE, L"Failed to initialize window.\n");
		return -1;
	}

	// Establish connection to remote server
	if (!pClient->Connect(sessionParams))
	{
		pClient->PrintW(FALSE, L"Failed to connect to remote server.\n");
		return -1;
	}

	// Poll for messages
	while (pClient->ProcessMessages())
	{
		// Process until there are no messages or WM_QUT is posted
		// Sleep(1);	  // Throttle loop to avoid high CPU usage
	}

	// Gracefully shutdown
	pClient->Shutdown();
	return 0;
}