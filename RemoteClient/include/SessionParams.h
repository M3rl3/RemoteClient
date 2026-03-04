#pragma once
#include <Windows.h>

typedef struct SessionParams
{
	CHAR hostaddr[128];
	CHAR domain[64];
	CHAR username[64];
	CHAR password[64];
	LONG port;

	BOOL captureEnabled;
	BOOL loggingEnabled;
	CHAR outputLogPath[MAX_PATH];

	SessionParams();
	~SessionParams();
	SessionParams(const SessionParams& other);
	SessionParams operator=(const SessionParams& other);
} SESSION_PARAMS;
