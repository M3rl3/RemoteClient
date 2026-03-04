#include "pch.h"
#include "HeadlessClient.h"
#include "Helpers.h"

int main(int argc, char** argv)
{
	// Create RemoteClient instance
	auto pClient = std::make_unique<HeadlessClient>();
	if (!pClient)
	{
		PRINTW(L"Failed to allocate RemoteClient.\n");
		return -1;
	}

	// Initialize the client window
	if (!pClient->Initialize())
	{
		PRINTW(L"Failed to initialize window.\n");
		return -1;
	}

	SESSION_PARAMS sessionParams = {};
	strcpy_s(sessionParams.hostaddr, "192.168.1.106");
	strcpy_s(sessionParams.domain, "audixindia");
	strcpy_s(sessionParams.username, "Administrator");
	strcpy_s(sessionParams.password, "Audix@123");
	sessionParams.port = 3389L;

	if (!pClient->Connect(&sessionParams))
	{
		PRINTW(L"Failed to connect to remote server.\n");
		return -1;
	}

	// Poll for messages
	while (pClient->ProcessMessages())
	{
		// Process until there are no messages or WM_QUT is posted
		Sleep(1);		  // Throttle loop to avoid high CPU usage
	}

	// Gracefully shutdown
	pClient->Shutdown();
	return 0;
}
